#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleBagItem.h"
#include "Battle/BattleEvent.h"
#include "Battle/BattleDataTableRuntimeSource.h"
#include "BattleOpponentPolicyTestSupport.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "UI/BattleGameMode.h"

class FBattleActionFeedbackTestFixture
{
public:
	static void SetPresentationDependencies(
		ABattleGameMode& GameMode,
		const FBattleRuntimeBundle& Bundle)
	{
		GameMode.LocalTrainerId = Bundle.LocalTrainerId;
		GameMode.BattleDisplayNames = Bundle.DisplayNames;
		GameMode.BattleMoveDisplays = Bundle.MoveDisplays;
	}

	static bool TryBuildFeedback(
		const ABattleGameMode& GameMode,
		const FBattleLockedAction& Action,
		const FBattleSnapshot& BeforeSnapshot,
		const TConstArrayView<FBattleEvent> Events,
		TArray<FText>& OutMessages,
		FString& OutError)
	{
		return GameMode.TryBuildFightActionFeedback(
			Action, BeforeSnapshot, Events, OutMessages, OutError);
	}
};

namespace BattleActionFeedbackTests
{
	using namespace BattleOpponentPolicyTestSupport;

	constexpr const TCHAR* RuntimeTablePath =
		TEXT("/Game/Data/Battle/Initial/DT_BattleRuntimeScenario.DT_BattleRuntimeScenario");

	bool ResolveCurrentFightAction(
		FBattleEngine& Engine,
		FBattleLockedAction* OutAction = nullptr,
		TArray<FBattleEvent>* OutEvents = nullptr)
	{
		const FBattleResolution Start = Engine.BeginNextLockedAction();
		const TOptional<FBattleLockedAction> Action = Engine.GetCurrentLockedAction();
		if (!Start.WasAccepted() || !Action.IsSet()
			|| Action->Decision.GetActionKind() != EBattleActionKind::Fight)
		{
			return false;
		}
		if (OutAction != nullptr)
		{
			*OutAction = Action.GetValue();
		}
		auto AppendEvents = [OutEvents](const FBattleResolution& Resolution)
		{
			if (OutEvents != nullptr)
			{
				OutEvents->Append(
					Resolution.GetEvents().GetData(), Resolution.GetEvents().Num());
			}
		};

		const FBattleResolution Commit = Engine.CommitCurrentMoveAfterPreMoveGates();
		if (!Commit.WasAccepted())
		{
			return false;
		}
		AppendEvents(Commit);
		if (!Engine.GetCurrentLockedAction().IsSet())
		{
			return true;
		}
		const FBattleResolution Targets = Engine.ResolveCurrentMoveTargets();
		if (!Targets.WasAccepted())
		{
			return false;
		}
		AppendEvents(Targets);
		if (!Engine.GetCurrentLockedAction().IsSet())
		{
			return true;
		}
		const FBattleResolution Effects = Engine.ExecuteCurrentMoveEffects();
		AppendEvents(Effects);
		return Effects.WasAccepted();
	}

	bool ResolveCompleteFightTurn(FBattleEngine& Engine)
	{
		while (Engine.GetSnapshot().GetPhase() == EBattlePhase::Locked
			|| Engine.GetSnapshot().GetPhase() == EBattlePhase::Resolving)
		{
			if (!ResolveCurrentFightAction(Engine))
			{
				return false;
			}
		}
		return Engine.GetSnapshot().GetPhase() == EBattlePhase::EndOfTurn
			&& Engine.ResolveEndTurn().WasAccepted();
	}

	bool TryCreateSwiftDecision(
		const FBattleDecisionRequest& Request,
		FBattleDecision& OutDecision)
	{
		const FMoveId SwiftId = MakeDefinitionId<FMoveId>(TEXT("Move.Swift"));
		if (!Request.GetLegalMoveIds().Contains(SwiftId))
		{
			return false;
		}
		if (Request.GetAutomaticallyTargetedMoveIds().Contains(SwiftId))
		{
			return FBattleDecision::TryCreateAutomaticallyTargetedFight(
				Request.GetStateVersion(),
				Request.GetDecisionOwnerTrainerId(),
				Request.GetActingBattlerId(),
				SwiftId,
				OutDecision);
		}
		const FBattleMoveTargetOption* Target =
			Request.GetLegalMoveTargets().FindByPredicate(
				[SwiftId](const FBattleMoveTargetOption& Option)
				{
					return Option.MoveId == SwiftId;
				});
		return Target != nullptr
			&& FBattleDecision::TryCreateFight(
				Request.GetStateVersion(),
				Request.GetDecisionOwnerTrainerId(),
				Request.GetActingBattlerId(),
				SwiftId,
				Target->ActiveSlotId,
				OutDecision);
	}

	bool SubmitCurrentSwiftTurn(FBattleEngine& Engine)
	{
		const TArray<FBattleDecisionRequest> Requests =
			Engine.GetPendingDecisionRequests();
		FBattleDecision PlayerDecision;
		return Requests.Num() == 1
			&& TryCreateSwiftDecision(Requests[0], PlayerDecision)
			&& Engine.SubmitDecision(PlayerDecision).WasAccepted()
			&& Engine.RunSingleOpponentUniformPolicy().WasAccepted()
			&& ResolveCompleteFightTurn(Engine);
	}

	bool SubmitCurrentFailedRunTurn(FBattleEngine& Engine)
	{
		const TArray<FBattleDecisionRequest> Requests =
			Engine.GetPendingDecisionRequests();
		if (Requests.Num() != 1
			|| !Requests[0].GetLegalActionKinds().Contains(EBattleActionKind::Run))
		{
			return false;
		}
		FBattleDecision RunDecision;
		if (!FBattleDecision::TryCreateSimpleAction(
			Requests[0].GetStateVersion(),
			Requests[0].GetRequestKind(),
			Requests[0].GetDecisionOwnerTrainerId(),
			Requests[0].GetActingBattlerId(),
			EBattleActionKind::Run,
			RunDecision)
			|| !Engine.SubmitDecision(RunDecision).WasAccepted()
			|| !Engine.RunSingleOpponentUniformPolicy().WasAccepted()
			|| !Engine.BeginNextLockedAction().WasAccepted())
		{
			return false;
		}
		const TOptional<FBattleLockedAction> Action = Engine.GetCurrentLockedAction();
		if (!Action.IsSet()
			|| Action->Decision.GetActionKind() != EBattleActionKind::Run
			|| !Engine.ExecuteCurrentWildAction().WasAccepted()
			|| Engine.GetSnapshot().GetOutcome() != EBattleOutcome::InProgress)
		{
			return false;
		}
		return ResolveCompleteFightTurn(Engine);
	}

	int32 CountActionEvent(
		const TConstArrayView<FBattleEvent> Events,
		const FActionId ActionId,
		const EBattleEventType Type)
	{
		int32 Count = 0;
		for (const FBattleEvent& Event : Events)
		{
			Count += Event.GetActionId() == ActionId && Event.GetType() == Type ? 1 : 0;
		}
		return Count;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleActionFeedbackRealRuntimeTurnTest,
	"PokemonSolarus.Battle.Step3.RuntimeFlow.RealOpponentFeedbackBeforeNextRequest",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleActionFeedbackRealRuntimeTurnTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattleActionFeedbackTests;

	FBattleRuntimeBundle Bundle;
	FBattleSelectionError SourceError;
	FBattleDataTableRuntimeSource Source{TSoftObjectPtr<UDataTable>(
		FSoftObjectPath(RuntimeTablePath))};
	if (!TestTrue(TEXT("The authored playable runtime loads"),
		Source.TryCreateInitialBattle(Bundle, SourceError)))
	{
		AddError(SourceError.Diagnostic);
		return false;
	}
	FBattleRejection Rejection;
	if (!TestTrue(TEXT("The authored Battle begins command selection"),
		Bundle.Engine->TryBeginActionDecisionSequence(Rejection)))
	{
		return false;
	}
	for (int32 Turn = 0; Turn < 3; ++Turn)
	{
		if (!TestTrue(TEXT("A real Swift turn resolves through the uniform opponent policy"),
			SubmitCurrentSwiftTurn(*Bundle.Engine)))
		{
			return false;
		}
	}
	if (!TestTrue(TEXT("A real failed Run lets Venusaur damage Charizard without damaging Venusaur"),
		SubmitCurrentFailedRunTurn(*Bundle.Engine)))
	{
		return false;
	}

	const TArray<FBattleDecisionRequest> BagRequests =
		Bundle.Engine->GetPendingDecisionRequests();
	if (!TestEqual(TEXT("One real player request precedes Bag use"), BagRequests.Num(), 1))
	{
		return false;
	}
	const FBattlerId PlayerBattlerId = BagRequests[0].GetActingBattlerId();
	FBattleDecision BagDecision;
	if (!TestTrue(TEXT("The authored Hyper Potion decision is constructed"),
		FBattleDecision::TryCreateBag(
			BagRequests[0].GetStateVersion(),
			BagRequests[0].GetDecisionOwnerTrainerId(),
			BagRequests[0].GetActingBattlerId(),
			FBattleBagItemRules::GetHyperPotionId(),
			MakePartySlotId(0),
			FActiveSlotId(),
			BagDecision)))
	{
		return false;
	}
	if (!TestTrue(TEXT("The real Bag decision and uniform opponent decision lock"),
		Bundle.Engine->SubmitDecision(BagDecision).WasAccepted()
			&& Bundle.Engine->RunSingleOpponentUniformPolicy().WasAccepted()))
	{
		return false;
	}
	if (!TestTrue(TEXT("The locked Bag action begins"),
		Bundle.Engine->BeginNextLockedAction().WasAccepted())
		|| !TestTrue(TEXT("The authored Hyper Potion transaction resolves"),
			Bundle.Engine->ExecuteCurrentBagItem().WasAccepted()))
	{
		return false;
	}

	const FBattleSnapshot BeforeOpponent =
		Bundle.Engine->GetSnapshotForObserver(Bundle.LocalTrainerId);
	FBattleLockedAction OpponentAction;
	TArray<FBattleEvent> OpponentEvents;
	if (!TestTrue(TEXT("The actual queued opponent action resolves"),
		ResolveCurrentFightAction(
			*Bundle.Engine, &OpponentAction, &OpponentEvents)))
	{
		return false;
	}
	const FBattleSnapshot AfterOpponent =
		Bundle.Engine->GetSnapshotForObserver(Bundle.LocalTrainerId);
	TestEqual(TEXT("The real seeded opponent selected Vine Whip"),
		OpponentAction.Decision.GetMoveId().GetDefinitionId().GetName(),
		FName(TEXT("Move.VineWhip")));
	TestEqual(TEXT("The action publishes one MoveUsed event"),
		CountActionEvent(OpponentEvents, OpponentAction.ActionId, EBattleEventType::MoveUsed), 1);
	TestEqual(TEXT("The action publishes no immunity event"),
		CountActionEvent(OpponentEvents, OpponentAction.ActionId, EBattleEventType::Immunity), 0);
	TestEqual(TEXT("The action publishes one real damage event"),
		CountActionEvent(OpponentEvents, OpponentAction.ActionId, EBattleEventType::Damage), 1);
	const FBattleObservedBattler* BeforePlayer =
		BeforeOpponent.FindObservedBattler(PlayerBattlerId);
	const FBattleObservedBattler* AfterPlayer =
		AfterOpponent.FindObservedBattler(PlayerBattlerId);
	TestTrue(TEXT("The real opponent action lowers Charizard's authoritative HP"),
		BeforePlayer != nullptr && AfterPlayer != nullptr
			&& AfterPlayer->CurrentHP < BeforePlayer->CurrentHP);
	TestTrue(TEXT("No next player request exists before opponent feedback is acknowledged"),
		Bundle.Engine->GetPendingDecisionRequests().IsEmpty()
			&& Bundle.Engine->GetSnapshot().GetPhase() == EBattlePhase::EndOfTurn);

	FTestWorldWrapper WorldWrapper;
	if (!TestTrue(TEXT("A native test world is created"),
		WorldWrapper.CreateTestWorld(EWorldType::Game)))
	{
		WorldWrapper.ForwardErrorMessages(this);
		return false;
	}
	ABattleGameMode* GameMode = WorldWrapper.GetTestWorld()
		? WorldWrapper.GetTestWorld()->SpawnActor<ABattleGameMode>()
		: nullptr;
	if (!TestNotNull(TEXT("A GameMode feedback builder is created"), GameMode))
	{
		return false;
	}
	FBattleActionFeedbackTestFixture::SetPresentationDependencies(*GameMode, Bundle);
	TArray<FText> Messages;
	FString FeedbackError;
	if (!TestTrue(TEXT("Feedback is derived from the real resolved action events"),
		FBattleActionFeedbackTestFixture::TryBuildFeedback(
			*GameMode,
			OpponentAction,
			BeforeOpponent,
			OpponentEvents,
			Messages,
			FeedbackError)))
	{
		AddError(FeedbackError);
		return false;
	}
	if (!TestEqual(TEXT("The damaging action produces one feedback message"),
		Messages.Num(), 1))
	{
		return false;
	}
	TestEqual(TEXT("The actual move announcement is first"),
		Messages.IsValidIndex(0) ? Messages[0].ToString() : FString(),
		FString(TEXT("Venusaur used Vine Whip!")));

	TestTrue(TEXT("Only end-turn resolution creates the next player request"),
		Bundle.Engine->ResolveEndTurn().WasAccepted()
			&& Bundle.Engine->GetSnapshot().GetPhase() == EBattlePhase::Selecting
			&& Bundle.Engine->GetPendingDecisionRequests().Num() == 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleActionFeedbackRealImmunityTurnTest,
	"PokemonSolarus.Battle.Step3.RuntimeFlow.RealImmunityFeedbackBeforeNextRequest",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleActionFeedbackRealImmunityTurnTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattleActionFeedbackTests;

	FBattleRuntimeBundle Bundle;
	FBattleSelectionError SourceError;
	FBattleDataTableRuntimeSource Source{TSoftObjectPtr<UDataTable>(
		FSoftObjectPath(RuntimeTablePath))};
	if (!TestTrue(TEXT("The authored playable runtime loads"),
		Source.TryCreateInitialBattle(Bundle, SourceError)))
	{
		AddError(SourceError.Diagnostic);
		return false;
	}
	FBattleRejection Rejection;
	if (!TestTrue(TEXT("The authored Battle begins command selection"),
		Bundle.Engine->TryBeginActionDecisionSequence(Rejection)))
	{
		return false;
	}
	const TArray<FBattleDecisionRequest> Requests =
		Bundle.Engine->GetPendingDecisionRequests();
	FBattleDecision SwiftDecision;
	if (!TestTrue(TEXT("Swift is selected from the real player request"),
		Requests.Num() == 1
			&& TryCreateSwiftDecision(Requests[0], SwiftDecision)
			&& Bundle.Engine->SubmitDecision(SwiftDecision).WasAccepted()
			&& Bundle.Engine->RunSingleOpponentUniformPolicy().WasAccepted()))
	{
		return false;
	}
	if (!TestTrue(TEXT("The real player action resolves"),
		ResolveCurrentFightAction(*Bundle.Engine)))
	{
		return false;
	}
	const FBattleSnapshot BeforeOpponent =
		Bundle.Engine->GetSnapshotForObserver(Bundle.LocalTrainerId);
	FBattleLockedAction OpponentAction;
	TArray<FBattleEvent> OpponentEvents;
	if (!TestTrue(TEXT("The actual queued opponent action resolves"),
		ResolveCurrentFightAction(
			*Bundle.Engine, &OpponentAction, &OpponentEvents)))
	{
		return false;
	}
	TestEqual(TEXT("The real seeded opponent selected Earthquake"),
		OpponentAction.Decision.GetMoveId().GetDefinitionId().GetName(),
		FName(TEXT("Move.Earthquake")));
	TestEqual(TEXT("The action publishes one MoveUsed event"),
		CountActionEvent(OpponentEvents, OpponentAction.ActionId, EBattleEventType::MoveUsed), 1);
	TestEqual(TEXT("The action publishes one real immunity event"),
		CountActionEvent(OpponentEvents, OpponentAction.ActionId, EBattleEventType::Immunity), 1);
	TestEqual(TEXT("The immune action publishes no damage"),
		CountActionEvent(OpponentEvents, OpponentAction.ActionId, EBattleEventType::Damage), 0);
	TestTrue(TEXT("No next player request exists before opponent feedback is acknowledged"),
		Bundle.Engine->GetPendingDecisionRequests().IsEmpty()
			&& Bundle.Engine->GetSnapshot().GetPhase() == EBattlePhase::EndOfTurn);

	FTestWorldWrapper WorldWrapper;
	if (!TestTrue(TEXT("A native test world is created"),
		WorldWrapper.CreateTestWorld(EWorldType::Game)))
	{
		WorldWrapper.ForwardErrorMessages(this);
		return false;
	}
	ABattleGameMode* GameMode = WorldWrapper.GetTestWorld()
		? WorldWrapper.GetTestWorld()->SpawnActor<ABattleGameMode>()
		: nullptr;
	if (!TestNotNull(TEXT("A GameMode feedback builder is created"), GameMode))
	{
		return false;
	}
	FBattleActionFeedbackTestFixture::SetPresentationDependencies(*GameMode, Bundle);
	TArray<FText> Messages;
	FString FeedbackError;
	if (!TestTrue(TEXT("Feedback is derived from the real immunity events"),
		FBattleActionFeedbackTestFixture::TryBuildFeedback(
			*GameMode,
			OpponentAction,
			BeforeOpponent,
			OpponentEvents,
			Messages,
			FeedbackError)))
	{
		AddError(FeedbackError);
		return false;
	}
	TestEqual(TEXT("The immune action produces two feedback messages"),
		Messages.Num(), 2);
	TestEqual(TEXT("The actual move announcement is first"),
		Messages.IsValidIndex(0) ? Messages[0].ToString() : FString(),
		FString(TEXT("Venusaur used Earthquake!")));
	TestEqual(TEXT("The engine immunity result is second"),
		Messages.IsValidIndex(1) ? Messages[1].ToString() : FString(),
		FString(TEXT("It doesn't affect Charizard...")));
	TestTrue(TEXT("Only end-turn resolution creates the next player request"),
		Bundle.Engine->ResolveEndTurn().WasAccepted()
			&& Bundle.Engine->GetSnapshot().GetPhase() == EBattlePhase::Selecting
			&& Bundle.Engine->GetPendingDecisionRequests().Num() == 1);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
