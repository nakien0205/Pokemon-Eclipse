#if WITH_DEV_AUTOMATION_TESTS

#include "BattleCanonicalIntegrationTestSupport.h"
#include "BattleAtomicCheckpointTestHarness.h"
#include "Battle/BattleEffectExecutor.h"
#include "Battle/BattleHitResolver.h"
#include "../Battle/BattleEffectExecutorContext.h"
#include "Misc/AutomationTest.h"

namespace BattleDexPart2MinimizeParalysisPrivate
{
using namespace BattleCanonicalIntegrationTestSupport;

struct FMoveCase
{
	const TCHAR* Name;
	int32 Power;
	int32 Accuracy;
	int32 PP;
	int32 ParalysisChance;
};

const FMoveCase ParalysisMoves[] = {
	{TEXT("Move.BodySlam"), 85, 100, 15, 30},
	{TEXT("Move.Discharge"), 80, 100, 15, 30},
	{TEXT("Move.DragonBreath"), 60, 100, 20, 30},
	{TEXT("Move.Lick"), 30, 100, 30, 30},
	{TEXT("Move.Spark"), 65, 100, 20, 30},
	{TEXT("Move.ZapCannon"), 120, 50, 5, 100},
};

FSetupSpec MakeSpec(const TArray<FName>& PlayerMoves,
	const TArray<FName>& OpponentMoves, const int32 Suffix)
{
	FSetupSpec Spec;
	Spec.BattleValue = 17100 + Suffix;
	Spec.EncounterKind = EBattleEncounterKind::Trainer;
	Spec.Format = EBattleFormat::Single;
	Spec.Trainers = {
		{1, EBattleSide::Player, EBattleTrainerRole::Player, EBattleDecisionController::Human, {}},
		{2, EBattleSide::Opponent, EBattleTrainerRole::Opponent, EBattleDecisionController::EnemyAI, {}}};
	FBattlerSpec Player;
	Player.TrainerValue = 1;
	Player.BattlerValue = 11;
	Player.SpeciesId = FName(TEXT("Species.Charizard"));
	Player.AbilityId = FName(TEXT("Ability.Blaze"));
	Player.MoveIds = PlayerMoves;
	Spec.Battlers.Add(Player);
	FBattlerSpec Opponent;
	Opponent.TrainerValue = 2;
	Opponent.BattlerValue = 21;
	Opponent.SpeciesId = FName(TEXT("Species.Blastoise"));
	Opponent.AbilityId = FName(TEXT("Ability.Torrent"));
	Opponent.MoveIds = OpponentMoves;
	Spec.Battlers.Add(Opponent);
	Spec.Active = {
		{EBattleSide::Player, EBattlePosition::Left, 1, 11},
		{EBattleSide::Opponent, EBattlePosition::Left, 2, 21}};
	return Spec;
}

bool RunTurn(FBattleEngine& Engine, FRunEvidence& Evidence, FString& Error,
	FName PlayerMove, FName OpponentMove, bool bFinishTurn)
{
	const FChoiceProvider Provider = [PlayerMove, OpponentMove](
		const FBattleDecisionRequest& Request, FChoice& Choice, FString&)
	{
		const bool bPlayer = Request.GetDecisionOwnerTrainerId() == MakeNumericId<FTrainerId>(1);
		Choice.Kind = EChoiceKind::Fight;
		Choice.DefinitionId = bPlayer ? PlayerMove : OpponentMove;
		Choice.ActiveTarget = MakeActiveSlotId(
			bPlayer ? EBattleSide::Opponent : EBattleSide::Player, EBattlePosition::Left);
		return true;
	};
	return LockTurn(Engine, Provider, Evidence, Error)
		&& ExecuteLockedQueue(Engine, Evidence, Error)
		&& (!bFinishTurn || Engine.GetSnapshot().GetPhase() != EBattlePhase::EndOfTurn
			|| ResolveEndTurn(Engine, Evidence, Error));
}

int32 MarkerCount(const FBattleBattlerState* Battler)
{
	if (Battler == nullptr) return -1;
	int32 Count = 0;
	for (const FBattleConditionState& Condition : Battler->Volatiles)
		if (Condition.ConditionId == MakeDefinitionId<FConditionId>(TEXT("Condition.Minimize"))) ++Count;
	return Count;
}

int32 CountEvents(const FBattleReplayRecord& Replay, FActionId ActionId, EBattleEventType Type)
{
	int32 Count = 0;
	for (const FBattleResolution& Resolution : Replay.GetResolutions())
		for (const FBattleEvent& Event : Resolution.GetEvents())
			if (Event.GetActionId() == ActionId && Event.GetType() == Type) ++Count;
	return Count;
}

int32 CountParalysisEvents(const FBattleReplayRecord& Replay, FActionId ActionId)
{
	int32 Count = 0;
	for (const FBattleResolution& Resolution : Replay.GetResolutions())
		for (const FBattleEvent& Event : Resolution.GetEvents())
			if (Event.GetActionId() == ActionId
				&& Event.GetType() == EBattleEventType::StatusChanged
				&& Event.GetAffectedConditionId()
					== TOptional<FConditionId>(MakeDefinitionId<FConditionId>(TEXT("Condition.Paralysis"))))
				++Count;
	return Count;
}

int32 CountAccuracyDraws(const FBattleReplayRecord& Replay, FActionId ActionId)
{
	int32 Count = 0;
	for (const FBattleRandomDraw& Draw : Replay.GetRandomTrace())
		if (Draw.ActionId == ActionId
			&& Draw.RulePurpose == FBattleEffectExecutor::GetAccuracyRulePurpose()) ++Count;
	return Count;
}

const FBattleEvent* FindLastUsed(const FBattleReplayRecord& Replay, FName MoveName)
{
	const FBattleEvent* Found = nullptr;
	for (const FBattleResolution& Resolution : Replay.GetResolutions())
		for (const FBattleEvent& Event : Resolution.GetEvents())
			if (Event.GetType() == EBattleEventType::MoveUsed
				&& Event.GetSource().DefinitionId.GetName() == MoveName) Found = &Event;
	return Found;
}

bool CheckDefinitions(FAutomationTestBase& Test, const FBattleDefinitionCatalog& Catalog)
{
	const FBattleMoveDefinition* Minimize = Catalog.FindMove(
		MakeDefinitionId<FMoveId>(TEXT("Move.Minimize")));
	const FBattleConditionDefinition* Marker = Catalog.FindCondition(
		MakeDefinitionId<FConditionId>(TEXT("Condition.Minimize")));
	bool bValid = Test.TestTrue(TEXT("Minimize and its volatile marker are catalog-backed"),
		Minimize != nullptr && Marker != nullptr
		&& Marker->Kind == EBattleConditionKind::Volatile);
	if (Minimize == nullptr) return false;
	bValid &= Test.TestTrue(TEXT("Minimize stages evasion before applying its marker"),
		Minimize->Category == EBattleMoveCategory::Status && Minimize->BasePP == 10
		&& Minimize->bAlwaysHits && Minimize->TargetClass == EBattleTargetClass::Self
		&& Minimize->Effects.Num() == 2
		&& Minimize->Effects[0].Order == 0
		&& Minimize->Effects[0].Kind == EBattleMoveEffectKind::ModifyStatStage
		&& Minimize->Effects[0].Target == EBattleEffectTarget::User
		&& Minimize->Effects[0].Stat == EBattleStat::Evasion
		&& Minimize->Effects[0].MagnitudeNumerator == 2
		&& Minimize->Effects[1].Order == 1
		&& Minimize->Effects[1].Kind == EBattleMoveEffectKind::ApplyCondition
		&& Minimize->Effects[1].Target == EBattleEffectTarget::User
		&& Minimize->Effects[1].ConditionId == Marker->Id
		&& Minimize->Effects[1].Flags == EBattleMoveEffectFlags::OptionalIfPresent);
	for (const FMoveCase& Case : ParalysisMoves)
	{
		const FBattleMoveDefinition* Move = Catalog.FindMove(MakeDefinitionId<FMoveId>(Case.Name));
		if (!Test.TestNotNull(FString(Case.Name) + TEXT(" catalog-backed"), Move)) return false;
		bValid &= Test.TestTrue(FString(Case.Name) + TEXT(" pinned damage and paralysis descriptors"),
			Move->Power == Case.Power && Move->Accuracy == Case.Accuracy
			&& Move->BasePP == Case.PP && Move->Category != EBattleMoveCategory::Status
			&& Move->Effects.Num() == 2
			&& Move->Effects[0].Kind == EBattleMoveEffectKind::Damage
			&& Move->Effects[1].Kind == EBattleMoveEffectKind::ApplyCondition
			&& Move->Effects[1].ConditionId == MakeDefinitionId<FConditionId>(TEXT("Condition.Paralysis"))
			&& Move->Effects[1].ChanceNumerator == Case.ParalysisChance
			&& Move->Effects[1].ChanceDenominator == 100
			&& EnumHasAllFlags(Move->Flags, EBattleMoveFlags::MinimizedTargetHitAndDamage)
				== (FString(Case.Name) == TEXT("Move.BodySlam")));
	}
	return bValid;
}

bool CheckMinimizeRepetition(FAutomationTestBase& Test, const FCatalogFixture& Fixture)
{
	FBattleSetup Setup;
	FString Error;
	if (!TryBuildSetup(Fixture.Catalog,
		MakeSpec({FName(TEXT("Move.Minimize"))}, {FName(TEXT("Move.SwordsDance"))}, 1),
		Setup, Error)) { Test.AddError(Error); return false; }
	const FDriveFunction Drive = [](FBattleEngine& Engine, FRunEvidence& Evidence, FString& DriveError)
	{
		for (int32 Use = 1; Use <= 4; ++Use)
		{
			if (!RunTurn(Engine, Evidence, DriveError, FName(TEXT("Move.Minimize")),
				FName(TEXT("Move.SwordsDance")), Use < 4)) return false;
			const FBattleBattlerState* User = FBattleC09BWildFlowEngineFixture::GetState(Engine)
				.FindBattler(MakeNumericId<FBattlerId>(11));
			int32 Stage = 0;
			if (User == nullptr || !User->Stages.TryGetStage(EBattleStat::Evasion, Stage)
				|| Stage != FMath::Min(Use * 2, 6) || MarkerCount(User) != 1)
			{
				DriveError = TEXT("Minimize repetition changed marker count or evasion stage.");
				return false;
			}
		}
		return true;
	};
	FRunEvidence Evidence;
	if (!RunDeterministicTwins(Test, TEXT("Minimize repeat and cap"), Fixture.Catalog,
		Setup, Drive, &Evidence, 5)) return false;
	const FBattleEvent* LastUse = FindLastUsed(Evidence.Replay, FName(TEXT("Move.Minimize")));
	return Test.TestTrue(TEXT("Capped Minimize spends PP without duplicate marker failure"),
		LastUse != nullptr
		&& CountEvents(Evidence.Replay, LastUse->GetActionId(), EBattleEventType::EffectCapped) > 0
		&& CountEvents(Evidence.Replay, LastUse->GetActionId(), EBattleEventType::EffectFailed) == 0
		&& CountEvents(Evidence.Replay, LastUse->GetActionId(), EBattleEventType::StatusChanged) == 0
		&& Evidence.Replay.GetFinalSnapshot().FindBattler(MakeNumericId<FBattlerId>(11))->Moves[0].CurrentPP == 6)
		&& ValidateGlobalInvariants(Test, Fixture.Catalog, Evidence, TEXT("Minimize repeat"));
}

bool CheckBodySlamMarkerRule(FAutomationTestBase& Test, const FCatalogFixture& Fixture)
{
	FBattleSetup Setup;
	FString Error;
	if (!TryBuildSetup(Fixture.Catalog,
		MakeSpec({FName(TEXT("Move.SwordsDance")), FName(TEXT("Move.BodySlam"))},
			{FName(TEXT("Move.Minimize")), FName(TEXT("Move.SwordsDance"))}, 2),
		Setup, Error)) { Test.AddError(Error); return false; }
	const FBattleMoveDefinition* BodySlam = Fixture.Catalog.FindMove(
		MakeDefinitionId<FMoveId>(TEXT("Move.BodySlam")));
	if (BodySlam == nullptr) return false;
	const FDriveFunction Drive = [BodySlam](FBattleEngine& Engine,
		FRunEvidence& Evidence, FString& DriveError)
	{
		FBattleEffectExecutionRequest Request;
		Request.UserBattlerId = MakeNumericId<FBattlerId>(11);
		Request.UserSlotId = MakeActiveSlotId(EBattleSide::Player, EBattlePosition::Left);
		Request.Move = BodySlam;
		FBattleResolvedTarget Target;
		FBattleBattlerTarget BattlerTarget;
		BattlerTarget.ActiveSlotId = MakeActiveSlotId(EBattleSide::Opponent, EBattlePosition::Left);
		BattlerTarget.BattlerId = MakeNumericId<FBattlerId>(21);
		if (!FBattleResolvedTarget::TryCreateBattler(BattlerTarget, Target)) return false;
		auto Inspect = [&](bool bMarked) -> bool
		{
			FBattleEngineState& State = FBattleC09BWildFlowEngineFixture::GetMutableState(Engine);
			BattleEffectExecutorPrivate::FStateExecutionContext Context(Request, State, *State.Random);
			FBattleAccuracyCheckInput Accuracy;
			FBattleFinalDamageInput Damage;
			if (!Context.TryBuildAccuracyInput(*BodySlam, Target, Accuracy)
				|| !Context.TryBuildDamageInput(*BodySlam, Target, false, Damage)) return false;
			const int32 MarkerModifiers = Damage.FinalModifiers.FilterByPredicate(
				[](const FBattleDamageModifier& Modifier)
				{
					return Modifier.RuleId == MakeDefinitionId<FConditionId>(TEXT("Condition.Minimize"))
						.GetDefinitionId();
				}).Num();
			bool bCriticalDoubles = true;
			if (bMarked)
			{
				Damage.bCritical = true;
				Damage.RandomContext.BattleId = State.GetBattleId();
				Damage.RandomContext.TurnId = State.GetTurnId();
				Damage.RandomContext.ActionId = MakeNumericId<FActionId>(1);
				Damage.RandomContext.ResolutionId = MakeNumericId<FResolutionId>(1);
				Damage.RandomContext.RulePurpose = FBattleEffectExecutor::GetDamageRandomRulePurpose();
				FSeededBattleRandom CriticalRandom(5);
				FBattleFinalDamageResult CriticalResult;
				EBattleDamageCalculationError CalculationError = EBattleDamageCalculationError::None;
				bCriticalDoubles = FBattleFinalDamageCalculator::TryCalculateFinalDamage(
					Damage, CriticalRandom, CriticalResult, CalculationError)
					&& CriticalResult.Trace.Entries.ContainsByPredicate(
						[](const FBattleDamageTraceEntry& Entry)
						{
							return Entry.Step == EBattleDamageTraceStep::FinalModifierChain
								&& Entry.RuleId == MakeDefinitionId<FConditionId>(TEXT("Condition.Minimize"))
									.GetDefinitionId() && Entry.Value == 8192;
						});
			}
			return bMarked
				? Accuracy.bAlwaysHits && MarkerModifiers == 1 && bCriticalDoubles
					&& Damage.FinalModifiers.ContainsByPredicate([](const FBattleDamageModifier& Modifier)
					{
						return Modifier.RuleId == MakeDefinitionId<FConditionId>(TEXT("Condition.Minimize"))
							.GetDefinitionId() && Modifier.ModifierQ12 == 8192
							&& !Modifier.bIgnoredByCritical;
					})
				: !Accuracy.bAlwaysHits && MarkerModifiers == 0;
		};
		if (!Inspect(false)) { DriveError = TEXT("Unmarked Body Slam acquired the Minimize rule."); return false; }
		if (!RunTurn(Engine, Evidence, DriveError, FName(TEXT("Move.SwordsDance")),
			FName(TEXT("Move.Minimize")), true)) return false;
		if (!Inspect(true)) { DriveError = TEXT("Marked Body Slam lacks accuracy bypass or exact final modifier."); return false; }
		return RunTurn(Engine, Evidence, DriveError, FName(TEXT("Move.BodySlam")),
			FName(TEXT("Move.SwordsDance")), false);
	};
	FRunEvidence Evidence;
	if (!RunDeterministicTwins(Test, TEXT("Body Slam Minimize rule"), Fixture.Catalog,
		Setup, Drive, &Evidence, 5)) return false;
	const FBattleEvent* Used = FindLastUsed(Evidence.Replay, FName(TEXT("Move.BodySlam")));
	return Test.TestTrue(TEXT("Marked Body Slam hits without an accuracy draw and commits damage"),
		Used != nullptr && CountAccuracyDraws(Evidence.Replay, Used->GetActionId()) == 0
		&& CountEvents(Evidence.Replay, Used->GetActionId(), EBattleEventType::Damage) == 1
		&& CountEvents(Evidence.Replay, Used->GetActionId(), EBattleEventType::ActionCompleted) == 1)
		&& ValidateGlobalInvariants(Test, Fixture.Catalog, Evidence, TEXT("Body Slam Minimize"));
}

bool CheckFirstMinimizeAtCap(FAutomationTestBase& Test, const FCatalogFixture& Fixture)
{
	FBattleSetup Setup;
	FString Error;
	if (!TryBuildSetup(Fixture.Catalog,
		MakeSpec({FName(TEXT("Move.Minimize"))}, {FName(TEXT("Move.SwordsDance"))}, 3),
		Setup, Error)) { Test.AddError(Error); return false; }
	TUniquePtr<FBattleEngine> Engine;
	FBattleRejection Rejection;
	if (!FBattleEngine::TryCreate(Setup, Fixture.Catalog,
		MakeUnique<FSeededBattleRandom>(5), Engine, Rejection)) return false;
	FBattleBattlerState* User = FBattleC09BWildFlowEngineFixture::GetMutableState(*Engine)
		.FindMutableBattler(MakeNumericId<FBattlerId>(11));
	if (User == nullptr || User->Stages.ApplyChange(EBattleStat::Evasion, 6).Outcome
		!= EBattleStatStageChangeOutcome::Applied) return false;
	FRunEvidence Evidence;
	if (!RunTurn(*Engine, Evidence, Error, FName(TEXT("Move.Minimize")),
		FName(TEXT("Move.SwordsDance")), false)) { Test.AddError(Error); return false; }
	User = FBattleC09BWildFlowEngineFixture::GetMutableState(*Engine)
		.FindMutableBattler(MakeNumericId<FBattlerId>(11));
	int32 Stage = 0;
	return Test.TestTrue(TEXT("First Minimize at +6 still applies the marker"),
		User != nullptr && User->Stages.TryGetStage(EBattleStat::Evasion, Stage)
		&& Stage == 6 && MarkerCount(User) == 1 && User->Moves[0].CurrentPP == 9);
}

bool CheckSwitchCleanup(FAutomationTestBase& Test, const FCatalogFixture& Fixture)
{
	FSetupSpec Spec = MakeSpec({FName(TEXT("Move.Minimize"))},
		{FName(TEXT("Move.SwordsDance"))}, 4);
	FBattlerSpec Reserve;
	Reserve.TrainerValue = 1;
	Reserve.BattlerValue = 12;
	Reserve.PartyIndex = 1;
	Reserve.SpeciesId = FName(TEXT("Species.Bulbasaur"));
	Reserve.AbilityId = FName(TEXT("Ability.Overgrow"));
	Reserve.MoveIds = {FName(TEXT("Move.SwordsDance"))};
	Spec.Battlers.Add(Reserve);
	FBattleSetup Setup;
	FString Error;
	if (!TryBuildSetup(Fixture.Catalog, Spec, Setup, Error)) { Test.AddError(Error); return false; }
	const FDriveFunction Drive = [](FBattleEngine& Engine, FRunEvidence& Evidence, FString& DriveError)
	{
		if (!RunTurn(Engine, Evidence, DriveError, FName(TEXT("Move.Minimize")),
			FName(TEXT("Move.SwordsDance")), true)) return false;
		for (int32 PartyIndex : {1, 0})
		{
			const FChoiceProvider Provider = [PartyIndex](const FBattleDecisionRequest& Request,
				FChoice& Choice, FString&)
			{
				const bool bPlayer = Request.GetDecisionOwnerTrainerId() == MakeNumericId<FTrainerId>(1);
				Choice.Kind = bPlayer ? EChoiceKind::Switch : EChoiceKind::Fight;
				Choice.PartyTarget = bPlayer ? MakePartySlotId(PartyIndex) : FPartySlotId();
				Choice.DefinitionId = bPlayer ? NAME_None : FName(TEXT("Move.SwordsDance"));
				Choice.ActiveTarget = MakeActiveSlotId(EBattleSide::Player, EBattlePosition::Left);
				return true;
			};
			if (!LockTurn(Engine, Provider, Evidence, DriveError)
				|| !ExecuteLockedQueue(Engine, Evidence, DriveError)
				|| (PartyIndex == 1 && Engine.GetSnapshot().GetPhase() == EBattlePhase::EndOfTurn
					&& !ResolveEndTurn(Engine, Evidence, DriveError))) return false;
			const FBattleBattlerState* Original = FBattleC09BWildFlowEngineFixture::GetState(Engine)
				.FindBattler(MakeNumericId<FBattlerId>(11));
			int32 Stage = 0;
			if (Original == nullptr || MarkerCount(Original) != 0
				|| !Original->Stages.TryGetStage(EBattleStat::Evasion, Stage) || Stage != 0)
			{
				DriveError = TEXT("Switch retained Minimize marker or evasion stages.");
				return false;
			}
		}
		return true;
	};
	FRunEvidence Evidence;
	return RunDeterministicTwins(Test, TEXT("Minimize switch cleanup"), Fixture.Catalog,
		Setup, Drive, &Evidence, 5)
		&& ValidateGlobalInvariants(Test, Fixture.Catalog, Evidence, TEXT("Minimize switch"));
}

bool CheckFaintCleanup(FAutomationTestBase& Test, const FCatalogFixture& Fixture)
{
	FSetupSpec Spec = MakeSpec({FName(TEXT("Move.Minimize"))},
		{FName(TEXT("Move.AerialAce"))}, 5);
	Spec.Battlers[0].CurrentHP = 1;
	FBattleSetup Setup;
	FString Error;
	if (!TryBuildSetup(Fixture.Catalog, Spec, Setup, Error)) { Test.AddError(Error); return false; }
	const FDriveFunction Drive = [](FBattleEngine& Engine, FRunEvidence& Evidence, FString& DriveError)
	{
		if (!RunTurn(Engine, Evidence, DriveError, FName(TEXT("Move.Minimize")),
			FName(TEXT("Move.AerialAce")), false)) return false;
		const FBattleBattlerState* User = FBattleC09BWildFlowEngineFixture::GetState(Engine)
			.FindBattler(MakeNumericId<FBattlerId>(11));
		int32 Stage = 0;
		if (User == nullptr || !User->bFainted || MarkerCount(User) != 0
			|| !User->Stages.TryGetStage(EBattleStat::Evasion, Stage) || Stage != 0)
		{
			DriveError = TEXT("Faint retained Minimize marker or evasion stages.");
			return false;
		}
		return true;
	};
	FRunEvidence Evidence;
	return RunDeterministicTwins(Test, TEXT("Minimize faint cleanup"), Fixture.Catalog,
		Setup, Drive, &Evidence, 5)
		&& HasEvent(Evidence.Replay, EBattleEventType::Fainted);
}

bool RunOneMove(FAutomationTestBase& Test, const FCatalogFixture& Fixture,
	FSetupSpec Spec, FName MoveName, FName OpponentMove, uint64 Seed,
	FRunEvidence& Evidence)
{
	FBattleSetup Setup;
	FString Error;
	if (!TryBuildSetup(Fixture.Catalog, Spec, Setup, Error)) { Test.AddError(Error); return false; }
	const FDriveFunction Drive = [MoveName, OpponentMove](FBattleEngine& Engine,
		FRunEvidence& OutEvidence, FString& DriveError)
	{
		return RunTurn(Engine, OutEvidence, DriveError, MoveName, OpponentMove, false);
	};
	return RunDeterministicTwins(Test, MoveName.ToString(), Fixture.Catalog,
		Setup, Drive, &Evidence, Seed);
}

bool CheckParalysisAndDenials(FAutomationTestBase& Test, const FCatalogFixture& Fixture)
{
	bool bValid = true;
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(ParalysisMoves); ++Index)
	{
		const FMoveCase& Case = ParalysisMoves[Index];
		const FName MoveName(Case.Name);
		FSetupSpec Spec = MakeSpec({MoveName}, {FName(TEXT("Move.SwordsDance"))}, 20 + Index);
		bool bFoundParalysis = false;
		bool bFoundNoParalysis = false;
		bool bFoundMiss = false;
		for (uint64 Seed = 1; Seed <= 128 && (!bFoundParalysis
			|| (Case.ParalysisChance < 100 && !bFoundNoParalysis)
			|| (Case.Accuracy < 100 && !bFoundMiss)); ++Seed)
		{
			FRunEvidence Evidence;
			if (!RunOneMove(Test, Fixture, Spec, MoveName,
				FName(TEXT("Move.SwordsDance")), Seed, Evidence)) return false;
			const FBattleEvent* Used = FindLastUsed(Evidence.Replay, MoveName);
			if (Used == nullptr) return false;
			const FActionId ActionId = Used->GetActionId();
			const bool bDamage = CountEvents(Evidence.Replay, ActionId, EBattleEventType::Damage) > 0;
			const bool bStatus = CountEvents(Evidence.Replay, ActionId, EBattleEventType::StatusChanged) > 0;
			bFoundMiss |= CountEvents(Evidence.Replay, ActionId, EBattleEventType::Missed) > 0;
			if (bDamage) { bFoundParalysis |= bStatus; bFoundNoParalysis |= !bStatus; }
			const FBattlePartyEntrySetup* Actor = Evidence.Replay.GetFinalSnapshot()
				.FindBattler(MakeNumericId<FBattlerId>(11));
			bValid &= Test.TestTrue(FString(Case.Name) + TEXT(" spends PP with ordered damage/status"),
				Actor != nullptr && Actor->Moves.Num() == 1
				&& Actor->Moves[0].CurrentPP == Case.PP - 1
				&& (!bStatus || bDamage) && CountEvents(Evidence.Replay, ActionId,
					EBattleEventType::ActionCompleted) == 1);
			if (FString(Case.Name) == TEXT("Move.BodySlam"))
				bValid &= Test.TestEqual(TEXT("Unmarked Body Slam consumes normal accuracy draw"),
					CountAccuracyDraws(Evidence.Replay, ActionId), 1);
		}
		bValid &= Test.TestTrue(FString(Case.Name) + TEXT(" has deterministic eligible paralysis"),
			bFoundParalysis && (Case.ParalysisChance == 100 || bFoundNoParalysis)
			&& (Case.Accuracy == 100 || bFoundMiss));
	}
	FSetupSpec Protected = MakeSpec({FName(TEXT("Move.BodySlam"))},
		{FName(TEXT("Move.Protect"))}, 40);
	FRunEvidence ProtectEvidence;
	if (!RunOneMove(Test, Fixture, Protected, FName(TEXT("Move.BodySlam")),
		FName(TEXT("Move.Protect")), 5, ProtectEvidence)) return false;
	const FBattleEvent* ProtectedUse = FindLastUsed(ProtectEvidence.Replay, FName(TEXT("Move.BodySlam")));
	bValid &= Test.TestTrue(TEXT("Protect stops Body Slam damage and secondary status"),
		ProtectedUse != nullptr
		&& CountEvents(ProtectEvidence.Replay, ProtectedUse->GetActionId(), EBattleEventType::Protected) > 0
		&& CountEvents(ProtectEvidence.Replay, ProtectedUse->GetActionId(), EBattleEventType::Damage) == 0
		&& CountEvents(ProtectEvidence.Replay, ProtectedUse->GetActionId(), EBattleEventType::StatusChanged) == 0);
	FSetupSpec Immune = MakeSpec({FName(TEXT("Move.BodySlam"))},
		{FName(TEXT("Move.SwordsDance"))}, 41);
	Immune.Battlers[1].SpeciesId = FName(TEXT("Species.Gengar"));
	Immune.Battlers[1].AbilityId = FName(TEXT("Ability.CursedBody"));
	FRunEvidence ImmuneEvidence;
	if (!RunOneMove(Test, Fixture, Immune, FName(TEXT("Move.BodySlam")),
		FName(TEXT("Move.SwordsDance")), 5, ImmuneEvidence)) return false;
	const FBattleEvent* ImmuneUse = FindLastUsed(ImmuneEvidence.Replay, FName(TEXT("Move.BodySlam")));
	bValid &= Test.TestTrue(TEXT("Ghost immunity stops Body Slam damage and status"),
		ImmuneUse != nullptr
		&& CountEvents(ImmuneEvidence.Replay, ImmuneUse->GetActionId(), EBattleEventType::Immunity) > 0
		&& CountEvents(ImmuneEvidence.Replay, ImmuneUse->GetActionId(), EBattleEventType::Damage) == 0
		&& CountEvents(ImmuneEvidence.Replay, ImmuneUse->GetActionId(), EBattleEventType::StatusChanged) == 0);
	FSetupSpec Electric = MakeSpec({FName(TEXT("Move.Discharge"))},
		{FName(TEXT("Move.SwordsDance"))}, 43);
	Electric.Battlers[1].SpeciesId = FName(TEXT("Species.Pikachu"));
	Electric.Battlers[1].AbilityId = FName(TEXT("Ability.Static"));
	FRunEvidence ElectricEvidence;
	if (!RunOneMove(Test, Fixture, Electric, FName(TEXT("Move.Discharge")),
		FName(TEXT("Move.SwordsDance")), 5, ElectricEvidence)) return false;
	const FBattleEvent* ElectricUse = FindLastUsed(ElectricEvidence.Replay,
		FName(TEXT("Move.Discharge")));
	const FBattleObservedBattler* ElectricTarget = ElectricEvidence.Replay.GetFinalSnapshot()
		.FindObservedBattler(MakeNumericId<FBattlerId>(21));
	bValid &= Test.TestTrue(TEXT("Electric target takes Discharge damage without paralysis"),
		ElectricUse != nullptr && ElectricTarget != nullptr
		&& CountEvents(ElectricEvidence.Replay, ElectricUse->GetActionId(), EBattleEventType::Damage) == 1
		&& CountParalysisEvents(ElectricEvidence.Replay, ElectricUse->GetActionId()) == 0
		&& !ElectricTarget->MajorStatusId.IsValid());
	return bValid;
}

bool CheckSubstituteBoundary(FAutomationTestBase& Test, const FCatalogFixture& Fixture)
{
	FBattleSetup Setup;
	FString Error;
	if (!TryBuildSetup(Fixture.Catalog,
		MakeSpec({FName(TEXT("Move.SwordsDance")), FName(TEXT("Move.BodySlam"))},
			{FName(TEXT("Move.Substitute")), FName(TEXT("Move.SwordsDance"))}, 42),
		Setup, Error)) { Test.AddError(Error); return false; }
	const FDriveFunction Drive = [](FBattleEngine& Engine, FRunEvidence& Evidence,
		FString& DriveError)
	{
		if (!RunTurn(Engine, Evidence, DriveError, FName(TEXT("Move.SwordsDance")),
			FName(TEXT("Move.Substitute")), true)) return false;
		const FBattleSnapshot Before = Engine.GetSnapshot();
		const FBattleObservedBattler* TargetBefore = Before.FindObservedBattler(
			MakeNumericId<FBattlerId>(21));
		if (TargetBefore == nullptr) return false;
		const int32 HPBefore = TargetBefore->CurrentHP;
		if (!RunTurn(Engine, Evidence, DriveError, FName(TEXT("Move.BodySlam")),
			FName(TEXT("Move.SwordsDance")), false)) return false;
		const FBattleSnapshot After = Engine.GetSnapshot();
		const FBattleObservedBattler* TargetAfter = After.FindObservedBattler(
			MakeNumericId<FBattlerId>(21));
		if (TargetAfter == nullptr || TargetAfter->CurrentHP != HPBefore
			|| TargetAfter->MajorStatusId.IsValid())
		{
			DriveError = TEXT("Body Slam bypassed Substitute HP or secondary-status boundary.");
			return false;
		}
		return true;
	};
	FRunEvidence Evidence;
	if (!RunDeterministicTwins(Test, TEXT("Body Slam Substitute boundary"),
		Fixture.Catalog, Setup, Drive, &Evidence, 5)) return false;
	const FBattleEvent* Used = FindLastUsed(Evidence.Replay, FName(TEXT("Move.BodySlam")));
	const FBattlePartyEntrySetup* Player = Evidence.Replay.GetFinalSnapshot()
		.FindBattler(MakeNumericId<FBattlerId>(11));
	const FBattleMoveSlotSetup* BodySlam = Player == nullptr ? nullptr
		: Player->Moves.FindByPredicate([](const FBattleMoveSlotSetup& Slot)
		{ return Slot.MoveId == MakeDefinitionId<FMoveId>(TEXT("Move.BodySlam")); });
	bool bValid = Test.TestTrue(TEXT("Body Slam was used against Substitute"), Used != nullptr);
	if (Used != nullptr)
		bValid &= Test.TestEqual(TEXT("Body Slam caused no paralysis through Substitute"),
			CountParalysisEvents(Evidence.Replay, Used->GetActionId()), 0);
	bValid &= Test.TestTrue(TEXT("Body Slam spent one PP against Substitute"),
		BodySlam != nullptr && BodySlam->CurrentPP == 14);
	return bValid;
}

/** Injects only the second descriptor's ordinary application failure. */
class FMarkerApplicationFailureContext final : public IBattleEffectExecutionContext
{
public:
	FMarkerApplicationFailureContext(const FBattleEffectExecutionRequest& Request,
		const FBattleEngineState& State, IBattleRandom& Random)
		: Inner(Request, State, Random) {}

	BattleEffectExecutorPrivate::FStateExecutionContext Inner;
	bool bSawMarkerFailure = false;

	virtual bool PrevalidateRequest(const FBattleEffectExecutionRequest& Request) const override
	{ return Inner.PrevalidateRequest(Request); }
	virtual FBattleEffectHookResult CheckReachability(const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target) override { return Inner.CheckReachability(Move, Target); }
	virtual FBattleEffectHookResult CheckProtection(const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target) override { return Inner.CheckProtection(Move, Target); }
	virtual FBattleEffectHookResult CheckTryHit(const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target) override { return Inner.CheckTryHit(Move, Target); }
	virtual FBattleEffectHookResult CheckMoveImmunity(const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target) override { return Inner.CheckMoveImmunity(Move, Target); }
	virtual FBattleEffectHookResult CheckAbilityImmunity(const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target) override { return Inner.CheckAbilityImmunity(Move, Target); }
	virtual FBattleEffectHookResult CheckItemImmunity(const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target) override { return Inner.CheckItemImmunity(Move, Target); }
	virtual FBattleEffectHookResult ApplyProtectionBreaking(const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target) override { return Inner.ApplyProtectionBreaking(Move, Target); }
	virtual bool TryBuildAccuracyInput(const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target, FBattleAccuracyCheckInput& Out) override
	{ return Inner.TryBuildAccuracyInput(Move, Target, Out); }
	virtual bool TryBuildCriticalInput(const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target, FBattleCriticalCheckInput& Out) override
	{ return Inner.TryBuildCriticalInput(Move, Target, Out); }
	virtual bool TryBuildDamageInput(const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target, bool bSpread, FBattleFinalDamageInput& Out) override
	{ return Inner.TryBuildDamageInput(Move, Target, bSpread, Out); }
	virtual bool IsSourceAbleToContinue() const override { return Inner.IsSourceAbleToContinue(); }
	virtual bool IsTargetAbleToContinue(const FBattleResolvedTarget& Target) const override
	{ return Inner.IsTargetAbleToContinue(Target); }
	virtual bool TryShouldSkipEffectDescriptor(const FBattleMoveEffectDescriptor& Effect,
		bool& OutShouldSkip) override
	{ return Inner.TryShouldSkipEffectDescriptor(Effect, OutShouldSkip); }
	virtual FBattleEffectHookResult CheckEffectEligibility(const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target) override
	{ return Inner.CheckEffectEligibility(Effect, Target); }
	virtual bool TryGetHp(const FBattleResolvedTarget& Target, int32& Current, int32& Maximum) const override
	{ return Inner.TryGetHp(Target, Current, Maximum); }
	virtual FBattleEffectHookResult ApplyHpDelta(const FBattleResolvedTarget& Target, int32 Delta) override
	{ return Inner.ApplyHpDelta(Target, Delta); }
	virtual FBattleEffectHookResult ApplyNonHpEffect(const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target) override
	{
		if (Effect.Kind == EBattleMoveEffectKind::ApplyCondition
			&& Effect.Flags == EBattleMoveEffectFlags::OptionalIfPresent)
		{
			bSawMarkerFailure = true;
			FBattleEffectHookResult Failed;
			Failed.Outcome = EBattleEffectExecutionOutcome::Failed;
			return Failed;
		}
		return Inner.ApplyNonHpEffect(Effect, Target);
	}
	virtual void RunImmediateUpdate(const FBattleResolvedTarget& Target) override
	{ Inner.RunImmediateUpdate(Target); }
	virtual bool IsRuntimeValid() const override { return Inner.IsRuntimeValid(); }
	virtual EBattleEffectExecutorError GetRuntimeError() const override
	{ return Inner.GetRuntimeError(); }
	virtual bool TryBuildEventTarget(const FBattleResolvedTarget& Target,
		FBattleEventTarget& Out) const override { return Inner.TryBuildEventTarget(Target, Out); }
};

bool CheckMarkerApplicationFailureRollback(FAutomationTestBase& Test,
	const FCatalogFixture& Fixture)
{
	FBattleSetup Setup;
	FString Error;
	if (!TryBuildSetup(Fixture.Catalog,
		MakeSpec({FName(TEXT("Move.Minimize"))}, {FName(TEXT("Move.SwordsDance"))}, 6),
		Setup, Error)) { Test.AddError(Error); return false; }
	TUniquePtr<FBattleEngine> Engine;
	FBattleRejection Rejection;
	if (!FBattleEngine::TryCreate(Setup, Fixture.Catalog,
		MakeUnique<FSeededBattleRandom>(5), Engine, Rejection)) return false;
	FBattleEngineState& State = FBattleC09BWildFlowEngineFixture::GetMutableState(*Engine);
	const FBattleMoveDefinition* Move = State.Catalog.FindMove(
		MakeDefinitionId<FMoveId>(TEXT("Move.Minimize")));
	FBattleEffectExecutionRequest Request;
	Request.BattleId = State.GetBattleId();
	Request.TurnId = State.TurnId;
	Request.ActionId = MakeNumericId<FActionId>(1);
	Request.ResolutionId = MakeNumericId<FResolutionId>(1);
	Request.UserBattlerId = MakeNumericId<FBattlerId>(11);
	Request.UserSlotId = MakeActiveSlotId(EBattleSide::Player, EBattlePosition::Left);
	Request.Move = Move;
	FBattleBattlerTarget UserTarget;
	UserTarget.ActiveSlotId = Request.UserSlotId;
	UserTarget.BattlerId = Request.UserBattlerId;
	FBattleResolvedTarget ResolvedUser;
	if (Move == nullptr || !FBattleResolvedTarget::TryCreateBattler(UserTarget, ResolvedUser))
		return false;
	Request.Targets.Add(ResolvedUser);
	const FString SnapshotBefore = SnapshotSignature(Engine->GetSnapshot());
	const int32 RandomBefore = State.Random->GetTrace().Num();
	const int32 EventsBefore = State.OrderedEvents.Num();
	const int32 ResolutionsBefore = State.Resolutions.Num();
	const uint64 CreationBefore = State.NextConditionCreationOrdinal;
	const uint64 EventOrdinalBefore = State.NextEventOrdinal;
	const uint64 ActionBefore = State.NextActionId;
	const uint64 ResolutionBefore = State.NextResolutionId;
	const uint64 VersionBefore = State.StateVersion;
	const EBattlePhase PhaseBefore = State.Phase;
	const int32 LockedActionBefore = State.CurrentLockedActionIndex;
	const int32 AcceptedBefore = State.AcceptedSelections.Num();
	const int32 SubmittedBefore = State.SubmittedDecisions.Num();
	const int32 RefreshesBefore = State.SubmittedStatRefreshes.Num();
	const int32 ReplayResolutionsBefore = Engine->ExportReplayRecord().GetResolutions().Num();
	TUniquePtr<IBattleRandomTransaction> RandomProbe;
	if (!State.Random->TryCreateTransaction(Request.ResolutionId,
		Request.ActionId, RandomProbe)) return false;
	FMarkerApplicationFailureContext Context(Request, State, *State.Random);
	FBattleEffectExecutionResult Result;
	Context.Inner.BindExecutionResult(Result);
	EBattleEffectExecutorError ExecutorError = EBattleEffectExecutorError::None;
	const bool bExecuted = FBattleEffectExecutor::TryExecute(Request, Context,
		*State.Random, Result, ExecutorError);
	FBattleEffectExecutionPlan Staged;
	Context.Inner.MovePreparedState(Staged);
	const FBattleBattlerState* StagedUser = Staged.Battlers.FindByPredicate(
		[&Request](const FBattleBattlerState& Battler)
		{ return Battler.BattlerId == Request.UserBattlerId; });
	const FBattleBattlerState* AuthoritativeUser = State.FindBattler(Request.UserBattlerId);
	int32 StagedEvasion = 0;
	int32 ActualEvasion = 0;
	const bool bStateUnchanged =
		!bExecuted && Context.bSawMarkerFailure
		&& ExecutorError == EBattleEffectExecutorError::InvalidHookResult
		&& StagedUser != nullptr && StagedUser->Stages.TryGetStage(EBattleStat::Evasion, StagedEvasion)
		&& StagedEvasion == 2 && MarkerCount(StagedUser) == 0
		&& AuthoritativeUser != nullptr
		&& AuthoritativeUser->Stages.TryGetStage(EBattleStat::Evasion, ActualEvasion)
		&& ActualEvasion == 0 && MarkerCount(AuthoritativeUser) == 0
		&& !Result.bValid && Result.Events.IsEmpty()
		&& State.Random->GetTrace().Num() == RandomBefore
		&& State.OrderedEvents.Num() == EventsBefore
		&& State.Resolutions.Num() == ResolutionsBefore
		&& State.NextConditionCreationOrdinal == CreationBefore
		&& State.NextEventOrdinal == EventOrdinalBefore
		&& State.NextActionId == ActionBefore
		&& State.NextResolutionId == ResolutionBefore
		&& State.StateVersion == VersionBefore && State.Phase == PhaseBefore
		&& State.CurrentLockedActionIndex == LockedActionBefore
		&& State.AcceptedSelections.Num() == AcceptedBefore
		&& State.SubmittedDecisions.Num() == SubmittedBefore
		&& State.SubmittedStatRefreshes.Num() == RefreshesBefore
		&& Engine->ExportReplayRecord().GetResolutions().Num() == ReplayResolutionsBefore
		&& SnapshotSignature(Engine->GetSnapshot()) == SnapshotBefore;
	FBattleRandomContext ProbeContext;
	ProbeContext.BattleId = Request.BattleId;
	ProbeContext.TurnId = Request.TurnId;
	ProbeContext.ActionId = Request.ActionId;
	ProbeContext.ResolutionId = Request.ResolutionId;
	ProbeContext.RulePurpose = FBattleEffectExecutor::GetDamageRandomRulePurpose();
	FBattleRandomDraw ExpectedDraw;
	FBattleRandomDraw ActualDraw;
	const bool bRandomPositionUnchanged =
		RandomProbe->TryDrawUniform(0, 15, ProbeContext, ExpectedDraw)
		&& State.Random->TryDrawUniform(0, 15, ProbeContext, ActualDraw)
		&& ExpectedDraw == ActualDraw;
	return Test.TestTrue(TEXT("Plain marker application failure aborts staged Minimize atomically"),
		bStateUnchanged && bRandomPositionUnchanged);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleDexPart2MinimizeParalysisTest,
	"PokemonSolarus.Battle.DexPart2.MinimizeParalysis",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBattleDexPart2MinimizeParalysisTest::RunTest(const FString&)
{
	using namespace BattleCanonicalIntegrationTestSupport;
	using namespace BattleDexPart2MinimizeParalysisPrivate;
	FCatalogFixture Fixture;
	FString Error;
	if (!TryLoadProductionFixture(*this, Fixture, Error)) { AddError(Error); return false; }
	bool bValid = CheckDefinitions(*this, Fixture.Catalog);
	bValid &= CheckMinimizeRepetition(*this, Fixture);
	bValid &= CheckBodySlamMarkerRule(*this, Fixture);
	bValid &= CheckFirstMinimizeAtCap(*this, Fixture);
	bValid &= CheckSwitchCleanup(*this, Fixture);
	bValid &= CheckFaintCleanup(*this, Fixture);
	bValid &= CheckParalysisAndDenials(*this, Fixture);
	bValid &= CheckSubstituteBoundary(*this, Fixture);
	bValid &= CheckMarkerApplicationFailureRollback(*this, Fixture);
	return bValid;
}

#endif // WITH_DEV_AUTOMATION_TESTS
