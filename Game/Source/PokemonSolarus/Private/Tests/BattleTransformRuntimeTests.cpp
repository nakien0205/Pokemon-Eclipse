#if WITH_DEV_AUTOMATION_TESTS

// Engine-level rows for a transformed battler: capture, stat refresh, checkpoint identity, the
// opponent's choices, and replay equality. The move's own rules are BattleMoveBehaviorTransformTests.

#include "BattleAtomicCheckpointTestHarness.h"
#include "BattleCanonicalIntegrationTestSupport.h"
#include "Battle/BattleEngineCheckpointState.h"
#include "Battle/BattleTransform.h"
#include "Misc/AutomationTest.h"

namespace BattleEnginePreMovePrivate
{
	bool ArePreMoveBattlersIdentical(
		const FBattleBattlerState& Left,
		const FBattleBattlerState& Right);
}

namespace BattleTransformRuntimePrivate
{
	using namespace BattleCanonicalIntegrationTestSupport;

	/** A Clefable against a Ditto whose only move is Transform. */
	FSetupSpec MakeDittoSpec(const uint64 BattleValue, const EBattleEncounterKind Kind)
	{
		FSetupSpec Spec;
		Spec.BattleValue = BattleValue;
		Spec.EncounterKind = Kind;
		Spec.Trainers = {
			{1, EBattleSide::Player, EBattleTrainerRole::Player, EBattleDecisionController::Human,
				{{TEXT("Item.PokeBall"), 1}}},
			{2, EBattleSide::Opponent, EBattleTrainerRole::Opponent, EBattleDecisionController::EnemyAI, {}}};
		Spec.Battlers.Add({1, 11, 0, TEXT("Species.Clefable"), TEXT("Nature.Hardy"), TEXT("Ability.MagicGuard"),
			{TEXT("Move.Harden"), TEXT("Move.Tackle")}});
		Spec.Battlers.Add({2, 21, 0, TEXT("Species.Ditto"), TEXT("Nature.Hardy"), TEXT("Ability.Limber"),
			{TEXT("Move.Transform"), TEXT("Move.Harden")}});
		Spec.Active = {{EBattleSide::Player, EBattlePosition::Left, 1, 11},
			{EBattleSide::Opponent, EBattlePosition::Left, 2, 21}};
		if (Kind == EBattleEncounterKind::Wild)
		{
			Spec.Policies.bRunAllowed = true;
			Spec.Policies.bBagAllowed = true;
			Spec.Policies.bCaptureAllowed = true;
			Spec.CaptureCapacity = {1, 4};
			Spec.CaptureProgression.bHasSnapshot = true;
		}
		return Spec;
	}

	bool TryFinishTurn(FBattleEngine& Engine, FRunEvidence& Evidence, FString& Error)
	{
		return ExecuteLockedQueue(Engine, Evidence, Error)
			&& (Engine.GetSnapshot().GetPhase() != EBattlePhase::EndOfTurn
				|| ResolveEndTurn(Engine, Evidence, Error));
	}

	/** Submits the player's move, then lets the strategic policy choose for the opponent. */
	bool TryPlayPolicyTurn(FBattleEngine& Engine, FRunEvidence& Evidence, FString& Error)
	{
		FBattleRejection Rejection;
		if (Engine.GetPendingDecisionRequests().IsEmpty()
			&& !Engine.TryBeginActionDecisionSequence(Rejection))
		{
			Error = TEXT("The decision sequence could not begin.");
			return false;
		}
		const TArray<FBattleDecisionRequest> Requests = Engine.GetPendingDecisionRequests();
		FChoice Choice;
		Choice.DefinitionId = TEXT("Move.Harden");
		FBattleDecision Decision;
		if (Requests.Num() != 1 || !TryMakeDecision(Requests[0], Choice, Decision, Error))
		{
			return false;
		}
		if (!Engine.SubmitDecision(Decision).WasAccepted()
			|| !Engine.RunSingleOpponentStrategicPolicy().WasAccepted())
		{
			Error = TEXT("A decision was not accepted.");
			return false;
		}
		return TryFinishTurn(Engine, Evidence, Error);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleTransformCaptureTest,
	"PokemonSolarus.Battle.Transform.CaptureKeepsOwnForm",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleTransformCaptureTest::RunTest(const FString& Parameters)
{
	using namespace BattleTransformRuntimePrivate;
	FCatalogFixture Fixture;
	FString Error;
	if (!TryLoadProductionFixture(*this, Fixture, Error))
	{
		AddError(Error);
		return false;
	}
	// Turn 1 the wild Ditto uses the given move, turn 2 the player throws a ball that succeeds.
	uint32 PlainThreshold = 0;
	for (const TCHAR* DittoMove : {TEXT("Move.Harden"), TEXT("Move.Transform")})
	{
		const bool bTransforms = FCString::Strcmp(DittoMove, TEXT("Move.Transform")) == 0;
		FBattleSetup Setup;
		TUniquePtr<FBattleEngine> Engine;
		FBattleRejection Rejection;
		if (!TryBuildSetup(Fixture.Catalog, MakeDittoSpec(19410, EBattleEncounterKind::Wild), Setup, Error)
			|| !FBattleEngine::TryCreate(Setup, Fixture.Catalog,
				MakeUnique<BattleTest::FPurposeBattleRandom>(TArray<BattleTest::FBattleExpectedRandomDraw>()),
				Engine, Rejection))
		{
			AddError(TEXT("The wild battle could not begin. ") + Error);
			return false;
		}
		bool bThrow = false;
		const FChoiceProvider Provider = [&bThrow, DittoMove](
			const FBattleDecisionRequest& Request, FChoice& Choice, FString&)
		{
			const bool bPlayer = Request.GetDecisionOwnerTrainerId() == MakeNumericId<FTrainerId>(1);
			Choice.ActiveTarget = MakeActiveSlotId(
				bPlayer ? EBattleSide::Opponent : EBattleSide::Player, EBattlePosition::Left);
			Choice.Kind = bPlayer && bThrow ? EChoiceKind::Bag : EChoiceKind::Fight;
			Choice.DefinitionId = bPlayer
				? FName(bThrow ? TEXT("Item.PokeBall") : TEXT("Move.Harden"))
				: bThrow ? Request.GetLegalMoveIds()[0].GetDefinitionId().GetName() : FName(DittoMove);
			return true;
		};
		FRunEvidence Evidence;
		if (!LockTurn(*Engine, Provider, Evidence, Error) || !TryFinishTurn(*Engine, Evidence, Error))
		{
			AddError(Error);
			return false;
		}
		const FBattleBattlerState* Ditto = FBattleC09BWildFlowEngineFixture::GetState(*Engine)
			.FindBattler(MakeNumericId<FBattlerId>(21));
		TestEqual(TEXT("Ditto is transformed before the throw"), Ditto->IsTransformed(), bTransforms);
		bThrow = true;
		if (!LockTurn(*Engine, Provider, Evidence, Error)
			|| !ExecuteLockedQueue(*Engine, Evidence, Error))
		{
			AddError(Error);
			return false;
		}
		const FBattleEngineState& State = FBattleC09BWildFlowEngineFixture::GetState(*Engine);
		const FBattleEvent* Attempt = State.OrderedEvents.FindByPredicate([](const FBattleEvent& Event)
			{ return Event.GetType() == EBattleEventType::CaptureAttempted; });
		if (!TestTrue(TEXT("The capture is attempted"), Attempt != nullptr && Attempt->GetCapture().IsSet())
			|| !TestEqual(TEXT("One capture is pending"), State.PendingCaptures.Num(), 1))
		{
			return false;
		}
		const uint32 Threshold = Attempt->GetCapture()->ShakeThreshold;
		PlainThreshold = bTransforms ? PlainThreshold : Threshold;
		TestEqual(TEXT("The catch rate stays Ditto's"), Threshold, PlainThreshold);
		const FBattlePendingCaptureState& Captured = State.PendingCaptures[0];
		TestEqual(TEXT("The captured species is Ditto"),
			Captured.SpeciesFormId, MakeDefinitionId<FSpeciesFormId>(TEXT("Species.Ditto")));
		if (TestEqual(TEXT("The captured moves are Ditto's own"), Captured.Moves.Num(), 2))
		{
			TestEqual(TEXT("The first captured move"),
				Captured.Moves[0].MoveId, MakeDefinitionId<FMoveId>(TEXT("Move.Transform")));
			TestEqual(TEXT("Transform keeps its spent PP"), Captured.Moves[0].CurrentPP, bTransforms ? 9 : 10);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleTransformReplayTest,
	"PokemonSolarus.Battle.Transform.OpponentPolicyAndReplay",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleTransformReplayTest::RunTest(const FString& Parameters)
{
	using namespace BattleTransformRuntimePrivate;
	FCatalogFixture Fixture;
	FString Error;
	FSetupSpec Spec = MakeDittoSpec(19411, EBattleEncounterKind::Trainer);
	Spec.Battlers[1].MoveIds = {TEXT("Move.Transform")};
	FBattleSetup Setup;
	if (!TryLoadProductionFixture(*this, Fixture, Error)
		|| !TryBuildSetup(Fixture.Catalog, Spec, Setup, Error))
	{
		AddError(Error);
		return false;
	}
	const FDriveFunction Drive = [](FBattleEngine& Engine, FRunEvidence& Evidence, FString& DriveError)
	{
		for (int32 Turn = 0; Turn < 3; ++Turn)
		{
			if (!TryPlayPolicyTurn(Engine, Evidence, DriveError))
			{
				return false;
			}
		}
		return true;
	};
	FRunEvidence Evidence;
	const bool bTwins = RunDeterministicTwins(
		*this, TEXT("transformed opponent"), Fixture.Catalog, Setup, Drive, &Evidence);
	TestEqual(TEXT("The opponent transforms once"),
		CountEvents(Evidence.Replay, EBattleEventType::Transformed), 1);
	TestEqual(TEXT("Both battlers use a move on every turn"),
		CountEvents(Evidence.Replay, EBattleEventType::MoveUsed), 6);
	const FBattleObservedBattler* Ditto = Evidence.Replay.GetFinalSnapshot()
		.FindObservedBattler(MakeNumericId<FBattlerId>(21));
	if (TestNotNull(TEXT("The final snapshot observes Ditto"), Ditto))
	{
		TestEqual(TEXT("Its form is Clefable"),
			Ditto->SpeciesFormId, MakeDefinitionId<FSpeciesFormId>(TEXT("Species.Clefable")));
		TestEqual(TEXT("Its own species is Ditto"),
			Ditto->OwnSpeciesFormId, MakeDefinitionId<FSpeciesFormId>(TEXT("Species.Ditto")));
	}
	return bTwins && ValidateGlobalInvariants(*this, Fixture.Catalog, Evidence, TEXT("transformed opponent"));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleTransformStatRefreshTest,
	"PokemonSolarus.Battle.Transform.StatRefreshUpdatesOwnForm",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleTransformStatRefreshTest::RunTest(const FString& Parameters)
{
	using namespace BattleTransformRuntimePrivate;
	FCatalogFixture Fixture;
	FString Error;
	// The player's Ditto copies a one-HP Clefable, then knocks it out with the copied Tackle.
	FSetupSpec Spec = MakeDittoSpec(19413, EBattleEncounterKind::Trainer);
	Spec.Battlers[0].SpeciesId = TEXT("Species.Ditto");
	Spec.Battlers[0].AbilityId = TEXT("Ability.Limber");
	Spec.Battlers[0].MoveIds = {TEXT("Move.Transform")};
	Spec.Battlers[1].SpeciesId = TEXT("Species.Clefable");
	Spec.Battlers[1].AbilityId = TEXT("Ability.MagicGuard");
	Spec.Battlers[1].MoveIds = {TEXT("Move.Tackle"), TEXT("Move.Harden")};
	Spec.Battlers[1].CurrentHP = 1;
	Spec.Battlers.Add({2, 22, 1, TEXT("Species.Clefable"), TEXT("Nature.Hardy"), TEXT("Ability.MagicGuard"),
		{TEXT("Move.Harden")}});
	FBattleSetup Setup;
	TUniquePtr<FBattleEngine> Engine;
	FBattleRejection Rejection;
	if (!TryLoadProductionFixture(*this, Fixture, Error)
		|| !TryBuildSetup(Fixture.Catalog, Spec, Setup, Error)
		|| !FBattleEngine::TryCreate(Setup, Fixture.Catalog, MakeUnique<FSeededBattleRandom>(5), Engine, Rejection))
	{
		AddError(TEXT("The battle could not begin. ") + Error);
		return false;
	}
	const TCHAR* PlayerMove = TEXT("Move.Transform");
	const FChoiceProvider Provider = [&PlayerMove](
		const FBattleDecisionRequest& Request, FChoice& Choice, FString&)
	{
		const bool bPlayer = Request.GetDecisionOwnerTrainerId() == MakeNumericId<FTrainerId>(1);
		Choice.DefinitionId = FName(bPlayer ? PlayerMove : TEXT("Move.Harden"));
		Choice.ActiveTarget = MakeActiveSlotId(
			bPlayer ? EBattleSide::Opponent : EBattleSide::Player, EBattlePosition::Left);
		return true;
	};
	FRunEvidence Evidence;
	if (!LockTurn(*Engine, Provider, Evidence, Error) || !TryFinishTurn(*Engine, Evidence, Error))
	{
		AddError(Error);
		return false;
	}
	PlayerMove = TEXT("Move.Tackle");
	if (!LockTurn(*Engine, Provider, Evidence, Error))
	{
		AddError(Error);
		return false;
	}
	// Equal Speed: either battler may act first.
	TOptional<uint64> Checkpoint;
	for (int32 Action = 0; Action < 2 && !Checkpoint.IsSet(); ++Action)
	{
		if (!Engine->BeginNextLockedAction().WasAccepted()
			|| !Engine->CommitCurrentMoveAfterPreMoveGates().WasAccepted()
			|| !Engine->ResolveCurrentMoveTargets().WasAccepted())
		{
			AddError(TEXT("A turn 2 move was rejected."));
			return false;
		}
		const FBattleResolution Effects = Engine->ExecuteCurrentMoveEffects();
		for (const FBattleEvent& Event : Effects.GetEvents())
		{
			if (Event.GetType() == EBattleEventType::OpponentRemovalCheckpoint)
			{
				Checkpoint = Event.GetEventOrdinal();
			}
		}
	}
	const FBattlerId DittoId = MakeNumericId<FBattlerId>(11);
	const FBattleEngineState& State = FBattleC09BWildFlowEngineFixture::GetState(*Engine);
	const FBattleBattlerState Before = *State.FindBattler(DittoId);
	if (!TestTrue(TEXT("The knockout opens a refresh checkpoint"), Checkpoint.IsSet())
		|| !TestTrue(TEXT("Ditto is still transformed"), Before.IsTransformed()))
	{
		return false;
	}

	FBattleBetweenActionsStatRefresh Refresh;
	Refresh.StateVersion = Engine->GetSnapshot().GetStateVersion();
	Refresh.OpponentRemovalCheckpointEventOrdinal = *Checkpoint;
	Refresh.BattlerId = DittoId;
	Refresh.NewLevel = 51;
	Refresh.NewStats = Before.GetOwnStats();
	Refresh.NewStats.MaxHP += 1;
	Refresh.NewStats.Attack += 1;
	Refresh.NewCurrentHP = Before.CurrentHP;
	if (!TestTrue(TEXT("The refresh is accepted"), Engine->ApplyBetweenActionsStatRefresh(Refresh).WasAccepted()))
	{
		return false;
	}
	const FBattleBattlerState& After = *State.FindBattler(DittoId);
	TestTrue(TEXT("Ditto stays transformed"), After.IsTransformed());
	TestEqual(TEXT("The own Attack is refreshed"), After.GetOwnStats().Attack, Refresh.NewStats.Attack);
	TestEqual(TEXT("The copied Attack stays"), After.PermanentStats.Attack, Before.PermanentStats.Attack);
	TestEqual(TEXT("The maximum HP is refreshed"), After.PermanentStats.MaxHP, Refresh.NewStats.MaxHP);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleTransformIdentityTest,
	"PokemonSolarus.Battle.Transform.CheckpointIdentity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleTransformIdentityTest::RunTest(const FString& Parameters)
{
	using namespace BattleTransformRuntimePrivate;
	FCatalogFixture Fixture;
	FString Error;
	FBattleSetup Setup;
	TUniquePtr<FBattleEngine> Engine;
	FBattleRejection Rejection;
	if (!TryLoadProductionFixture(*this, Fixture, Error)
		|| !TryBuildSetup(Fixture.Catalog, MakeDittoSpec(19412, EBattleEncounterKind::Trainer), Setup, Error)
		|| !FBattleEngine::TryCreate(Setup, Fixture.Catalog, MakeUnique<FSeededBattleRandom>(5), Engine, Rejection))
	{
		AddError(TEXT("The battle could not begin. ") + Error);
		return false;
	}
	const FBattleEngineState& State = FBattleC09BWildFlowEngineFixture::GetState(*Engine);
	const FBattleBattlerState Before = *State.FindBattler(MakeNumericId<FBattlerId>(21));
	FBattleBattlerState After = Before;
	uint64 NextConditionOrdinal = 1;
	if (!TestTrue(TEXT("Ditto takes Clefable's form"), FBattleTransformRules::TryApplyForm(
			State.Catalog, *State.FindBattler(MakeNumericId<FBattlerId>(11)), NextConditionOrdinal, After)))
	{
		return false;
	}

	using namespace BattleEngineCheckpointStatePrivate;
	using BattleEnginePreMovePrivate::ArePreMoveBattlersIdentical;
	const FVoluntarySwitchBattlerIdentity Identity = MakeVoluntarySwitchBattlerIdentity(Before);
	TestTrue(TEXT("An unchanged battler matches the switch identity"),
		MatchesVoluntarySwitchBattlerIdentity(Before, Identity));
	FBattleBattlerState OnlyMarked = Before;
	OnlyMarked.OwnForm = After.OwnForm;
	TestFalse(TEXT("A transformation makes the switch identity stale"),
		MatchesVoluntarySwitchBattlerIdentity(OnlyMarked, Identity));
	TestTrue(TEXT("Equal transformed battlers match"), ArePreMoveBattlersIdentical(After, After));
	FBattleBattlerState OtherOwnPP = After;
	--OtherOwnPP.OwnForm->Moves[0].CurrentPP;
	TestFalse(TEXT("A changed own form makes the move identity stale"),
		ArePreMoveBattlersIdentical(After, OtherOwnPP));

	After.ResetFieldForm();
	TestTrue(TEXT("Leaving the field restores the whole battler"), ArePreMoveBattlersIdentical(Before, After));
	return true;
}

#endif
