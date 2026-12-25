#include "BattleCanonicalIntegrationTestSupport.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleEffectExecutor.h"
#include "Misc/AutomationTest.h"

namespace BattleDexPart2EvasionSpreadStatStagesPrivate
{
using namespace BattleCanonicalIntegrationTestSupport;

struct FCase
{
	const TCHAR* Id;
	int32 PP;
	bool bSelf;
	EBattleMoveFlags Flags;
	EBattleStat Stat;
	int32 Delta;
};

const FCase Cases[] = {
	{TEXT("Move.DoubleTeam"), 15, true, EBattleMoveFlags::None, EBattleStat::Evasion, 1},
	{TEXT("Move.Growl"), 40, false, EBattleMoveFlags::BlockedByProtect | EBattleMoveFlags::BypassesSubstitute | EBattleMoveFlags::Sound, EBattleStat::Attack, -1},
	{TEXT("Move.SweetScent"), 20, false, EBattleMoveFlags::BlockedByProtect, EBattleStat::Evasion, -2},
};

FSetupSpec MakeSpec(const TArray<FName>& PlayerMoves, const TArray<FName>& OpponentMoves,
	int32 Index)
{
	FSetupSpec Spec;
	Spec.BattleValue = 15700 + Index;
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
	const FSetupSpec& Spec, const FDriveFunction& Drive, FRunEvidence& Out,
	const FString& Label, uint64 Seed = 5)
{
	FBattleSetup Setup;
	FString Error;
	if (!TryBuildSetup(Fixture.Catalog, Spec, Setup, Error))
	{
		Test.AddError(Error);
		return false;
	}
	return RunDeterministicTwins(Test, Label, Fixture.Catalog, Setup, Drive, &Out, Seed);
}

const FBattleEvent* FindActionEvent(const FBattleReplayRecord& Replay, FName MoveId,
	EBattleEventType Type)
{
	FActionId ActionId;
	for (const FBattleResolution& Resolution : Replay.GetResolutions())
		for (const FBattleEvent& Event : Resolution.GetEvents())
			if (Event.GetType() == EBattleEventType::MoveUsed
				&& Event.GetSource().DefinitionId.GetName() == MoveId)
				ActionId = Event.GetActionId();
	if (!ActionId.IsValid()) return nullptr;
	for (const FBattleResolution& Resolution : Replay.GetResolutions())
		for (const FBattleEvent& Event : Resolution.GetEvents())
			if (Event.GetActionId() == ActionId && Event.GetType() == Type) return &Event;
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
	bool bValid = Test.TestTrue(FString(Case.Id) + TEXT(" exact move descriptor"),
		Move.Type == EPokemonType::Normal && Move.Category == EBattleMoveCategory::Status
		&& Move.Power == 0 && Move.bAlwaysHits == Case.bSelf
		&& Move.Accuracy == (Case.bSelf ? 0 : 100)
		&& Move.bUsesPP && Move.BasePP == Case.PP && Move.bAllowsPPBoosts
		&& Move.Priority == 0 && Move.TargetClass == (Case.bSelf
			? EBattleTargetClass::Self : EBattleTargetClass::FixedOpponentSpreadSet)
		&& Move.Flags == Case.Flags);
	if (!Test.TestEqual(FString(Case.Id) + TEXT(" one effect"), Move.Effects.Num(), 1)) return false;
	const FBattleMoveEffectDescriptor& Effect = Move.Effects[0];
	bValid &= Test.TestTrue(FString(Case.Id) + TEXT(" exact stage effect"),
		Effect.Order == 0 && Effect.Kind == EBattleMoveEffectKind::ModifyStatStage
		&& Effect.Target == (Case.bSelf ? EBattleEffectTarget::User
			: EBattleEffectTarget::AllResolvedTargets)
		&& !Effect.ConditionId.IsValid() && !Effect.ItemId.IsValid()
		&& Effect.HeldItemOperation == EBattleMoveHeldItemOperation::None
		&& Effect.Stat == Case.Stat && Effect.ChanceNumerator == 1
		&& Effect.ChanceDenominator == 1 && Effect.MagnitudeNumerator == Case.Delta
		&& Effect.MagnitudeDenominator == 1 && Effect.MinimumCount == 0
		&& Effect.MaximumCount == 0 && Effect.DurationTurns == 0
		&& Effect.LayerCount == 0 && Effect.Flags == EBattleMoveEffectFlags::None);
	return bValid;
}

bool CheckApplied(FAutomationTestBase& Test, const FCatalogFixture& Fixture,
	const FCase& Case, int32 Index)
{
	const FName MoveId(Case.Id);
	FRunEvidence Evidence;
	const FDriveFunction Drive = [MoveId](FBattleEngine& Engine, FRunEvidence& Run,
		FString& Error)
	{ return RunTurn(Engine, Run, Error, MoveId, FName(TEXT("Move.NastyPlot")), false); };
	if (!RunScenario(Test, Fixture, MakeSpec({MoveId}, {FName(TEXT("Move.NastyPlot"))}, Index),
		Drive, Evidence, FString(Case.Id))) return false;
	const FBattleEvent* Used = FindActionEvent(Evidence.Replay, MoveId, EBattleEventType::MoveUsed);
	const FBattleEvent* Changed = FindActionEvent(Evidence.Replay, MoveId, EBattleEventType::StatStageChanged);
	const FBattleEvent* Completed = FindActionEvent(Evidence.Replay, MoveId, EBattleEventType::ActionCompleted);
	if (!Test.TestNotNull(FString(Case.Id) + TEXT(" MoveUsed"), Used)
		|| !Test.TestNotNull(FString(Case.Id) + TEXT(" StatStageChanged"), Changed)
		|| !Test.TestNotNull(FString(Case.Id) + TEXT(" ActionCompleted"), Completed)) return false;
	const int32 SubjectId = Case.bSelf ? 11 : 21;
	const int32 OtherId = Case.bSelf ? 21 : 11;
	const FBattleObservedBattler* Subject = Evidence.Replay.GetFinalSnapshot().FindObservedBattler(
		MakeNumericId<FBattlerId>(SubjectId));
	const FBattleObservedBattler* Other = Evidence.Replay.GetFinalSnapshot().FindObservedBattler(
		MakeNumericId<FBattlerId>(OtherId));
	const FBattlePartyEntrySetup* Actor = Evidence.Replay.GetFinalSnapshot().FindBattler(
		MakeNumericId<FBattlerId>(11));
	int32 Stage = 0;
	int32 OtherStage = 0;
	bool bValid = Test.TestTrue(FString(Case.Id) + TEXT(" changes only intended stage"),
		Subject != nullptr && Other != nullptr
		&& Subject->StatStages.TryGetStage(Case.Stat, Stage) && Stage == Case.Delta
		&& Other->StatStages.TryGetStage(Case.Stat, OtherStage) && OtherStage == 0);
	bValid &= Test.TestTrue(FString(Case.Id) + TEXT(" spends one PP"),
		Actor != nullptr && Actor->Moves.Num() == 1 && Actor->Moves[0].CurrentPP == Case.PP - 1);
	bValid &= Test.TestTrue(FString(Case.Id) + TEXT(" one resolved target and feedback event order"),
		Changed->GetTargets().Num() == 1
		&& Changed->GetTargets()[0].BattlerId == MakeNumericId<FBattlerId>(SubjectId)
		&& Changed->GetAffectedStat().IsSet() && Changed->GetAffectedStat().GetValue() == Case.Stat
		&& Changed->GetNumericDelta().IsSet() && Changed->GetNumericDelta().GetValue() == Case.Delta
		&& CountActionEvents(Evidence.Replay, Used->GetActionId(), EBattleEventType::StatStageChanged) == 1
		&& Used->GetEventOrdinal() < Changed->GetEventOrdinal()
		&& Changed->GetEventOrdinal() < Completed->GetEventOrdinal());
	bValid &= Test.TestEqual(FString(Case.Id) + TEXT(" accuracy draws"),
		CountAccuracyDraws(Evidence.Replay, Used->GetActionId()), Case.bSelf ? 0 : 1);
	return bValid && ValidateGlobalInvariants(Test, Fixture.Catalog, Evidence, Case.Id);
}

bool CheckProtect(FAutomationTestBase& Test, const FCatalogFixture& Fixture,
	const FCase& Case, int32 Index)
{
	const FName MoveId(Case.Id);
	FRunEvidence Evidence;
	const FDriveFunction Drive = [MoveId](FBattleEngine& Engine, FRunEvidence& Run,
		FString& Error)
	{ return RunTurn(Engine, Run, Error, MoveId, FName(TEXT("Move.Protect")), false); };
	if (!RunScenario(Test, Fixture, MakeSpec({MoveId}, {FName(TEXT("Move.Protect"))}, Index),
		Drive, Evidence, FString(Case.Id) + TEXT(" Protect"))) return false;
	const FBattleEvent* Used = FindActionEvent(Evidence.Replay, MoveId, EBattleEventType::MoveUsed);
	const FBattleObservedBattler* Target = Evidence.Replay.GetFinalSnapshot().FindObservedBattler(
		MakeNumericId<FBattlerId>(21));
	const FBattlePartyEntrySetup* Actor = Evidence.Replay.GetFinalSnapshot().FindBattler(
		MakeNumericId<FBattlerId>(11));
	int32 Stage = 0;
	return Test.TestTrue(FString(Case.Id) + TEXT(" Protect blocks only opposing stage effect"),
		Used != nullptr && CountActionEvents(Evidence.Replay, Used->GetActionId(), EBattleEventType::Protected) == 1
		&& CountActionEvents(Evidence.Replay, Used->GetActionId(), EBattleEventType::StatStageChanged) == 0
		&& Target != nullptr && Target->StatStages.TryGetStage(Case.Stat, Stage) && Stage == 0
		&& Actor != nullptr && Actor->Moves[0].CurrentPP == Case.PP - 1);
}

bool CheckSubstituteOrMist(FAutomationTestBase& Test, const FCatalogFixture& Fixture,
	const FCase& Case, bool bMist, int32 Index)
{
	const FName MoveId(Case.Id);
	const FName Defense = bMist ? FName(TEXT("Move.Mist")) : FName(TEXT("Move.Substitute"));
	FRunEvidence Evidence;
	const FDriveFunction Drive = [MoveId, Defense](FBattleEngine& Engine,
		FRunEvidence& Run, FString& Error)
	{
		return RunTurn(Engine, Run, Error, FName(TEXT("Move.NastyPlot")), Defense, true)
			&& RunTurn(Engine, Run, Error, MoveId, FName(TEXT("Move.NastyPlot")), false);
	};
	if (!RunScenario(Test, Fixture,
		MakeSpec({FName(TEXT("Move.NastyPlot")), MoveId}, {Defense, FName(TEXT("Move.NastyPlot"))}, Index),
		Drive, Evidence, FString(Case.Id) + (bMist ? TEXT(" Mist") : TEXT(" Substitute")))) return false;
	const FBattleEvent* Used = FindActionEvent(Evidence.Replay, MoveId, EBattleEventType::MoveUsed);
	const FBattleObservedBattler* Target = Evidence.Replay.GetFinalSnapshot().FindObservedBattler(
		MakeNumericId<FBattlerId>(21));
	const FBattlePartyEntrySetup* Actor = Evidence.Replay.GetFinalSnapshot().FindBattler(
		MakeNumericId<FBattlerId>(11));
	const int32 ExpectedStage = !bMist && FCString::Strcmp(Case.Id, TEXT("Move.Growl")) == 0
		? -1 : 0;
	int32 Stage = 0;
	return Test.TestTrue(FString(Case.Id) + (bMist ? TEXT(" Mist") : TEXT(" Substitute"))
		+ TEXT(" stage, PP, and public events"),
		Used != nullptr && Target != nullptr && Actor != nullptr
		&& Target->StatStages.TryGetStage(Case.Stat, Stage) && Stage == ExpectedStage
		&& Actor->Moves.Num() == 2 && Actor->Moves[1].CurrentPP == Case.PP - 1
		&& CountActionEvents(Evidence.Replay, Used->GetActionId(), EBattleEventType::StatStageChanged)
			== (ExpectedStage == 0 ? 0 : 1));
}

bool CheckBoostedEvasionMiss(FAutomationTestBase& Test, const FCatalogFixture& Fixture,
	const FCase& Case, int32 Index)
{
	const FName MoveId(Case.Id);
	const FName Boost(TEXT("Move.DoubleTeam"));
	for (uint64 Seed = 1; Seed <= 64; ++Seed)
	{
		FRunEvidence Evidence;
		const FDriveFunction Drive = [MoveId, Boost](FBattleEngine& Engine,
			FRunEvidence& Run, FString& Error)
		{
			return RunTurn(Engine, Run, Error, FName(TEXT("Move.NastyPlot")), Boost, true)
				&& RunTurn(Engine, Run, Error, MoveId, FName(TEXT("Move.NastyPlot")), false);
		};
		if (!RunScenario(Test, Fixture,
			MakeSpec({FName(TEXT("Move.NastyPlot")), MoveId}, {Boost, FName(TEXT("Move.NastyPlot"))}, Index),
			Drive, Evidence, FString(Case.Id) + TEXT(" boosted evasion"), Seed)) return false;
		const FBattleEvent* Used = FindActionEvent(Evidence.Replay, MoveId, EBattleEventType::MoveUsed);
		if (Used == nullptr || CountActionEvents(Evidence.Replay, Used->GetActionId(),
			EBattleEventType::Missed) == 0) continue;
		const FBattleObservedBattler* Target = Evidence.Replay.GetFinalSnapshot().FindObservedBattler(
			MakeNumericId<FBattlerId>(21));
		const FBattlePartyEntrySetup* Actor = Evidence.Replay.GetFinalSnapshot().FindBattler(
			MakeNumericId<FBattlerId>(11));
		int32 Stage = 0;
		int32 Evasion = 0;
		return Test.TestTrue(FString(Case.Id) + TEXT(" boosted-evasion miss has no stage effect"),
			Target != nullptr && Actor != nullptr
			&& Target->StatStages.TryGetStage(Case.Stat, Stage)
			&& Stage == (Case.Stat == EBattleStat::Evasion ? 1 : 0)
			&& Target->StatStages.TryGetStage(EBattleStat::Evasion, Evasion) && Evasion == 1
			&& Actor->Moves[1].CurrentPP == Case.PP - 1
			&& CountActionEvents(Evidence.Replay, Used->GetActionId(), EBattleEventType::StatStageChanged) == 0);
	}
	return Test.TestTrue(FString(Case.Id) + TEXT(" deterministic boosted-evasion miss exists"), false);
}

bool CheckStageCap(FAutomationTestBase& Test, const FCatalogFixture& Fixture,
	const FCase& Case, int32 Turns, int32 Index)
{
	const FName MoveId(Case.Id);
	FRunEvidence Evidence;
	const FDriveFunction Drive = [MoveId, Turns](FBattleEngine& Engine,
		FRunEvidence& Run, FString& Error)
	{
		for (int32 Turn = 0; Turn < Turns; ++Turn)
			if (!RunTurn(Engine, Run, Error, MoveId, FName(TEXT("Move.NastyPlot")),
				Turn < Turns - 1)) return false;
		return true;
	};
	if (!RunScenario(Test, Fixture, MakeSpec({MoveId}, {FName(TEXT("Move.NastyPlot"))}, Index),
		Drive, Evidence, FString(Case.Id) + TEXT(" stage cap"))) return false;
	const FBattleObservedBattler* Subject = Evidence.Replay.GetFinalSnapshot().FindObservedBattler(
		MakeNumericId<FBattlerId>(Case.bSelf ? 11 : 21));
	const FBattlePartyEntrySetup* Actor = Evidence.Replay.GetFinalSnapshot().FindBattler(
		MakeNumericId<FBattlerId>(11));
	const FBattleEvent* Used = FindActionEvent(Evidence.Replay, MoveId, EBattleEventType::MoveUsed);
	int32 Stage = 0;
	return Test.TestTrue(FString(Case.Id) + TEXT(" clamps at stage bound and announces cap"),
		Subject != nullptr && Actor != nullptr && Used != nullptr
		&& Subject->StatStages.TryGetStage(Case.Stat, Stage)
		&& Stage == (Case.bSelf ? 6 : -6)
		&& Actor->Moves[0].CurrentPP == Case.PP - Turns
		&& HasEvent(Evidence.Replay, EBattleEventType::EffectCapped));
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleDexPart2EvasionSpreadStatStagesTest,
	"PokemonSolarus.Battle.DexPart2.EvasionSpreadStatStages",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBattleDexPart2EvasionSpreadStatStagesTest::RunTest(const FString&)
{
	using namespace BattleCanonicalIntegrationTestSupport;
	using namespace BattleDexPart2EvasionSpreadStatStagesPrivate;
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
		bValid &= CheckApplied(*this, Fixture, Case, Index);
	}
	bValid &= CheckProtect(*this, Fixture, Cases[1], 10);
	bValid &= CheckProtect(*this, Fixture, Cases[2], 11);
	bValid &= CheckSubstituteOrMist(*this, Fixture, Cases[1], false, 12);
	bValid &= CheckSubstituteOrMist(*this, Fixture, Cases[2], false, 13);
	bValid &= CheckSubstituteOrMist(*this, Fixture, Cases[1], true, 14);
	bValid &= CheckSubstituteOrMist(*this, Fixture, Cases[2], true, 15);
	bValid &= CheckBoostedEvasionMiss(*this, Fixture, Cases[1], 16);
	bValid &= CheckBoostedEvasionMiss(*this, Fixture, Cases[2], 17);
	bValid &= CheckStageCap(*this, Fixture, Cases[0], 7, 18);
	bValid &= CheckStageCap(*this, Fixture, Cases[2], 4, 19);
	return bValid;
}

#endif // WITH_DEV_AUTOMATION_TESTS
