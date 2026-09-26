#include "BattleCanonicalIntegrationTestSupport.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleEffectExecutor.h"
#include "Battle/BattleHitResolver.h"
#include "Misc/AutomationTest.h"

namespace BattleDexPart2SingleStatStagesPrivate
{
using namespace BattleCanonicalIntegrationTestSupport;

struct FCase
{
	const TCHAR* Id;
	EPokemonType Type;
	int32 PP;
	int32 Accuracy;
	EBattleStat Stat;
	int32 Delta;
	bool bSelf;
};

const FCase Cases[] = {
	{TEXT("Move.Meditate"), EPokemonType::Psychic, 40, 0, EBattleStat::Attack, 1, true},
	{TEXT("Move.Barrier"), EPokemonType::Psychic, 20, 0, EBattleStat::Defense, 2, true},
	{TEXT("Move.RockPolish"), EPokemonType::Rock, 20, 0, EBattleStat::Speed, 2, true},
	{TEXT("Move.Kinesis"), EPokemonType::Psychic, 15, 80, EBattleStat::Accuracy, -1, false},
	{TEXT("Move.Smokescreen"), EPokemonType::Normal, 20, 100, EBattleStat::Accuracy, -1, false},
	{TEXT("Move.FakeTears"), EPokemonType::Dark, 20, 100, EBattleStat::SpecialDefense, -2, false},
};

FSetupSpec MakeSpec(const FCase& Case, int32 Index)
{
	FSetupSpec Spec;
	Spec.BattleValue = 15500 + Index;
	Spec.EncounterKind = EBattleEncounterKind::Trainer;
	Spec.Format = EBattleFormat::Single;
	Spec.Trainers = {
		{1, EBattleSide::Player, EBattleTrainerRole::Player, EBattleDecisionController::Human, {}},
		{2, EBattleSide::Opponent, EBattleTrainerRole::Opponent, EBattleDecisionController::EnemyAI, {}}};
	FBattlerSpec Actor;
	Actor.TrainerValue = 1;
	Actor.BattlerValue = 11;
	Actor.SpeciesId = FName(TEXT("Species.Charizard"));
	Actor.AbilityId = FName(TEXT("Ability.Blaze"));
	Actor.MoveIds = {FName(Case.Id)};
	Spec.Battlers.Add(Actor);
	FBattlerSpec Target;
	Target.TrainerValue = 2;
	Target.BattlerValue = 21;
	Target.SpeciesId = FName(TEXT("Species.Blastoise"));
	Target.AbilityId = FName(TEXT("Ability.Torrent"));
	Target.MoveIds = {FName(TEXT("Move.SwordsDance"))};
	Spec.Battlers.Add(Target);
	Spec.Active = {
		{EBattleSide::Player, EBattlePosition::Left, 1, 11},
		{EBattleSide::Opponent, EBattlePosition::Left, 2, 21}};
	return Spec;
}

bool RunTurn(FBattleEngine& Engine, FRunEvidence& Evidence, FString& Error,
	FName PlayerMove, FName OpponentMove, bool bResolveEndTurn)
{
	const FChoiceProvider Provider = [PlayerMove, OpponentMove](
		const FBattleDecisionRequest& Request, FChoice& Out, FString&)
	{
		const bool bPlayer = Request.GetDecisionOwnerTrainerId() == MakeNumericId<FTrainerId>(1);
		Out.Kind = EChoiceKind::Fight;
		Out.DefinitionId = bPlayer ? PlayerMove : OpponentMove;
		Out.ActiveTarget = MakeActiveSlotId(
			bPlayer ? EBattleSide::Opponent : EBattleSide::Player, EBattlePosition::Left);
		return true;
	};
	return LockTurn(Engine, Provider, Evidence, Error)
		&& ExecuteLockedQueue(Engine, Evidence, Error)
		&& (!bResolveEndTurn || Engine.GetSnapshot().GetPhase() != EBattlePhase::EndOfTurn
			|| ResolveEndTurn(Engine, Evidence, Error));
}

bool RunScenario(FAutomationTestBase& Test, const FCatalogFixture& Fixture,
	const FSetupSpec& Spec, FName PlayerMove, FName OpponentMove,
	FRunEvidence& Out, uint64 Seed)
{
	FBattleSetup Setup;
	FString Error;
	if (!TryBuildSetup(Fixture.Catalog, Spec, Setup, Error))
	{
		Test.AddError(Error);
		return false;
	}
	const FDriveFunction Drive = [PlayerMove, OpponentMove](
		FBattleEngine& Engine, FRunEvidence& Evidence, FString& DriveError)
	{
		return RunTurn(Engine, Evidence, DriveError, PlayerMove, OpponentMove, false);
	};
	return RunDeterministicTwins(Test, PlayerMove.ToString(), Fixture.Catalog,
		Setup, Drive, &Out, Seed);
}

const FBattleEvent* FindUsed(const FBattleReplayRecord& Replay, FName MoveId)
{
	for (const FBattleResolution& Resolution : Replay.GetResolutions())
		for (const FBattleEvent& Event : Resolution.GetEvents())
			if (Event.GetType() == EBattleEventType::MoveUsed
				&& Event.GetSource().DefinitionId.GetName() == MoveId) return &Event;
	return nullptr;
}

int32 CountActionEvents(const FBattleReplayRecord& Replay, FActionId ActionId,
	EBattleEventType Type)
{
	int32 Count = 0;
	for (const FBattleResolution& Resolution : Replay.GetResolutions())
		for (const FBattleEvent& Event : Resolution.GetEvents())
			if (Event.GetActionId() == ActionId && Event.GetType() == Type) ++Count;
	return Count;
}

uint64 FirstOrdinal(const FBattleReplayRecord& Replay, FActionId ActionId,
	EBattleEventType Type)
{
	for (const FBattleResolution& Resolution : Replay.GetResolutions())
		for (const FBattleEvent& Event : Resolution.GetEvents())
			if (Event.GetActionId() == ActionId && Event.GetType() == Type)
				return Event.GetEventOrdinal();
	return 0;
}

int32 CountAccuracyDraws(const FBattleReplayRecord& Replay, FActionId ActionId)
{
	int32 Count = 0;
	for (const FBattleRandomDraw& Draw : Replay.GetRandomTrace())
		if (Draw.ActionId == ActionId
			&& Draw.RulePurpose == FBattleEffectExecutor::GetAccuracyRulePurpose()) ++Count;
	return Count;
}

bool CheckDefinition(FAutomationTestBase& Test, const FBattleMoveDefinition& Move,
	const FCase& Case)
{
	bool bValid = Test.TestTrue(FString(Case.Id) + TEXT(" exact status move facts"),
		Move.Type == Case.Type && Move.Category == EBattleMoveCategory::Status
		&& Move.Power == 0 && Move.BasePP == Case.PP
		&& Move.bUsesPP && Move.bAllowsPPBoosts
		&& Move.Accuracy == Case.Accuracy && Move.Priority == 0
		&& Move.bAlwaysHits == Case.bSelf
		&& Move.TargetClass == (Case.bSelf ? EBattleTargetClass::Self : EBattleTargetClass::SelectedOpponent)
		&& Move.Flags == (Case.bSelf ? EBattleMoveFlags::None : EBattleMoveFlags::BlockedByProtect));
	if (!Test.TestEqual(FString(Case.Id) + TEXT(" one effect"), Move.Effects.Num(), 1)) return false;
	const FBattleMoveEffectDescriptor& Effect = Move.Effects[0];
	bValid &= Test.TestTrue(FString(Case.Id) + TEXT(" exact stage descriptor"),
		Effect.Order == 0 && Effect.Kind == EBattleMoveEffectKind::ModifyStatStage
		&& Effect.Target == (Case.bSelf ? EBattleEffectTarget::User : EBattleEffectTarget::ResolvedTarget)
		&& !Effect.ConditionId.IsValid() && !Effect.ItemId.IsValid()
		&& Effect.HeldItemOperation == EBattleMoveHeldItemOperation::None
		&& Effect.Stat == Case.Stat && Effect.ChanceNumerator == 1
		&& Effect.ChanceDenominator == 1 && Effect.MagnitudeNumerator == Case.Delta
		&& Effect.MagnitudeDenominator == 1 && Effect.MinimumCount == 0
		&& Effect.MaximumCount == 0 && Effect.DurationTurns == 0
		&& Effect.LayerCount == 0 && Effect.Flags == EBattleMoveEffectFlags::None);
	return bValid;
}

bool CheckAdverseAccuracy(FAutomationTestBase& Test, const FCase& Case)
{
	FBattleAccuracyCheckInput Input;
	Input.bAlwaysHits = Case.bSelf;
	Input.BaseAccuracy = Case.Accuracy;
	Input.AttackerStages.ApplyChange(EBattleStat::Accuracy, -6);
	Input.DefenderStages.ApplyChange(EBattleStat::Evasion, 6);
	Input.RandomContext.BattleId = MakeNumericId<FBattleId>(15501);
	Input.RandomContext.TurnId = MakeNumericId<FTurnId>(1);
	Input.RandomContext.ActionId = MakeNumericId<FActionId>(1);
	Input.RandomContext.ResolutionId = MakeNumericId<FResolutionId>(1);
	Input.RandomContext.RulePurpose = FBattleEffectExecutor::GetAccuracyRulePurpose();
	BattleTest::FSequenceBattleRandom Random(Case.bSelf
		? TArray<uint32>{} : TArray<uint32>{99});
	FBattleAccuracyCheckResult Result;
	EBattleHitResolverError Error = EBattleHitResolverError::None;
	if (!Test.TestTrue(FString(Case.Id) + TEXT(" adverse accuracy resolves"),
		FBattleHitResolver::TryResolveAccuracy(Input, Random, Result, Error))) return false;
	return Test.TestTrue(FString(Case.Id) + TEXT(" accuracy/evasion rule"),
		Result.Outcome == (Case.bSelf ? EBattleAccuracyCheckOutcome::Hit : EBattleAccuracyCheckOutcome::Miss)
		&& Result.bDrawConsumed != Case.bSelf
		&& Random.GetTrace().Num() == (Case.bSelf ? 0 : 1));
}

bool CheckApplied(FAutomationTestBase& Test, const FCatalogFixture& Fixture,
	const FCase& Case, const FRunEvidence& Evidence)
{
	const FBattleEvent* Used = FindUsed(Evidence.Replay, FName(Case.Id));
	if (!Test.TestNotNull(FString(Case.Id) + TEXT(" MoveUsed"), Used)) return false;
	const FActionId ActionId = Used->GetActionId();
	const FBattleObservedBattler* Subject = Evidence.Replay.GetFinalSnapshot().FindObservedBattler(
		MakeNumericId<FBattlerId>(Case.bSelf ? 11 : 21));
	const FBattleObservedBattler* Other = Evidence.Replay.GetFinalSnapshot().FindObservedBattler(
		MakeNumericId<FBattlerId>(Case.bSelf ? 21 : 11));
	const FBattlePartyEntrySetup* Actor = Evidence.Replay.GetFinalSnapshot().FindBattler(
		MakeNumericId<FBattlerId>(11));
	int32 Stage = 0;
	int32 OtherStage = 0;
	bool bValid = Test.TestTrue(FString(Case.Id) + TEXT(" changes only its specified battler"),
		Subject != nullptr && Other != nullptr
		&& Subject->StatStages.TryGetStage(Case.Stat, Stage) && Stage == Case.Delta
		&& Other->StatStages.TryGetStage(Case.Stat, OtherStage)
		&& OtherStage == (Case.bSelf && Case.Stat == EBattleStat::Attack ? 2 : 0));
	bValid &= Test.TestTrue(FString(Case.Id) + TEXT(" consumes one PP"),
		Actor != nullptr && Actor->Moves.Num() == 1 && Actor->Moves[0].CurrentPP == Case.PP - 1);
	bValid &= Test.TestEqual(FString(Case.Id) + TEXT(" one stage event"),
		CountActionEvents(Evidence.Replay, ActionId, EBattleEventType::StatStageChanged), 1);
	bValid &= Test.TestTrue(FString(Case.Id) + TEXT(" stage feedback before completion"),
		FirstOrdinal(Evidence.Replay, ActionId, EBattleEventType::MoveUsed) > 0
		&& FirstOrdinal(Evidence.Replay, ActionId, EBattleEventType::MoveUsed)
			< FirstOrdinal(Evidence.Replay, ActionId, EBattleEventType::StatStageChanged)
		&& FirstOrdinal(Evidence.Replay, ActionId, EBattleEventType::StatStageChanged)
			< FirstOrdinal(Evidence.Replay, ActionId, EBattleEventType::ActionCompleted));
	bValid &= Test.TestEqual(FString(Case.Id) + TEXT(" accuracy draw count"),
		CountAccuracyDraws(Evidence.Replay, ActionId), Case.bSelf ? 0 : 1);
	return bValid && ValidateGlobalInvariants(Test, Fixture.Catalog, Evidence, Case.Id);
}

bool CheckBlocked(FAutomationTestBase& Test, const FCatalogFixture& Fixture,
	const FCase& Case, FName OpponentMove, EBattleEventType Block,
	int32 Index)
{
	FSetupSpec Spec = MakeSpec(Case, Index);
	Spec.Battlers[1].MoveIds = {OpponentMove};
	FRunEvidence Evidence;
	if (!RunScenario(Test, Fixture, Spec, FName(Case.Id), OpponentMove, Evidence, 5)) return false;
	const FBattleEvent* Used = FindUsed(Evidence.Replay, FName(Case.Id));
	if (!Test.TestNotNull(TEXT("Blocked action has MoveUsed"), Used)) return false;
	const FBattleObservedBattler* Target = Evidence.Replay.GetFinalSnapshot().FindObservedBattler(
		MakeNumericId<FBattlerId>(21));
	int32 Stage = 0;
	return Test.TestTrue(FString(Case.Id) + TEXT(" blocked without stage change"),
		CountActionEvents(Evidence.Replay, Used->GetActionId(), Block) > 0
		&& CountActionEvents(Evidence.Replay, Used->GetActionId(), EBattleEventType::StatStageChanged) == 0
		&& Target != nullptr && Target->StatStages.TryGetStage(Case.Stat, Stage) && Stage == 0);
}

bool CheckSubstitute(FAutomationTestBase& Test, const FCatalogFixture& Fixture,
	const FCase& Case, int32 Index)
{
	FSetupSpec Spec = MakeSpec(Case, Index);
	Spec.Battlers[0].MoveIds = {FName(TEXT("Move.SwordsDance")), FName(Case.Id)};
	Spec.Battlers[1].MoveIds = {FName(TEXT("Move.Substitute")),
		FName(TEXT("Move.SwordsDance"))};
	FBattleSetup Setup;
	FString Error;
	if (!TryBuildSetup(Fixture.Catalog, Spec, Setup, Error))
	{
		Test.AddError(Error);
		return false;
	}
	const FDriveFunction Drive = [&Case](FBattleEngine& Engine,
		FRunEvidence& Evidence, FString& DriveError)
	{
		return RunTurn(Engine, Evidence, DriveError,
			FName(TEXT("Move.SwordsDance")), FName(TEXT("Move.Substitute")), true)
			&& RunTurn(Engine, Evidence, DriveError,
				FName(Case.Id), FName(TEXT("Move.SwordsDance")), false);
	};
	FRunEvidence Evidence;
	if (!RunDeterministicTwins(Test, FString(Case.Id) + TEXT(" Substitute"),
		Fixture.Catalog, Setup, Drive, &Evidence, 5)) return false;
	const FBattleObservedBattler* Target = Evidence.Replay.GetFinalSnapshot().FindObservedBattler(
		MakeNumericId<FBattlerId>(21));
	const FBattlePartyEntrySetup* Actor = Evidence.Replay.GetFinalSnapshot().FindBattler(
		MakeNumericId<FBattlerId>(11));
	int32 Stage = 0;
	return Test.TestTrue(FString(Case.Id) + TEXT(" cannot lower stage through Substitute"),
		Target != nullptr && Target->StatStages.TryGetStage(Case.Stat, Stage)
		&& Stage == 0 && Actor != nullptr && Actor->Moves.Num() == 2
		&& Actor->Moves[1].CurrentPP == Case.PP - 1);
}

bool CheckCap(FAutomationTestBase& Test, const FCatalogFixture& Fixture)
{
	const FCase& Case = Cases[1];
	FBattleSetup Setup;
	FString Error;
	if (!TryBuildSetup(Fixture.Catalog, MakeSpec(Case, 90), Setup, Error))
	{
		Test.AddError(Error);
		return false;
	}
	const FDriveFunction Drive = [&Case](FBattleEngine& Engine,
		FRunEvidence& Evidence, FString& DriveError)
	{
		for (int32 Turn = 0; Turn < 4; ++Turn)
			if (!RunTurn(Engine, Evidence, DriveError, FName(Case.Id),
				FName(TEXT("Move.SwordsDance")), Turn < 3)) return false;
		return true;
	};
	FRunEvidence Evidence;
	if (!RunDeterministicTwins(Test, TEXT("Barrier stage cap"), Fixture.Catalog,
		Setup, Drive, &Evidence, 5)) return false;
	const FBattleObservedBattler* Actor = Evidence.Replay.GetFinalSnapshot().FindObservedBattler(
		MakeNumericId<FBattlerId>(11));
	int32 Stage = 0;
	return Test.TestTrue(TEXT("Barrier stays at +6 and reports capped fourth use"),
		Actor != nullptr && Actor->StatStages.TryGetStage(EBattleStat::Defense, Stage)
		&& Stage == 6 && HasEvent(Evidence.Replay, EBattleEventType::EffectCapped));
}

bool CheckKinesisMiss(FAutomationTestBase& Test, const FCatalogFixture& Fixture)
{
	const FCase& Case = Cases[3];
	for (uint64 Seed = 1; Seed <= 64; ++Seed)
	{
		FRunEvidence Evidence;
		if (!RunScenario(Test, Fixture, MakeSpec(Case, 100), FName(Case.Id),
			FName(TEXT("Move.SwordsDance")), Evidence, Seed)) return false;
		const FBattleEvent* Used = FindUsed(Evidence.Replay, FName(Case.Id));
		if (!Test.TestNotNull(TEXT("Kinesis miss candidate has MoveUsed"), Used)) return false;
		if (CountActionEvents(Evidence.Replay, Used->GetActionId(), EBattleEventType::Missed) == 0)
			continue;
		const FBattleObservedBattler* Target = Evidence.Replay.GetFinalSnapshot().FindObservedBattler(
			MakeNumericId<FBattlerId>(21));
		const FBattlePartyEntrySetup* Actor = Evidence.Replay.GetFinalSnapshot().FindBattler(
			MakeNumericId<FBattlerId>(11));
		int32 Stage = 0;
		return Test.TestTrue(TEXT("Kinesis miss spends PP, reports miss, and leaves accuracy unchanged"),
			Target != nullptr && Target->StatStages.TryGetStage(EBattleStat::Accuracy, Stage)
			&& Stage == 0 && Actor != nullptr && Actor->Moves.Num() == 1
			&& Actor->Moves[0].CurrentPP == Case.PP - 1
			&& CountActionEvents(Evidence.Replay, Used->GetActionId(), EBattleEventType::StatStageChanged) == 0
			&& FirstOrdinal(Evidence.Replay, Used->GetActionId(), EBattleEventType::Missed)
				< FirstOrdinal(Evidence.Replay, Used->GetActionId(), EBattleEventType::ActionCompleted));
	}
	return Test.TestTrue(TEXT("A deterministic Kinesis miss exists"), false);
}

bool CheckRejectedMove(FAutomationTestBase& Test, const FCatalogFixture& Fixture)
{
	FBattleSetup Setup;
	FString Error;
	if (!TryBuildSetup(Fixture.Catalog, MakeSpec(Cases[0], 110), Setup, Error))
	{
		Test.AddError(Error);
		return false;
	}
	TUniquePtr<FBattleEngine> Engine;
	FBattleRejection Rejection;
	if (!FBattleEngine::TryCreate(Setup, Fixture.Catalog,
		MakeUnique<FSeededBattleRandom>(5), Engine, Rejection)
		|| !Engine->TryBeginActionDecisionSequence(Rejection)) return false;
	const TArray<FBattleDecisionRequest> Requests = Engine->GetPendingDecisionRequests();
	if (!Test.TestTrue(TEXT("Player has one decision request"), Requests.Num() == 1)) return false;
	FBattleDecision Illegal;
	if (!Test.TestTrue(TEXT("Typed unowned Fake Tears choice"),
		FBattleDecision::TryCreateFight(Requests[0].GetStateVersion(),
			Requests[0].GetDecisionOwnerTrainerId(), Requests[0].GetActingBattlerId(),
			MakeDefinitionId<FMoveId>(TEXT("Move.FakeTears")),
			MakeActiveSlotId(EBattleSide::Opponent, EBattlePosition::Left), Illegal))) return false;
	const FString Before = SnapshotSignature(Engine->GetSnapshot());
	const FBattleResolution Result = Engine->SubmitDecision(Illegal);
	return Test.TestTrue(TEXT("Unowned Batch 5 move rejects without PP, state, or accepted event"),
		!Result.WasAccepted() && SnapshotSignature(Engine->GetSnapshot()) == Before
		&& Engine->GetPendingDecisionRequests().Num() == 1);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleDexPart2SingleStatStagesTest,
	"PokemonSolarus.Battle.DexPart2.SingleStatStages",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBattleDexPart2SingleStatStagesTest::RunTest(const FString&)
{
	using namespace BattleCanonicalIntegrationTestSupport;
	using namespace BattleDexPart2SingleStatStagesPrivate;
	FCatalogFixture Fixture;
	FString Error;
	if (!TryLoadProductionFixture(*this, Fixture, Error))
	{
		AddError(Error);
		return false;
	}
	bool bValid = true;
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Cases); ++Index)
	{
		const FCase& Case = Cases[Index];
		const FBattleMoveDefinition* Move = Fixture.Catalog.FindMove(MakeDefinitionId<FMoveId>(Case.Id));
		if (!TestNotNull(FString(Case.Id) + TEXT(" catalog-backed"), Move)) return false;
		bValid &= CheckDefinition(*this, *Move, Case);
		bValid &= CheckAdverseAccuracy(*this, Case);
		bool bFoundApplied = false;
		for (uint64 Seed = 1; Seed <= 64 && !bFoundApplied; ++Seed)
		{
			FRunEvidence Evidence;
			if (!RunScenario(*this, Fixture, MakeSpec(Case, Index), FName(Case.Id),
				FName(TEXT("Move.SwordsDance")), Evidence, Seed)) return false;
			const FBattleEvent* Used = FindUsed(Evidence.Replay, FName(Case.Id));
			if (Used == nullptr || CountActionEvents(Evidence.Replay, Used->GetActionId(),
				EBattleEventType::StatStageChanged) == 0) continue;
			bFoundApplied = CheckApplied(*this, Fixture, Case, Evidence);
		}
		bValid &= TestTrue(FString(Case.Id) + TEXT(" has an applied deterministic turn"), bFoundApplied);
	}
	bValid &= CheckBlocked(*this, Fixture, Cases[3], FName(TEXT("Move.Protect")), EBattleEventType::Protected, 70);
	bValid &= CheckBlocked(*this, Fixture, Cases[4], FName(TEXT("Move.Protect")), EBattleEventType::Protected, 71);
	bValid &= CheckBlocked(*this, Fixture, Cases[5], FName(TEXT("Move.Protect")), EBattleEventType::Protected, 72);
	bValid &= CheckSubstitute(*this, Fixture, Cases[3], 73);
	bValid &= CheckSubstitute(*this, Fixture, Cases[4], 74);
	bValid &= CheckSubstitute(*this, Fixture, Cases[5], 75);
	bValid &= CheckCap(*this, Fixture);
	bValid &= CheckKinesisMiss(*this, Fixture);
	bValid &= CheckRejectedMove(*this, Fixture);
	return bValid;
}

#endif // WITH_DEV_AUTOMATION_TESTS
