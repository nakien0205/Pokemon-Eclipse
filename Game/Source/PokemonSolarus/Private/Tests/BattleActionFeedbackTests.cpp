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
		const FBattleSnapshot& AfterSnapshot,
		const TConstArrayView<FBattleEvent> Events,
		TArray<FText>& OutMessages,
		FString& OutError)
	{
		return GameMode.TryBuildFightActionFeedback(
			Action, BeforeSnapshot, AfterSnapshot, Events, OutMessages, OutError);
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
		TArray<FBattleEvent>* OutEvents = nullptr,
		FString* OutError = nullptr)
	{
		if (OutError != nullptr)
		{
			OutError->Reset();
		}
		const EBattlePhase BeforePhase = Engine.GetSnapshot().GetPhase();
		const FBattleResolution Start = Engine.BeginNextLockedAction();
		const TOptional<FBattleLockedAction> Action = Engine.GetCurrentLockedAction();
		if (!Start.WasAccepted())
		{
			if (OutError != nullptr)
			{
				*OutError = FString::Printf(
					TEXT("BeginNextLockedAction rejected reason %d from phase %d."),
					static_cast<int32>(Start.GetRejection().Reason),
					static_cast<int32>(BeforePhase));
			}
			return false;
		}
		if (!Action.IsSet())
		{
			return true;
		}
		if (Action->Decision.GetActionKind() != EBattleActionKind::Fight)
		{
			if (OutError != nullptr)
			{
				*OutError = FString::Printf(
					TEXT("The started boundary has action kind %d."),
					static_cast<int32>(Action->Decision.GetActionKind()));
			}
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
			if (OutError != nullptr)
			{
				*OutError = FString::Printf(TEXT("Move commit rejected reason %d."),
					static_cast<int32>(Commit.GetRejection().Reason));
			}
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
			if (OutError != nullptr)
			{
				*OutError = FString::Printf(
					TEXT("Target resolution rejected reason %d."),
					static_cast<int32>(Targets.GetRejection().Reason));
			}
			return false;
		}
		AppendEvents(Targets);
		if (!Engine.GetCurrentLockedAction().IsSet())
		{
			return true;
		}
		const FBattleResolution Effects = Engine.ExecuteCurrentMoveEffects();
		AppendEvents(Effects);
		if (!Effects.WasAccepted() && OutError != nullptr)
		{
			*OutError = FString::Printf(TEXT("Move effects rejected reason %d."),
				static_cast<int32>(Effects.GetRejection().Reason));
		}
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

	bool TryCreateMoveDecision(
		const FBattleDecisionRequest& Request,
		const FName MoveName,
		FBattleDecision& OutDecision)
	{
		const FString MoveNameText = MoveName.ToString();
		const FMoveId MoveId = MakeDefinitionId<FMoveId>(*MoveNameText);
		if (!Request.GetLegalMoveIds().Contains(MoveId))
		{
			return false;
		}
		if (Request.GetAutomaticallyTargetedMoveIds().Contains(MoveId))
		{
			return FBattleDecision::TryCreateAutomaticallyTargetedFight(
				Request.GetStateVersion(),
				Request.GetDecisionOwnerTrainerId(),
				Request.GetActingBattlerId(),
				MoveId,
				OutDecision);
		}
		const FBattleMoveTargetOption* Target =
			Request.GetLegalMoveTargets().FindByPredicate(
				[MoveId](const FBattleMoveTargetOption& Option)
				{
					return Option.MoveId == MoveId;
				});
		return Target != nullptr
			&& FBattleDecision::TryCreateFight(
				Request.GetStateVersion(),
				Request.GetDecisionOwnerTrainerId(),
				Request.GetActingBattlerId(),
				MoveId,
				Target->ActiveSlotId,
				OutDecision);
	}

	bool TryCreateSwiftDecision(
		const FBattleDecisionRequest& Request,
		FBattleDecision& OutDecision)
	{
		return TryCreateMoveDecision(
			Request, FName(TEXT("Move.Swift")), OutDecision);
	}

	struct FFaintActionEvidence
	{
		FBattleLockedAction Action;
		FBattleSnapshot BeforeSnapshot;
		FBattleSnapshot AfterSnapshot;
		TArray<FBattleEvent> Events;
		FBattlerId FaintedBattlerId;

		[[nodiscard]] bool IsSet() const
		{
			return Action.ActionId.IsValid() && FaintedBattlerId.IsValid();
		}
	};

	bool TryPlayFightTurn(
		FBattleEngine& Engine,
		const FTrainerId ObserverTrainerId,
		const FName PlayerMoveName,
		FFaintActionEvidence& OutFaint)
	{
		const TArray<FBattleDecisionRequest> Requests =
			Engine.GetPendingDecisionRequests();
		FBattleDecision PlayerDecision;
		if (Requests.Num() != 1
			|| !TryCreateMoveDecision(Requests[0], PlayerMoveName, PlayerDecision)
			|| !Engine.SubmitDecision(PlayerDecision).WasAccepted()
			|| !Engine.RunSingleOpponentUniformPolicy().WasAccepted())
		{
			return false;
		}

		while (Engine.GetSnapshot().GetPhase() == EBattlePhase::Locked
			|| Engine.GetSnapshot().GetPhase() == EBattlePhase::Resolving)
		{
			const FBattleSnapshot Before =
				Engine.GetSnapshotForObserver(ObserverTrainerId);
			FBattleLockedAction Action;
			TArray<FBattleEvent> Events;
			if (!Before.IsValid()
				|| !ResolveCurrentFightAction(Engine, &Action, &Events))
			{
				return false;
			}
			const FBattleEvent* Fainted = Events.FindByPredicate(
				[](const FBattleEvent& Event)
				{
					return Event.GetType() == EBattleEventType::Fainted
						&& Event.GetTargets().Num() == 1;
				});
			if (Fainted != nullptr)
			{
				OutFaint.Action = Action;
				OutFaint.BeforeSnapshot = Before;
				OutFaint.AfterSnapshot =
					Engine.GetSnapshotForObserver(ObserverTrainerId);
				OutFaint.Events = MoveTemp(Events);
				OutFaint.FaintedBattlerId = Fainted->GetTargets()[0].BattlerId;
				return OutFaint.AfterSnapshot.IsValid() && OutFaint.IsSet();
			}
		}

		return Engine.GetSnapshot().GetPhase() == EBattlePhase::EndOfTurn
			&& Engine.ResolveEndTurn().WasAccepted();
	}

	bool TrySwitchToBlastoise(FBattleEngine& Engine)
	{
		const TArray<FBattleDecisionRequest> Requests =
			Engine.GetPendingDecisionRequests();
		FBattleDecision SwitchDecision;
		FBattleRejection Rejection;
		return Requests.Num() == 1
			&& FBattleDecision::TryCreateSwitch(
				Requests[0].GetStateVersion(), Requests[0].GetRequestKind(),
				Requests[0].GetDecisionOwnerTrainerId(),
				Requests[0].GetActingBattlerId(), MakePartySlotId(2),
				Requests[0].GetActingSlotId(), SwitchDecision)
			&& Requests[0].Allows(SwitchDecision, Rejection)
			&& Engine.SubmitDecision(SwitchDecision).WasAccepted()
			&& Engine.RunSingleOpponentUniformPolicy().WasAccepted()
			&& Engine.BeginNextLockedAction().WasAccepted()
			&& Engine.GetCurrentLockedAction().IsSet()
			&& Engine.GetCurrentLockedAction()->Decision.GetActionKind()
				== EBattleActionKind::Switch
			&& Engine.ExecuteCurrentSwitch().WasAccepted();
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
	for (int32 Turn = 0; Turn < 4; ++Turn)
	{
		if (!TestTrue(TEXT("A real Swift turn resolves through the uniform opponent policy"),
			SubmitCurrentSwiftTurn(*Bundle.Engine)))
		{
			return false;
		}
	}
	const TArray<FBattleDecisionRequest> SwitchRequests =
		Bundle.Engine->GetPendingDecisionRequests();
	FBattleDecision SwitchDecision;
	if (!TestTrue(TEXT("Blastoise can become the active damage-feedback target"),
		SwitchRequests.Num() == 1
			&& FBattleDecision::TryCreateSwitch(
				SwitchRequests[0].GetStateVersion(),
				SwitchRequests[0].GetRequestKind(),
				SwitchRequests[0].GetDecisionOwnerTrainerId(),
				SwitchRequests[0].GetActingBattlerId(),
				MakePartySlotId(2),
				SwitchRequests[0].GetActingSlotId(),
				SwitchDecision)
			&& Bundle.Engine->SubmitDecision(SwitchDecision).WasAccepted()
			&& Bundle.Engine->RunSingleOpponentUniformPolicy().WasAccepted()
			&& Bundle.Engine->BeginNextLockedAction().WasAccepted()
			&& Bundle.Engine->ExecuteCurrentSwitch().WasAccepted()
			&& ResolveCompleteFightTurn(*Bundle.Engine)))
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
	const FName OpponentMoveName =
		OpponentAction.Decision.GetMoveId().GetDefinitionId().GetName();
	TestTrue(TEXT("The real seeded opponent selected one of Venusaur's authored moves"),
		OpponentMoveName == FName(TEXT("Move.VineWhip"))
			|| OpponentMoveName == FName(TEXT("Move.Earthquake")));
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
	TestTrue(TEXT("The real opponent action lowers Blastoise's authoritative HP"),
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
			AfterOpponent,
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
		OpponentMoveName == FName(TEXT("Move.VineWhip"))
			? FString(TEXT("Venusaur used Vine Whip!"))
			: FString(TEXT("Venusaur used Earthquake!")));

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
	const FBattleSnapshot AfterOpponent =
		Bundle.Engine->GetSnapshotForObserver(Bundle.LocalTrainerId);
	TArray<FText> Messages;
	FString FeedbackError;
	if (!TestTrue(TEXT("Feedback is derived from the real immunity events"),
		FBattleActionFeedbackTestFixture::TryBuildFeedback(
			*GameMode,
			OpponentAction,
			BeforeOpponent,
			AfterOpponent,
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleActionFeedbackOpponentFaintTest,
	"PokemonSolarus.Battle.Step4.PokemonSwitch.Feedback.OpponentFaintUsesPublicPriorIdentity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleActionFeedbackOpponentFaintTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattleActionFeedbackTests;
	FBattleRuntimeBundle Bundle;
	FBattleSelectionError SourceError;
	FBattleDataTableRuntimeSource Source{TSoftObjectPtr<UDataTable>(
		FSoftObjectPath(RuntimeTablePath))};
	FBattleRejection Rejection;
	if (!TestTrue(TEXT("The Step 4 opponent-faint runtime starts"),
		Source.TryCreateInitialBattle(Bundle, SourceError)
			&& Bundle.Engine->TryBeginActionDecisionSequence(Rejection)))
	{
		AddError(SourceError.Diagnostic);
		return false;
	}

	FFaintActionEvidence Faint;
	for (int32 Turn = 0; Turn < 12 && !Faint.IsSet(); ++Turn)
	{
		if (!TestTrue(TEXT("Earthquake advances toward the opponent faint"),
			TryPlayFightTurn(
				*Bundle.Engine, Bundle.LocalTrainerId,
				FName(TEXT("Move.Earthquake")), Faint)))
		{
			return false;
		}
	}
	if (!TestTrue(TEXT("The real runtime publishes an opponent faint"), Faint.IsSet()))
	{
		return false;
	}
	const FBattleObservedBattler* PublicBefore =
		Faint.BeforeSnapshot.FindObservedBattler(Faint.FaintedBattlerId);
	TestTrue(TEXT("The fainted battler is Jack's public active Pokemon before fainting"),
		PublicBefore != nullptr && PublicBefore->TrainerId != Bundle.LocalTrainerId);
	TestNull(TEXT("Jack's inactive fainted Pokemon is hidden after leaving the field"),
		Faint.AfterSnapshot.FindObservedBattler(Faint.FaintedBattlerId));

	FTestWorldWrapper WorldWrapper;
	if (!TestTrue(TEXT("A feedback test world is created"),
		WorldWrapper.CreateTestWorld(EWorldType::Game)))
	{
		WorldWrapper.ForwardErrorMessages(this);
		return false;
	}
	ABattleGameMode* GameMode = WorldWrapper.GetTestWorld()
		? WorldWrapper.GetTestWorld()->SpawnActor<ABattleGameMode>() : nullptr;
	if (!TestNotNull(TEXT("A faint feedback builder is created"), GameMode))
	{
		return false;
	}
	FBattleActionFeedbackTestFixture::SetPresentationDependencies(*GameMode, Bundle);
	TArray<FText> Messages;
	FString FeedbackError;
	if (!TestTrue(TEXT("Opponent faint feedback uses the public prior identity"),
		FBattleActionFeedbackTestFixture::TryBuildFeedback(
			*GameMode, Faint.Action, Faint.BeforeSnapshot, Faint.AfterSnapshot,
			Faint.Events, Messages, FeedbackError)))
	{
		AddError(FeedbackError);
		return false;
	}
	TestEqual(TEXT("The opponent faint message follows the move message"),
		Messages.Num(), 2);
	TestEqual(TEXT("The opponent faint text names Venusaur"),
		Messages.IsValidIndex(1) ? Messages[1].ToString() : FString(),
		FString(TEXT("The opposing Venusaur fainted!")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleActionFeedbackPlayerFaintTest,
	"PokemonSolarus.Battle.Step4.PokemonSwitch.Feedback.PlayerFaintPrecedesReplacement",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleActionFeedbackPlayerFaintTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattleActionFeedbackTests;
	FBattleRuntimeBundle Bundle;
	FBattleSelectionError SourceError;
	FBattleDataTableRuntimeSource Source{TSoftObjectPtr<UDataTable>(
		FSoftObjectPath(RuntimeTablePath))};
	FBattleRejection Rejection;
	if (!TestTrue(TEXT("The Step 4 player-faint runtime starts"),
		Source.TryCreateInitialBattle(Bundle, SourceError)
			&& Bundle.Engine->TryBeginActionDecisionSequence(Rejection)))
	{
		AddError(SourceError.Diagnostic);
		return false;
	}
	if (!TestTrue(TEXT("Blastoise becomes active for the player-faint proof"),
		TrySwitchToBlastoise(*Bundle.Engine)))
	{
		return false;
	}

	FBattleLockedAction SwitchTurnOpponentAction;
	TArray<FBattleEvent> SwitchTurnOpponentEvents;
	if (!TestTrue(TEXT("Jack's response to the switch resolves"),
		ResolveCurrentFightAction(
			*Bundle.Engine, &SwitchTurnOpponentAction, &SwitchTurnOpponentEvents)))
	{
		return false;
	}
	if (Bundle.Engine->GetSnapshot().GetPhase() == EBattlePhase::EndOfTurn
		&& !TestTrue(TEXT("The switch turn returns to selection"),
			Bundle.Engine->ResolveEndTurn().WasAccepted()))
	{
		return false;
	}

	FFaintActionEvidence Faint;
	for (int32 Turn = 0; Turn < 12 && !Faint.IsSet(); ++Turn)
	{
		if (!TestTrue(TEXT("Vine Whip advances toward the player faint"),
			TryPlayFightTurn(
				*Bundle.Engine, Bundle.LocalTrainerId,
				FName(TEXT("Move.VineWhip")), Faint)))
		{
			return false;
		}
	}
	if (!TestTrue(TEXT("The real runtime publishes a player faint"), Faint.IsSet()))
	{
		return false;
	}
	const FBattleObservedBattler* FaintedPlayer =
		Faint.AfterSnapshot.FindObservedBattler(Faint.FaintedBattlerId);
	TestTrue(TEXT("The local fainted Pokemon remains observer-visible"),
		FaintedPlayer != nullptr && FaintedPlayer->bFainted
			&& FaintedPlayer->TrainerId == Bundle.LocalTrainerId);

	FTestWorldWrapper WorldWrapper;
	if (!TestTrue(TEXT("A player-faint feedback test world is created"),
		WorldWrapper.CreateTestWorld(EWorldType::Game)))
	{
		WorldWrapper.ForwardErrorMessages(this);
		return false;
	}
	ABattleGameMode* GameMode = WorldWrapper.GetTestWorld()
		? WorldWrapper.GetTestWorld()->SpawnActor<ABattleGameMode>() : nullptr;
	if (!TestNotNull(TEXT("A player-faint feedback builder is created"), GameMode))
	{
		return false;
	}
	FBattleActionFeedbackTestFixture::SetPresentationDependencies(*GameMode, Bundle);
	TArray<FText> Messages;
	FString FeedbackError;
	if (!TestTrue(TEXT("Player faint feedback is accepted before replacement"),
		FBattleActionFeedbackTestFixture::TryBuildFeedback(
			*GameMode, Faint.Action, Faint.BeforeSnapshot, Faint.AfterSnapshot,
			Faint.Events, Messages, FeedbackError)))
	{
		AddError(FeedbackError);
		return false;
	}
	TestEqual(TEXT("The player faint message follows the move message"),
		Messages.Num(), 2);
	TestEqual(TEXT("The player faint text names Blastoise"),
		Messages.IsValidIndex(1) ? Messages[1].ToString() : FString(),
		FString(TEXT("Blastoise fainted!")));
	while (Bundle.Engine->GetSnapshot().GetPhase() == EBattlePhase::Locked
		|| Bundle.Engine->GetSnapshot().GetPhase() == EBattlePhase::Resolving)
	{
		FString BoundaryError;
		if (!TestTrue(TEXT("The remaining locked-action boundary advances"),
			ResolveCurrentFightAction(
				*Bundle.Engine, nullptr, nullptr, &BoundaryError)))
		{
			AddError(BoundaryError);
			return false;
		}
	}
	if (Bundle.Engine->GetSnapshot().GetPhase() == EBattlePhase::EndOfTurn
		&& !TestTrue(TEXT("End turn stages the player replacement"),
			Bundle.Engine->ResolveEndTurn().WasAccepted()))
	{
		return false;
	}
	TestEqual(TEXT("The player faint reaches mandatory replacement"),
		Bundle.Engine->GetSnapshot().GetPhase(), EBattlePhase::MandatoryReplacement);
	const TArray<FBattleDecisionRequest> ReplacementRequests =
		Bundle.Engine->GetPendingDecisionRequests();
	const FBattleSnapshot LocalReplacementSnapshot =
		Bundle.Engine->GetSnapshotForObserver(Bundle.LocalTrainerId);
	TestTrue(TEXT("The player's observer snapshot exposes the valid actorless replacement request"),
		LocalReplacementSnapshot.IsValid()
		&& LocalReplacementSnapshot.IsObserverFiltered()
		&& LocalReplacementSnapshot.GetPhase() == EBattlePhase::MandatoryReplacement
		&& LocalReplacementSnapshot.GetPendingDecisionRequests().Num() == 1
		&& ReplacementRequests.Num() == 1
		&& AreBattleDecisionRequestsExactlyEqual(
			LocalReplacementSnapshot.GetPendingDecisionRequests()[0],
			ReplacementRequests[0]));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
