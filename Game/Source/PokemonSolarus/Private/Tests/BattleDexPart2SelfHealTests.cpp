#include "BattleCanonicalIntegrationTestSupport.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleEffectExecutor.h"
#include "Misc/AutomationTest.h"

namespace BattleDexPart2SelfHealPrivate
{
using namespace BattleCanonicalIntegrationTestSupport;

FSetupSpec MakeSpec(const FName MoveId, const bool bInjured, const int32 Index)
{
	FSetupSpec Spec;
	Spec.BattleValue = 15800 + Index;
	Spec.Format = EBattleFormat::Single;
	Spec.Trainers = {
		{1, EBattleSide::Player, EBattleTrainerRole::Player, EBattleDecisionController::Human, {}},
		{2, EBattleSide::Opponent, EBattleTrainerRole::Opponent, EBattleDecisionController::EnemyAI, {}}};
	FBattlerSpec Player;
	Player.TrainerValue = 1;
	Player.BattlerValue = 11;
	Player.SpeciesId = MoveId == FName(TEXT("Move.SoftBoiled"))
		? FName(TEXT("Species.Chansey")) : FName(TEXT("Species.Slowbro"));
	Player.AbilityId = MoveId == FName(TEXT("Move.SoftBoiled"))
		? FName(TEXT("Ability.NaturalCure")) : FName(TEXT("Ability.Oblivious"));
	Player.MoveIds = {MoveId};
	Player.CurrentHP = bInjured ? 20 : INDEX_NONE;
	Spec.Battlers.Add(Player);
	FBattlerSpec Opponent;
	Opponent.TrainerValue = 2;
	Opponent.BattlerValue = 21;
	Opponent.SpeciesId = FName(TEXT("Species.Charizard"));
	Opponent.AbilityId = FName(TEXT("Ability.Blaze"));
	Opponent.MoveIds = {FName(TEXT("Move.NastyPlot"))};
	Spec.Battlers.Add(Opponent);
	Spec.Active = {
		{EBattleSide::Player, EBattlePosition::Left, 1, 11},
		{EBattleSide::Opponent, EBattlePosition::Left, 2, 21}};
	return Spec;
}

bool RunTurn(FBattleEngine& Engine, FRunEvidence& Evidence, FString& Error,
	const FName PlayerMove)
{
	const FChoiceProvider Provider = [PlayerMove](const FBattleDecisionRequest& Request,
		FChoice& Out, FString&)
	{
		const bool bPlayer = Request.GetDecisionOwnerTrainerId() == MakeNumericId<FTrainerId>(1);
		Out.Kind = EChoiceKind::Fight;
		Out.DefinitionId = bPlayer ? PlayerMove : FName(TEXT("Move.NastyPlot"));
		Out.ActiveTarget = MakeActiveSlotId(
			bPlayer ? EBattleSide::Opponent : EBattleSide::Player, EBattlePosition::Left);
		return true;
	};
	return LockTurn(Engine, Provider, Evidence, Error)
		&& ExecuteLockedQueue(Engine, Evidence, Error);
}

const FBattleEvent* FindActionEvent(const FBattleReplayRecord& Replay,
	const FName MoveId, const EBattleEventType Type)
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

int32 CountActionEvents(const FBattleReplayRecord& Replay, const FActionId ActionId,
	const EBattleEventType Type)
{
	int32 Count = 0;
	for (const FBattleResolution& Resolution : Replay.GetResolutions())
		for (const FBattleEvent& Event : Resolution.GetEvents())
			if (Event.GetActionId() == ActionId && Event.GetType() == Type) ++Count;
	return Count;
}

bool CheckCase(FAutomationTestBase& Test, const FCatalogFixture& Fixture,
	const FName MoveId, const bool bInjured, const int32 Index)
{
	const FSetupSpec Spec = MakeSpec(MoveId, bInjured, Index);
	FBattleSetup Setup;
	FString Error;
	if (!TryBuildSetup(Fixture.Catalog, Spec, Setup, Error))
	{
		Test.AddError(Error);
		return false;
	}
	FRunEvidence Evidence;
	const FDriveFunction Drive = [MoveId](FBattleEngine& Engine,
		FRunEvidence& Run, FString& OutError)
	{
		return RunTurn(Engine, Run, OutError, MoveId);
	};
	if (!RunDeterministicTwins(Test, MoveId.ToString()
		+ (bInjured ? TEXT(" injured") : TEXT(" full HP")), Fixture.Catalog,
		Setup, Drive, &Evidence, 5)) return false;
	const FBattleEvent* Used = FindActionEvent(Evidence.Replay, MoveId, EBattleEventType::MoveUsed);
	const FBattleEvent* Completed = FindActionEvent(Evidence.Replay, MoveId, EBattleEventType::ActionCompleted);
	if (!Test.TestNotNull(TEXT("Self-heal MoveUsed"), Used)
		|| !Test.TestNotNull(TEXT("Self-heal ActionCompleted"), Completed)) return false;
	const FBattleObservedBattler* User = Evidence.Replay.GetFinalSnapshot().FindObservedBattler(
		MakeNumericId<FBattlerId>(11));
	const FBattleObservedBattler* Foe = Evidence.Replay.GetFinalSnapshot().FindObservedBattler(
		MakeNumericId<FBattlerId>(21));
	const FBattlePartyEntrySetup* Actor = Evidence.Replay.GetFinalSnapshot().FindBattler(
		MakeNumericId<FBattlerId>(11));
	bool bValid = Test.TestTrue(TEXT("Self-heal uses PP and only user HP"),
		User != nullptr && Foe != nullptr && Actor != nullptr
		&& Actor->Moves.Num() == 1 && Actor->Moves[0].CurrentPP == 9
		&& Foe->CurrentHP == Foe->MaxHP);
	if (User == nullptr) return false;
	const FBattleEvent* Result = FindActionEvent(Evidence.Replay, MoveId,
		bInjured ? EBattleEventType::Healing : EBattleEventType::EffectCapped);
	bValid &= Test.TestNotNull(TEXT("Expected self-heal result event"), Result);
	if (Result == nullptr) return false;
	const int32 ExpectedHP = bInjured
		? FMath::Min(User->MaxHP, 20 + (User->MaxHP + 1) / 2) : User->MaxHP;
	bValid &= Test.TestEqual(TEXT("Half-HP rounding and cap"), User->CurrentHP, ExpectedHP);
	bValid &= Test.TestTrue(TEXT("One self target and ordered result"),
		Result->GetTargets().Num() == 1
		&& Result->GetTargets()[0].BattlerId == MakeNumericId<FBattlerId>(11)
		&& Used->GetEventOrdinal() < Result->GetEventOrdinal()
		&& Result->GetEventOrdinal() < Completed->GetEventOrdinal());
	bValid &= Test.TestEqual(TEXT("Exactly one result event"),
		CountActionEvents(Evidence.Replay, Used->GetActionId(), Result->GetType()), 1);
	int32 AccuracyDraws = 0;
	for (const FBattleRandomDraw& Draw : Evidence.Replay.GetRandomTrace())
		if (Draw.ActionId == Used->GetActionId()
			&& Draw.RulePurpose == FBattleEffectExecutor::GetAccuracyRulePurpose()) ++AccuracyDraws;
	bValid &= Test.TestEqual(TEXT("No accuracy draw for self heal"), AccuracyDraws, 0);
	if (bInjured)
	{
		const FBattleEvent* Changed = FindActionEvent(Evidence.Replay, MoveId, EBattleEventType::HPChanged);
		bValid &= Test.TestTrue(TEXT("Healing precedes matching HPChanged"),
			Changed != nullptr && Result->GetEventOrdinal() < Changed->GetEventOrdinal()
			&& Changed->GetNumericDelta().IsSet()
			&& Changed->GetNumericDelta().GetValue() == ExpectedHP - 20);
	}
	else
	{
		bValid &= Test.TestTrue(TEXT("Full HP cap has zero delta and no healing"),
			Result->GetNumericBefore() == TOptional<int64>(User->MaxHP)
			&& Result->GetNumericAfter() == TOptional<int64>(User->MaxHP)
			&& Result->GetNumericDelta() == TOptional<int64>(0)
			&& CountActionEvents(Evidence.Replay, Used->GetActionId(), EBattleEventType::Healing) == 0
			&& CountActionEvents(Evidence.Replay, Used->GetActionId(), EBattleEventType::HPChanged) == 0);
	}
	return bValid && ValidateGlobalInvariants(Test, Fixture.Catalog, Evidence, MoveId.ToString());
}

bool CheckStaleSelection(FAutomationTestBase& Test, const FCatalogFixture& Fixture)
{
	FBattleSetup Setup;
	FString Error;
	if (!TryBuildSetup(Fixture.Catalog,
		MakeSpec(FName(TEXT("Move.SoftBoiled")), true, 10), Setup, Error))
	{
		Test.AddError(Error);
		return false;
	}
	TUniquePtr<FBattleEngine> Engine;
	FBattleRejection Rejection;
	if (!FBattleEngine::TryCreate(Setup, Fixture.Catalog,
		MakeUnique<FSeededBattleRandom>(5), Engine, Rejection)
		|| !Engine->TryBeginActionDecisionSequence(Rejection))
	{
		Test.AddError(TEXT("Could not start the stale self-heal selection scenario."));
		return false;
	}
	const TArray<FBattleDecisionRequest> Requests = Engine->GetPendingDecisionRequests();
	if (!Test.TestTrue(TEXT("Self-heal selection request exists"), Requests.Num() == 1)) return false;
	FBattleDecision Stale;
	if (!Test.TestTrue(TEXT("Stale typed self-heal decision can be constructed"),
		FBattleDecision::TryCreateAutomaticallyTargetedFight(
			Requests[0].GetStateVersion() + 1,
			Requests[0].GetDecisionOwnerTrainerId(),
			Requests[0].GetActingBattlerId(),
			MakeDefinitionId<FMoveId>(TEXT("Move.SoftBoiled")), Stale))) return false;
	const FBattleSnapshot Before = Engine->GetSnapshot();
	const FBattleObservedBattler* UserBefore = Before.FindObservedBattler(
		MakeNumericId<FBattlerId>(11));
	const int32 ResolutionCount = Engine->ExportReplayRecord().GetResolutions().Num();
	const FBattleResolution Result = Engine->SubmitDecision(Stale);
	const FBattleSnapshot After = Engine->GetSnapshot();
	const FBattleObservedBattler* UserAfter = After.FindObservedBattler(
		MakeNumericId<FBattlerId>(11));
	return Test.TestTrue(TEXT("Stale self-heal choice records rejection without HP, PP, or state-version change"),
		!Result.WasAccepted()
		&& Result.GetRejection().Reason == EBattleRejectionReason::StaleStateVersion
		&& Result.GetEvents().Num() == 1
		&& Result.GetEvents()[0].GetType() == EBattleEventType::DecisionRejected
		&& Before.GetStateVersion() == After.GetStateVersion()
		&& Before.GetPhase() == After.GetPhase()
		&& UserBefore != nullptr && UserAfter != nullptr
		&& UserBefore->CurrentHP == UserAfter->CurrentHP
		&& UserBefore->Moves.Num() == 1 && UserAfter->Moves.Num() == 1
		&& UserBefore->Moves[0].CurrentPP == UserAfter->Moves[0].CurrentPP
		&& Engine->ExportReplayRecord().GetResolutions().Num() == ResolutionCount + 1
		&& Engine->GetPendingDecisionRequests().Num() == 1);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleDexPart2SelfHealTest,
	"PokemonSolarus.Battle.DexPart2.SelfHeal",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBattleDexPart2SelfHealTest::RunTest(const FString&)
{
	using namespace BattleCanonicalIntegrationTestSupport;
	using namespace BattleDexPart2SelfHealPrivate;
	FCatalogFixture Fixture;
	FString Error;
	if (!TryLoadProductionFixture(*this, Fixture, Error))
	{
		AddError(Error);
		return false;
	}
	bool bValid = true;
	for (int32 Index = 0; Index < 2; ++Index)
	{
		const FName MoveId(Index == 0 ? TEXT("Move.SoftBoiled") : TEXT("Move.SlackOff"));
		const FBattleMoveDefinition* Move = Fixture.Catalog.FindMove(MakeDefinitionId<FMoveId>(
			Index == 0 ? TEXT("Move.SoftBoiled") : TEXT("Move.SlackOff")));
		if (!TestNotNull(TEXT("Self-heal catalog definition"), Move)) return false;
		bValid &= TestTrue(TEXT("Exact USUM half-HP self-heal descriptor"),
			Move->Type == EPokemonType::Normal && Move->Category == EBattleMoveCategory::Status
			&& Move->Power == 0 && Move->bAlwaysHits && Move->Accuracy == 0
			&& Move->bUsesPP && Move->BasePP == 10 && Move->bAllowsPPBoosts
			&& Move->Priority == 0 && Move->TargetClass == EBattleTargetClass::Self
			&& Move->Flags == EBattleMoveFlags::None && Move->Effects.Num() == 1
			&& Move->Effects[0].Kind == EBattleMoveEffectKind::Heal
			&& Move->Effects[0].Target == EBattleEffectTarget::User
			&& Move->Effects[0].MagnitudeNumerator == 1
			&& Move->Effects[0].MagnitudeDenominator == 2
			&& Move->Effects[0].Flags == EBattleMoveEffectFlags::MinimumOne);
		bValid &= CheckCase(*this, Fixture, MoveId, true, Index * 2);
		bValid &= CheckCase(*this, Fixture, MoveId, false, Index * 2 + 1);
	}
	bValid &= CheckStaleSelection(*this, Fixture);
	return bValid;
}

#endif // WITH_DEV_AUTOMATION_TESTS
