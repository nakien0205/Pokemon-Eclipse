#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleBagItem.h"
#include "Battle/BattleEvent.h"
#include "Battle/BattleDataTableRuntimeSource.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleMoveDisplayResolverFactory.h"
#include "Battle/BattleRuntimeDataTableRows.h"
#include "Battle/BattleVolatile.h"
#include "BattleOpponentPolicyTestSupport.h"
#include "BattleCanonicalIntegrationTestSupport.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "UI/BattleFightActionFeedbackQueue.h"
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

	static void SetMoveDisplays(
		ABattleGameMode& GameMode,
		TSharedPtr<const IBattleMoveDisplayResolver> Displays)
	{
		GameMode.BattleMoveDisplays = MoveTemp(Displays);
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

	static bool TryBuildFeedbackSteps(
		const ABattleGameMode& GameMode,
		const FBattleLockedAction& Action,
		const FBattleSnapshot& BeforeSnapshot,
		const FBattleSnapshot& AfterSnapshot,
		const TConstArrayView<FBattleEvent> Events,
		TArray<FBattleFightActionFeedbackStep>& OutSteps,
		FString& OutError)
	{
		return GameMode.TryBuildFightActionFeedbackSteps(
			Action, BeforeSnapshot, AfterSnapshot, Events, OutSteps, OutError);
	}

	static void SetDisplayedBattlers(
		ABattleGameMode& GameMode,
		const FBattlerId PlayerBattlerId,
		const FBattlerId OpponentBattlerId)
	{
		GameMode.DisplayedPlayerBattlerId = PlayerBattlerId;
		GameMode.DisplayedOpponentBattlerId = OpponentBattlerId;
	}

	static void SetEngine(ABattleGameMode& GameMode, TUniquePtr<FBattleEngine> Engine)
	{
		GameMode.BattleEngine = MoveTemp(Engine);
	}

	static FBattleEngine& GetEngine(ABattleGameMode& GameMode)
	{
		return *GameMode.BattleEngine;
	}

	static bool Advance(ABattleGameMode& GameMode, FString& OutError)
	{
		return GameMode.TryAdvanceLockedFightTurn(OutError);
	}

	static void Acknowledge(ABattleGameMode& GameMode)
	{
		GameMode.HandleBattleFeedbackAcknowledged();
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

	bool SubmitOpponentMove(FBattleEngine& Engine, const FName Move)
	{
		const TArray<FBattleDecisionRequest> Requests = Engine.GetPendingDecisionRequests();
		FBattleDecision Decision;
		return Requests.Num() == 1
			&& Requests[0].GetDecisionOwnerTrainerId() == MakeNumericId<FTrainerId>(2)
			&& TryCreateMoveDecision(Requests[0], Move, Decision)
			&& Engine.SubmitDecision(Decision).WasAccepted();
	}

	bool TryCreateScratchDecision(
		const FBattleDecisionRequest& Request,
		FBattleDecision& OutDecision)
	{
		return TryCreateMoveDecision(
			Request, FName(TEXT("Move.Scratch")), OutDecision);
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
		FFaintActionEvidence& OutFaint,
		const FName OpponentMoveName = NAME_None,
		FString* OutError = nullptr)
	{
		if (OutError != nullptr) OutError->Reset();
		const TArray<FBattleDecisionRequest> Requests =
			Engine.GetPendingDecisionRequests();
		FBattleDecision PlayerDecision;
		if (Requests.Num() != 1)
		{
			if (OutError) *OutError = FString::Printf(TEXT("Expected one player request; found %d in phase %d."),
				Requests.Num(), static_cast<int32>(Engine.GetSnapshot().GetPhase()));
			return false;
		}
		if (!TryCreateMoveDecision(Requests[0], PlayerMoveName, PlayerDecision))
		{
			if (OutError)
			{
				TArray<FString> LegalMoveNames;
				for (const FMoveId LegalMoveId : Requests[0].GetLegalMoveIds())
				{
					LegalMoveNames.Add(LegalMoveId.GetDefinitionId().GetName().ToString());
				}
				*OutError = FString::Printf(
					TEXT("Move %s is not legal for trainer %lld battler %lld; legal moves: %s."),
					*PlayerMoveName.ToString(),
					Requests[0].GetDecisionOwnerTrainerId().GetValue(),
					Requests[0].GetActingBattlerId().GetValue(),
					*FString::Join(LegalMoveNames, TEXT(", ")));
			}
			return false;
		}
		if (!Engine.SubmitDecision(PlayerDecision).WasAccepted())
		{
			if (OutError) *OutError = TEXT("The legal player decision was rejected.");
			return false;
		}
		if (OpponentMoveName.IsNone()
			? !Engine.RunSingleOpponentStrategicPolicy().WasAccepted()
			: !SubmitOpponentMove(Engine, OpponentMoveName))
		{
			if (OutError) *OutError = TEXT("The opponent decision could not be accepted.");
			return false;
		}

		while (Engine.GetSnapshot().GetPhase() == EBattlePhase::Locked
			|| Engine.GetSnapshot().GetPhase() == EBattlePhase::Resolving)
		{
			const FBattleSnapshot Before =
				Engine.GetSnapshotForObserver(ObserverTrainerId);
			FBattleLockedAction Action;
			TArray<FBattleEvent> Events;
			FString ActionError;
			if (!Before.IsValid()
				|| !ResolveCurrentFightAction(Engine, &Action, &Events, &ActionError))
			{
				if (OutError) *OutError = Before.IsValid() ? ActionError : TEXT("The pre-action observer snapshot is invalid.");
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

		if (Engine.GetSnapshot().GetPhase() != EBattlePhase::EndOfTurn)
		{
			if (OutError) *OutError = FString::Printf(TEXT("The completed Fight queue ended in phase %d."),
				static_cast<int32>(Engine.GetSnapshot().GetPhase()));
			return false;
		}
		if (!Engine.ResolveEndTurn().WasAccepted())
		{
			if (OutError) *OutError = TEXT("End-turn resolution was rejected.");
			return false;
		}
		return true;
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
			&& SubmitOpponentMove(Engine, TEXT("Move.SleepPowder"))
			&& Engine.BeginNextLockedAction().WasAccepted()
			&& Engine.GetCurrentLockedAction().IsSet()
			&& Engine.GetCurrentLockedAction()->Decision.GetActionKind()
				== EBattleActionKind::Switch
			&& Engine.ExecuteCurrentSwitch().WasAccepted();
	}

	bool SubmitCurrentScratchTurn(FBattleEngine& Engine)
	{
		const TArray<FBattleDecisionRequest> Requests =
			Engine.GetPendingDecisionRequests();
		FBattleDecision PlayerDecision;
		return Requests.Num() == 1
			&& TryCreateScratchDecision(Requests[0], PlayerDecision)
			&& Engine.SubmitDecision(PlayerDecision).WasAccepted()
			&& SubmitOpponentMove(Engine, TEXT("Move.VineWhip"))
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

	bool TryCreateActionFeedbackEvent(
		const FBattleEvent& Template,
		const EBattleEventType Type,
		const EBattleEventCause Cause,
		const TOptional<int64> NumericBefore,
		const TOptional<int64> NumericAfter,
		const TOptional<int64> NumericDelta,
		const TOptional<FConditionId> AffectedConditionId,
		FBattleEvent& OutEvent)
	{
		FBattleEventSpec Spec;
		Spec.EventOrdinal = Template.GetEventOrdinal() + 1;
		Spec.BattleId = Template.GetBattleId();
		Spec.TurnId = Template.GetTurnId();
		Spec.ActionId = Template.GetActionId();
		Spec.ResolutionId = Template.GetResolutionId();
		Spec.Type = Type;
		Spec.Cause = Cause;
		Spec.CauseActionKind = Template.GetCauseActionKind();
		Spec.Source = Template.GetSource();
		Spec.NumericBefore = NumericBefore;
		Spec.NumericAfter = NumericAfter;
		Spec.NumericDelta = NumericDelta;
		Spec.AffectedConditionId = AffectedConditionId;
		Spec.Visibility.Level = EBattleVisibilityLevel::Public;
		return FBattleEvent::TryCreate(Spec, OutEvent);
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
		if (!TestTrue(TEXT("A real Scratch turn resolves with a legal damaging opponent response"),
			SubmitCurrentScratchTurn(*Bundle.Engine)))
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
			&& SubmitOpponentMove(*Bundle.Engine, TEXT("Move.VineWhip"))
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
	if (!TestTrue(TEXT("The real Bag decision and legal opponent decision lock"),
		Bundle.Engine->SubmitDecision(BagDecision).WasAccepted()
			&& SubmitOpponentMove(*Bundle.Engine, TEXT("Move.VineWhip"))))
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
	TestEqual(TEXT("The legal opponent action uses the authored Vine Whip"),
		OpponentMoveName, FName(TEXT("Move.VineWhip")));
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
	FBattleActionFeedbackTestFixture::SetDisplayedBattlers(
		*GameMode,
		PlayerBattlerId,
		OpponentAction.Decision.GetActingBattlerId());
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
	if (!TestEqual(TEXT("The super-effective damaging action produces two feedback messages"),
		Messages.Num(), 2))
	{
		return false;
	}
	TestEqual(TEXT("The actual move announcement is first"),
		Messages.IsValidIndex(0) ? Messages[0].ToString() : FString(),
		FString(TEXT("Venusaur used Vine Whip!")));
	TestEqual(TEXT("The public effectiveness message follows the move"),
		Messages.IsValidIndex(1) ? Messages[1].ToString() : FString(),
		FString(TEXT("It's super effective!")));
	const FBattleEvent* MoveUsedEvent = OpponentEvents.FindByPredicate(
		[](const FBattleEvent& Event)
		{
			return Event.GetType() == EBattleEventType::MoveUsed;
		});
	if (!TestNotNull(TEXT("The feedback action contains its public move event"),
		MoveUsedEvent))
	{
		return false;
	}
	// A Minimize marker is a volatile fact, not a new major-status message.
	FBattleEventSpec MinimizeMarkerSpec;
	MinimizeMarkerSpec.EventOrdinal = OpponentEvents.Last().GetEventOrdinal() + 1;
	MinimizeMarkerSpec.BattleId = MoveUsedEvent->GetBattleId();
	MinimizeMarkerSpec.TurnId = MoveUsedEvent->GetTurnId();
	MinimizeMarkerSpec.ActionId = MoveUsedEvent->GetActionId();
	MinimizeMarkerSpec.ResolutionId = MoveUsedEvent->GetResolutionId();
	MinimizeMarkerSpec.Type = EBattleEventType::StatusChanged;
	MinimizeMarkerSpec.Cause = EBattleEventCause::Move;
	MinimizeMarkerSpec.CauseActionKind = MoveUsedEvent->GetCauseActionKind();
	MinimizeMarkerSpec.Source = MoveUsedEvent->GetSource();
	FBattleEventTarget MarkerTarget;
	MarkerTarget.TrainerId = MoveUsedEvent->GetSource().TrainerId;
	MarkerTarget.BattlerId = MoveUsedEvent->GetSource().BattlerId;
	MarkerTarget.ActiveSlotId = MoveUsedEvent->GetSource().ActiveSlotId;
	MinimizeMarkerSpec.Targets.Add(MarkerTarget);
	MinimizeMarkerSpec.NumericBefore = 0;
	MinimizeMarkerSpec.NumericAfter = 1;
	MinimizeMarkerSpec.NumericDelta = 1;
	FConditionId MinimizeMarkerId;
	if (!TestTrue(TEXT("Minimize marker has a typed condition ID"),
		FConditionId::TryCreate(FName(TEXT("Condition.Minimize")), MinimizeMarkerId)))
		return false;
	MinimizeMarkerSpec.AffectedConditionId = MinimizeMarkerId;
	MinimizeMarkerSpec.Visibility.Level = EBattleVisibilityLevel::Public;
	FBattleEvent MinimizeMarkerEvent;
	if (!TestTrue(TEXT("Public Minimize marker event is valid"),
		FBattleEvent::TryCreate(MinimizeMarkerSpec, MinimizeMarkerEvent))) return false;
	TArray<FBattleEvent> WithMinimizeMarker = OpponentEvents;
	WithMinimizeMarker.Add(MinimizeMarkerEvent);
	Messages.Reset();
	if (!TestTrue(TEXT("Minimize marker remains ordinary event-derived feedback"),
		FBattleActionFeedbackTestFixture::TryBuildFeedback(*GameMode, OpponentAction,
			BeforeOpponent, AfterOpponent, WithMinimizeMarker, Messages, FeedbackError)))
	{
		AddError(FeedbackError);
		return false;
	}
	TestEqual(TEXT("Minimize marker adds no major-status announcement"), Messages.Num(), 2);
	TestEqual(TEXT("Move announcement stays first with Minimize marker"),
		Messages.IsValidIndex(0) ? Messages[0].ToString() : FString(),
		FString(TEXT("Venusaur used Vine Whip!")));
	FBattleEvent ConfusionGateEvent;
	if (!TestTrue(TEXT("A public Confusion gate event is valid"),
		TryCreateActionFeedbackEvent(
			*MoveUsedEvent,
			EBattleEventType::RandomCheck,
			EBattleEventCause::Rule,
			TOptional<int64>(0),
			TOptional<int64>(67),
			TOptional<int64>(99),
			TOptional<FConditionId>(FBattleVolatileRules::GetConfusionId()),
			ConfusionGateEvent)))
	{
		return false;
	}
	TArray<FBattleEvent> ConfusedMoveEvents = OpponentEvents;
	ConfusedMoveEvents.Add(ConfusionGateEvent);
	Messages.Reset();
	if (!TestTrue(TEXT("A Confused Pokemon that acts normally has specific feedback"),
		FBattleActionFeedbackTestFixture::TryBuildFeedback(
			*GameMode,
			OpponentAction,
			BeforeOpponent,
			AfterOpponent,
			ConfusedMoveEvents,
			Messages,
			FeedbackError)))
	{
		AddError(FeedbackError);
		return false;
	}
	TestEqual(TEXT("The Confused super-effective action has three messages"), Messages.Num(), 3);
	TestEqual(TEXT("Confusion is announced before the selected move"),
		Messages.IsValidIndex(0) ? Messages[0].ToString() : FString(),
		FString(TEXT("Venusaur is confused!")));
	TestEqual(TEXT("The selected move remains normal after passing Confusion"),
		Messages.IsValidIndex(1) ? Messages[1].ToString() : FString(),
		FString(TEXT("Venusaur used Vine Whip!")));
	TestEqual(TEXT("Effectiveness follows the selected move after Confusion"),
		Messages.IsValidIndex(2) ? Messages[2].ToString() : FString(),
		FString(TEXT("It's super effective!")));
	TArray<FBattleFightActionFeedbackStep> FeedbackSteps;
	if (!TestTrue(TEXT("The Confused damaging action builds ordered feedback steps"),
		FBattleActionFeedbackTestFixture::TryBuildFeedbackSteps(
			*GameMode,
			OpponentAction,
			BeforeOpponent,
			AfterOpponent,
			ConfusedMoveEvents,
			FeedbackSteps,
			FeedbackError)))
	{
		AddError(FeedbackError);
		return false;
	}
	TestTrue(TEXT("The Confusion announcement does not animate HP"),
		FeedbackSteps.IsValidIndex(0)
			&& FeedbackSteps[0].HPAnimations.IsEmpty());
	TestTrue(TEXT("Damage animates with the move announcement"),
		FeedbackSteps.IsValidIndex(1)
			&& FeedbackSteps[1].HPAnimations.Num() == 1
			&& FeedbackSteps[1].HPAnimations[0].BattlerId == PlayerBattlerId
			&& FeedbackSteps[1].HPAnimations[0].TargetHP == AfterPlayer->CurrentHP
			&& FeedbackSteps[1].HPAnimations[0].bPlayerTarget);
	TestTrue(TEXT("Lost HP is marked as damage for the hit reaction"),
		FeedbackSteps.IsValidIndex(1)
			&& FeedbackSteps[1].HPAnimations.Num() == 1
			&& FeedbackSteps[1].HPAnimations[0].bDamage);
	TestFalse(TEXT("The Confusion announcement carries no move effect cue"),
		FeedbackSteps.IsValidIndex(0) && FeedbackSteps[0].MoveEffect.IsSet());
	TestTrue(TEXT("The move announcement carries the used move and attacker side"),
		FeedbackSteps.IsValidIndex(1)
			&& FeedbackSteps[1].MoveEffect.IsSet()
			&& FeedbackSteps[1].MoveEffect->MoveName == FName(TEXT("Move.VineWhip"))
			&& FeedbackSteps[1].MoveEffect->AttackerSide == EBattleSide::Opponent);

	FBattleEvent CanceledEvent;
	if (!TestTrue(TEXT("A public canceled Fight event is valid"),
		TryCreateActionFeedbackEvent(
			*MoveUsedEvent,
			EBattleEventType::ActionCanceled,
			EBattleEventCause::Rule,
			TOptional<int64>(),
			TOptional<int64>(),
			TOptional<int64>(),
			TOptional<FConditionId>(),
			CanceledEvent)))
	{
		return false;
	}
	FBattleEvent ConfusionSelfHitEvent;
	if (!TestTrue(TEXT("A public Confusion self-hit event is valid"),
		TryCreateActionFeedbackEvent(
			*MoveUsedEvent,
			EBattleEventType::EffectPrevented,
			EBattleEventCause::Rule,
			TOptional<int64>(),
			TOptional<int64>(),
			TOptional<int64>(),
			TOptional<FConditionId>(FBattleVolatileRules::GetConfusionId()),
			ConfusionSelfHitEvent)))
	{
		return false;
	}
	const TArray<FBattleEvent> ConfusionSelfHitEvents{
		ConfusionGateEvent,
		ConfusionSelfHitEvent,
		CanceledEvent};
	Messages.Reset();
	if (!TestTrue(TEXT("A Confusion self-hit has specific feedback"),
		FBattleActionFeedbackTestFixture::TryBuildFeedback(
			*GameMode,
			OpponentAction,
			BeforeOpponent,
			AfterOpponent,
			ConfusionSelfHitEvents,
			Messages,
			FeedbackError)))
	{
		AddError(FeedbackError);
		return false;
	}
	TestEqual(TEXT("The Confusion self-hit has two messages"), Messages.Num(), 2);
	TestEqual(TEXT("The self-hit keeps the Confusion announcement"),
		Messages.IsValidIndex(0) ? Messages[0].ToString() : FString(),
		FString(TEXT("Venusaur is confused!")));
	TestEqual(TEXT("The generic cancellation is replaced by the self-hit text"),
		Messages.IsValidIndex(1) ? Messages[1].ToString() : FString(),
		FString(TEXT("It hurt itself in its confusion!")));
	FeedbackSteps.Reset();
	if (!TestTrue(TEXT("The Confusion self-hit builds ordered feedback steps"),
		FBattleActionFeedbackTestFixture::TryBuildFeedbackSteps(
			*GameMode,
			OpponentAction,
			BeforeOpponent,
			AfterOpponent,
			ConfusionSelfHitEvents,
			FeedbackSteps,
			FeedbackError)))
	{
		AddError(FeedbackError);
		return false;
	}
	TestTrue(TEXT("The self-hit Confusion announcement does not animate HP"),
		FeedbackSteps.IsValidIndex(0)
			&& FeedbackSteps[0].HPAnimations.IsEmpty());
	TestTrue(TEXT("Self-hit damage animates with the self-hit announcement"),
		FeedbackSteps.IsValidIndex(1)
			&& FeedbackSteps[1].HPAnimations.Num() == 1);
	TestFalse(TEXT("A move that was never used carries no move effect cue"),
		FeedbackSteps.ContainsByPredicate(
			[](const FBattleFightActionFeedbackStep& Step)
			{
				return Step.MoveEffect.IsSet();
			}));

	FBattleEvent ConfusionEndedEvent;
	if (!TestTrue(TEXT("A public Confusion end event is valid"),
		TryCreateActionFeedbackEvent(
			*MoveUsedEvent,
			EBattleEventType::StatusChanged,
			EBattleEventCause::Rule,
			TOptional<int64>(1),
			TOptional<int64>(0),
			TOptional<int64>(-1),
			TOptional<FConditionId>(FBattleVolatileRules::GetConfusionId()),
			ConfusionEndedEvent)))
	{
		return false;
	}
	const TArray<FBattleEvent> ConfusionEndedEvents{*MoveUsedEvent, ConfusionEndedEvent};
	Messages.Reset();
	if (!TestTrue(TEXT("A Pokemon that snaps out of Confusion has specific feedback"),
		FBattleActionFeedbackTestFixture::TryBuildFeedback(
			*GameMode,
			OpponentAction,
			BeforeOpponent,
			AfterOpponent,
			ConfusionEndedEvents,
			Messages,
			FeedbackError)))
	{
		AddError(FeedbackError);
		return false;
	}
	TestEqual(TEXT("Snapping out of Confusion has two messages"), Messages.Num(), 2);
	TestEqual(TEXT("Snapping out is announced before the selected move"),
		Messages.IsValidIndex(0) ? Messages[0].ToString() : FString(),
		FString(TEXT("Venusaur snapped out of its confusion!")));
	TestEqual(TEXT("The selected move follows the snapped-out text"),
		Messages.IsValidIndex(1) ? Messages[1].ToString() : FString(),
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
	const TArray<FBattleDecisionRequest> SwitchRequests = Bundle.Engine->GetPendingDecisionRequests();
	FBattleDecision Switch;
	if (!TestTrue(TEXT("Player Venusaur becomes active for the powder-immunity proof"),
		SwitchRequests.Num() == 1 && FBattleDecision::TryCreateSwitch(
			SwitchRequests[0].GetStateVersion(), SwitchRequests[0].GetRequestKind(),
			SwitchRequests[0].GetDecisionOwnerTrainerId(), SwitchRequests[0].GetActingBattlerId(),
			MakePartySlotId(1), SwitchRequests[0].GetActingSlotId(), Switch)
		&& Bundle.Engine->SubmitDecision(Switch).WasAccepted()
		&& SubmitOpponentMove(*Bundle.Engine, TEXT("Move.VineWhip"))
		&& Bundle.Engine->BeginNextLockedAction().WasAccepted()
		&& Bundle.Engine->ExecuteCurrentSwitch().WasAccepted()
		&& ResolveCompleteFightTurn(*Bundle.Engine))) return false;
	const TArray<FBattleDecisionRequest> Requests =
		Bundle.Engine->GetPendingDecisionRequests();
	FBattleDecision VineWhipDecision;
	if (!TestTrue(TEXT("Vine Whip is selected from the real player request"),
		Requests.Num() == 1
			&& TryCreateMoveDecision(Requests[0], TEXT("Move.VineWhip"), VineWhipDecision)
			&& Bundle.Engine->SubmitDecision(VineWhipDecision).WasAccepted()
			&& SubmitOpponentMove(*Bundle.Engine, TEXT("Move.PoisonPowder"))))
	{
		return false;
	}
	FBattleSnapshot BeforeOpponent;
	FBattleSnapshot AfterOpponent;
	FBattleLockedAction OpponentAction;
	TArray<FBattleEvent> OpponentEvents;
	while (Bundle.Engine->GetSnapshot().GetPhase() == EBattlePhase::Locked
		|| Bundle.Engine->GetSnapshot().GetPhase() == EBattlePhase::Resolving)
	{
		const FBattleSnapshot Before = Bundle.Engine->GetSnapshotForObserver(Bundle.LocalTrainerId);
		FBattleLockedAction Action;
		TArray<FBattleEvent> Events;
		if (!ResolveCurrentFightAction(*Bundle.Engine, &Action, &Events)) return false;
		if (Action.Decision.GetActingBattlerId() == MakeNumericId<FBattlerId>(21))
		{
			BeforeOpponent = Before;
			AfterOpponent = Bundle.Engine->GetSnapshotForObserver(Bundle.LocalTrainerId);
			OpponentAction = Action;
			OpponentEvents = MoveTemp(Events);
		}
	}
	TestEqual(TEXT("The legal opponent action is Poison Powder"),
		OpponentAction.Decision.GetMoveId().GetDefinitionId().GetName(),
		FName(TEXT("Move.PoisonPowder")));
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
		FString(TEXT("Venusaur used Poison Powder!")));
	TestEqual(TEXT("The engine immunity result is second"),
		Messages.IsValidIndex(1) ? Messages[1].ToString() : FString(),
		FString(TEXT("It doesn't affect Venusaur...")));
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
		if (!TestTrue(TEXT("Flamethrower advances toward the opponent faint"),
			TryPlayFightTurn(
				*Bundle.Engine, Bundle.LocalTrainerId,
				FName(TEXT("Move.Flamethrower")), Faint)))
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
	TestEqual(TEXT("The opponent faint action produces three messages"),
		Messages.Num(), 3);
	TestEqual(TEXT("The opponent faint move is announced first"),
		Messages.IsValidIndex(0) ? Messages[0].ToString() : FString(),
		FString(TEXT("Charizard used Flamethrower!")));
	TestEqual(TEXT("The effectiveness message comes before the opponent faint message"),
		Messages.IsValidIndex(1) ? Messages[1].ToString() : FString(),
		FString(TEXT("It's super effective!")));
	TestEqual(TEXT("The opponent faint text names Venusaur"),
		Messages.IsValidIndex(2) ? Messages[2].ToString() : FString(),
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
	FFaintActionEvidence Faint;
	const FBattleSnapshot BeforeSwitchTurnOpponent =
		Bundle.Engine->GetSnapshotForObserver(Bundle.LocalTrainerId);
	if (!TestTrue(TEXT("Jack's response to the switch resolves"),
		ResolveCurrentFightAction(
			*Bundle.Engine, &SwitchTurnOpponentAction, &SwitchTurnOpponentEvents)))
	{
		return false;
	}
	if (const FBattleEvent* Fainted = SwitchTurnOpponentEvents.FindByPredicate(
		[](const FBattleEvent& Event)
		{
			return Event.GetType() == EBattleEventType::Fainted
				&& Event.GetTargets().Num() == 1;
		}))
	{
		Faint.Action = SwitchTurnOpponentAction;
		Faint.BeforeSnapshot = BeforeSwitchTurnOpponent;
		Faint.AfterSnapshot =
			Bundle.Engine->GetSnapshotForObserver(Bundle.LocalTrainerId);
		Faint.Events = MoveTemp(SwitchTurnOpponentEvents);
		Faint.FaintedBattlerId = Fainted->GetTargets()[0].BattlerId;
	}
	if (Bundle.Engine->GetSnapshot().GetPhase() == EBattlePhase::EndOfTurn
		&& !TestTrue(TEXT("The switch turn returns to selection"),
			Bundle.Engine->ResolveEndTurn().WasAccepted()))
	{
		return false;
	}

	FString FaintError;
	for (int32 Turn = 0; Turn < 12 && !Faint.IsSet(); ++Turn)
	{
		if (!TestTrue(TEXT("Water Gun advances toward the player faint"),
			TryPlayFightTurn(
				*Bundle.Engine, Bundle.LocalTrainerId,
				FName(TEXT("Move.WaterGun")), Faint,
				FName(TEXT("Move.VineWhip")), &FaintError)))
		{
			AddError(FaintError);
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
	TestEqual(TEXT("The player faint action produces three messages"),
		Messages.Num(), 3);
	TestEqual(TEXT("The player faint move is announced first"),
		Messages.IsValidIndex(0) ? Messages[0].ToString() : FString(),
		FString(TEXT("Venusaur used Vine Whip!")));
	TestEqual(TEXT("The effectiveness message comes before the player faint message"),
		Messages.IsValidIndex(1) ? Messages[1].ToString() : FString(),
		FString(TEXT("It's super effective!")));
	TestEqual(TEXT("The player faint text names Blastoise"),
		Messages.IsValidIndex(2) ? Messages[2].ToString() : FString(),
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleActionFeedbackCanceledTurnTest,
	"PokemonSolarus.Battle.Step3.RuntimeFlow.CanceledFightFeedbackBeforeNextRequest",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleActionFeedbackCanceledTurnTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattleActionFeedbackTests;
	namespace Canonical = BattleCanonicalIntegrationTestSupport;
	FBattleRuntimeBundle Bundle;
	FBattleSelectionError SourceError;
	FBattleDataTableRuntimeSource Source{TSoftObjectPtr<UDataTable>(FSoftObjectPath(RuntimeTablePath))};
	if (!TestTrue(TEXT("The production presentation dependencies load"),
		Source.TryCreateInitialBattle(Bundle, SourceError))) return false;
	Canonical::FCatalogFixture Catalog;
	FString Error;
	if (!Canonical::TryLoadProductionFixture(*this, Catalog, Error))
	{
		AddError(Error);
		return false;
	}
	Canonical::FSetupSpec Spec;
	Spec.BattleValue = 11580;
	Spec.Policies.bShiftPromptEligible = false;
	Spec.Trainers = {{1, EBattleSide::Player, EBattleTrainerRole::Player, EBattleDecisionController::Human, {}},
		{2, EBattleSide::Opponent, EBattleTrainerRole::Opponent, EBattleDecisionController::EnemyAI, {}}};
	Spec.Battlers = {
		{1, 11, 0, TEXT("Species.Charizard"), TEXT("Nature.Hardy"), TEXT("Ability.Blaze"), {TEXT("Move.Bite")}},
		{2, 21, 0, TEXT("Species.Venusaur"), TEXT("Nature.Hardy"), TEXT("Ability.Overgrow"), {TEXT("Move.VineWhip")}}};
	Spec.Active = {{EBattleSide::Player, EBattlePosition::Left, 1, 11},
		{EBattleSide::Opponent, EBattlePosition::Left, 2, 21}};
	FBattleSetup Setup;
	if (!Canonical::TryBuildSetup(Catalog.Catalog, Spec, Setup, Error))
	{
		AddError(Error);
		return false;
	}
	FTestWorldWrapper World;
	if (!World.CreateTestWorld(EWorldType::Game))
	{
		World.ForwardErrorMessages(this);
		return false;
	}
	ABattleGameMode* GameMode = World.GetTestWorld()->SpawnActor<ABattleGameMode>();
	if (!TestNotNull(TEXT("The native feedback GameMode exists"), GameMode)) return false;
	FBattleActionFeedbackTestFixture::SetPresentationDependencies(*GameMode, Bundle);

	// Resolve the same real denial twice: first through the event builder, then
	// through GameMode's action checkpoint. No HUD or PIE session is created.
	for (int32 Run = 0; Run < 2; ++Run)
	{
		TUniquePtr<FBattleEngine> Engine;
		FBattleRejection Rejection;
		if (!TestTrue(TEXT("The seeded production-catalog battle begins"),
			FBattleEngine::TryCreate(Setup, Catalog.Catalog, MakeUnique<FSeededBattleRandom>(5), Engine, Rejection)
			&& Engine->TryBeginActionDecisionSequence(Rejection))) return false;
		FBattleDecision Bite;
		const TArray<FBattleDecisionRequest> Requests = Engine->GetPendingDecisionRequests();
		if (!TestTrue(TEXT("Legal Bite and Vine Whip decisions lock the turn"),
			Requests.Num() == 1 && TryCreateMoveDecision(Requests[0], TEXT("Move.Bite"), Bite)
			&& Engine->SubmitDecision(Bite).WasAccepted()
			&& SubmitOpponentMove(*Engine, TEXT("Move.VineWhip"))
			&& ResolveCurrentFightAction(*Engine))) return false;
		const FBattleSnapshot Before = Engine->GetSnapshotForObserver(Bundle.LocalTrainerId);
		const FBattleSnapshot CompleteBefore = Engine->GetSnapshot();
		if (Run == 0)
		{
			FBattleLockedAction CanceledAction;
			TArray<FBattleEvent> Events;
			if (!TestTrue(TEXT("The real pre-move gate cancels the slower Fight action"),
				ResolveCurrentFightAction(*Engine, &CanceledAction, &Events, &Error))) return false;
			TestEqual(TEXT("The denial publishes exactly one cancellation"),
				CountActionEvent(Events, CanceledAction.ActionId, EBattleEventType::ActionCanceled), 1);
			TestEqual(TEXT("The denied action never publishes MoveUsed"),
				CountActionEvent(Events, CanceledAction.ActionId, EBattleEventType::MoveUsed), 0);
			TestTrue(TEXT("The denied action ends before the next command request"),
				!Engine->GetCurrentLockedAction().IsSet() && Engine->GetPendingDecisionRequests().IsEmpty());
			const FBattleSnapshot After = Engine->GetSnapshotForObserver(Bundle.LocalTrainerId);
			const FBattleSnapshot CompleteAfter = Engine->GetSnapshot();
			const FBattlerId OpponentId = MakeNumericId<FBattlerId>(21);
			const FBattleObservedBattler* BeforeActor = CompleteBefore.FindObservedBattler(OpponentId);
			const FBattleObservedBattler* AfterActor = CompleteAfter.FindObservedBattler(OpponentId);
			TestTrue(TEXT("Pre-move denial spends no PP"), BeforeActor && AfterActor
				&& BeforeActor->Moves.Num() == 1 && AfterActor->Moves.Num() == 1
				&& BeforeActor->Moves[0].CurrentPP == AfterActor->Moves[0].CurrentPP);
			TArray<FText> Messages;
			if (!TestTrue(TEXT("One real cancellation produces generic feedback"),
				FBattleActionFeedbackTestFixture::TryBuildFeedback(*GameMode, CanceledAction,
					Before, After, Events, Messages, Error)))
			{
				AddError(Error);
				return false;
			}
			TestEqual(TEXT("The denial has one message"), Messages.Num(), 1);
			TestEqual(TEXT("The public fact names its actor without guessing the cause"),
				Messages.IsEmpty() ? FString() : Messages[0].ToString(), FString(TEXT("Venusaur couldn't move!")));
			const FBattleEvent* Canceled = Events.FindByPredicate([](const FBattleEvent& Event)
			{
				return Event.GetType() == EBattleEventType::ActionCanceled;
			});
			if (!TestNotNull(TEXT("The real cancellation fact exists"), Canceled)) return false;
			TArray<FBattleEvent> DuplicateFacts{*Canceled, *Canceled};
			TestFalse(TEXT("Duplicate cancellation facts fail closed"),
				FBattleActionFeedbackTestFixture::TryBuildFeedback(*GameMode, CanceledAction,
					Before, After, DuplicateFacts, Messages, Error));
			TestTrue(TEXT("A failed builder publishes no partial messages"), Messages.IsEmpty());
			TestFalse(TEXT("A missing cancellation fact fails closed"),
				FBattleActionFeedbackTestFixture::TryBuildFeedback(*GameMode, CanceledAction,
					Before, After, {}, Messages, Error));
			FBattleLockedAction WrongActor = CanceledAction;
			WrongActor.Decision = Bite;
			TestFalse(TEXT("A cancellation for another actor fails closed"),
				FBattleActionFeedbackTestFixture::TryBuildFeedback(*GameMode, WrongActor,
					Before, After, Events, Messages, Error));
			TestFalse(TEXT("An invalid snapshot fails closed"),
				FBattleActionFeedbackTestFixture::TryBuildFeedback(*GameMode, CanceledAction,
					Before, FBattleSnapshot(), Events, Messages, Error));
			TestTrue(TEXT("All invalid feedback leaves no partial messages"), Messages.IsEmpty());
		}
		else
		{
			FBattleActionFeedbackTestFixture::SetEngine(*GameMode, MoveTemp(Engine));
			FBattleEngine& Runtime = FBattleActionFeedbackTestFixture::GetEngine(*GameMode);
			TestFalse(TEXT("Headless GameMode stops at the presentation boundary"),
				FBattleActionFeedbackTestFixture::Advance(*GameMode, Error));
			TestEqual(TEXT("Canceled action reaches feedback without resolving nonexistent targets or effects"),
				Error, FString(TEXT("The Battle HUD is unavailable for Fight feedback.")));
			TestTrue(TEXT("The cancellation was consumed once and leaves end-turn pending"),
				!Runtime.GetCurrentLockedAction().IsSet()
				&& Runtime.GetSnapshot().GetPhase() == EBattlePhase::EndOfTurn
				&& Runtime.GetPendingDecisionRequests().IsEmpty());
			TestTrue(TEXT("Continuing after the presentation boundary returns the next command request"),
				FBattleActionFeedbackTestFixture::Advance(*GameMode, Error)
				&& Runtime.GetSnapshot().GetPhase() == EBattlePhase::Selecting
				&& Runtime.GetPendingDecisionRequests().Num() == 1);
			const uint64 Version = Runtime.GetSnapshot().GetStateVersion();
			FBattleActionFeedbackTestFixture::Acknowledge(*GameMode);
			FBattleActionFeedbackTestFixture::Acknowledge(*GameMode);
			TestEqual(TEXT("Acknowledgments without pending feedback cannot advance twice"),
				Runtime.GetSnapshot().GetStateVersion(), Version);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleActionFeedbackSelfHealCapTest,
	"PokemonSolarus.Battle.DexPart2.SelfHealFeedback.FullHpCap",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleActionFeedbackSelfHealCapTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattleActionFeedbackTests;
	namespace Canonical = BattleCanonicalIntegrationTestSupport;
	FBattleRuntimeBundle Bundle;
	FBattleSelectionError SourceError;
	FBattleDataTableRuntimeSource Source{TSoftObjectPtr<UDataTable>(FSoftObjectPath(RuntimeTablePath))};
	if (!TestTrue(TEXT("Production presentation dependencies load"),
		Source.TryCreateInitialBattle(Bundle, SourceError)))
	{
		AddError(SourceError.Diagnostic);
		return false;
	}
	Canonical::FCatalogFixture Catalog;
	FString Error;
	if (!Canonical::TryLoadProductionFixture(*this, Catalog, Error))
	{
		AddError(Error);
		return false;
	}
	FTestWorldWrapper World;
	if (!TestTrue(TEXT("Self-heal feedback test world exists"),
		World.CreateTestWorld(EWorldType::Game)))
	{
		World.ForwardErrorMessages(this);
		return false;
	}
	ABattleGameMode* GameMode = World.GetTestWorld()->SpawnActor<ABattleGameMode>();
	if (!TestNotNull(TEXT("Self-heal feedback GameMode exists"), GameMode)) return false;
	FBattleActionFeedbackTestFixture::SetPresentationDependencies(*GameMode, Bundle);
	bool bValid = true;
	for (int32 MoveIndex = 0; MoveIndex < 2; ++MoveIndex)
	{
		const FName MoveId(MoveIndex == 0 ? TEXT("Move.SoftBoiled") : TEXT("Move.SlackOff"));
		const FName SpeciesId(MoveIndex == 0 ? TEXT("Species.Chansey") : TEXT("Species.Slowbro"));
		const FName AbilityId(MoveIndex == 0 ? TEXT("Ability.NaturalCure") : TEXT("Ability.Oblivious"));
		for (int32 Injured = 0; Injured < 2; ++Injured)
		{
			const bool bInjured = Injured == 1;
			Canonical::FSetupSpec Spec;
			Spec.BattleValue = 15820 + MoveIndex * 2 + Injured;
			Spec.Trainers = {
				{1, EBattleSide::Player, EBattleTrainerRole::Player, EBattleDecisionController::Human, {}},
				{2, EBattleSide::Opponent, EBattleTrainerRole::Opponent, EBattleDecisionController::EnemyAI, {}}};
			Canonical::FBattlerSpec Player;
			Player.TrainerValue = 1;
			Player.BattlerValue = 11;
			Player.SpeciesId = SpeciesId;
			Player.AbilityId = AbilityId;
			Player.MoveIds = {MoveId};
			Player.CurrentHP = bInjured ? 20 : INDEX_NONE;
			Spec.Battlers.Add(Player);
			Canonical::FBattlerSpec Opponent;
			Opponent.TrainerValue = 2;
			Opponent.BattlerValue = 21;
			Opponent.SpeciesId = FName(TEXT("Species.Charizard"));
			Opponent.AbilityId = FName(TEXT("Ability.Blaze"));
			Opponent.MoveIds = {FName(TEXT("Move.NastyPlot"))};
			Spec.Battlers.Add(Opponent);
			Spec.Active = {{EBattleSide::Player, EBattlePosition::Left, 1, 11},
				{EBattleSide::Opponent, EBattlePosition::Left, 2, 21}};
			FBattleSetup Setup;
			if (!Canonical::TryBuildSetup(Catalog.Catalog, Spec, Setup, Error))
			{
				AddError(Error);
				return false;
			}
			UDataTable* PresentationTable = LoadObject<UDataTable>(nullptr,
				TEXT("/Game/Data/Battle/Initial/DT_InitialBattleMovePresentations.DT_InitialBattleMovePresentations"));
			const FBattleMovePresentationTableRow* Presentation = PresentationTable != nullptr
				? PresentationTable->FindRow<FBattleMovePresentationTableRow>(MoveId,
					TEXT("Batch 8 self-heal feedback"), false) : nullptr;
			if (!TestNotNull(TEXT("Imported self-heal presentation row"), Presentation)) return false;
			FBattleMovePresentationSourceRecord Record;
			Record.MoveId = MakeDefinitionId<FMoveId>(
				MoveIndex == 0 ? TEXT("Move.SoftBoiled") : TEXT("Move.SlackOff"));
			Record.Text.DisplayName = Presentation->DisplayName;
			Record.Text.ShortDescription = Presentation->ShortDescription;
			FBattleMovePresentationText StruggleText;
			TSharedPtr<const IBattleMoveDisplayResolver> Displays;
			FBattleSelectionError DisplayError;
			const TArray<FMoveId> RequiredMoves{Record.MoveId};
			const TArray<FBattleMovePresentationSourceRecord> Records{Record};
			if (!TestTrue(TEXT("Production-catalog self-heal display resolves"),
				Bundle.MoveDisplays->TryResolveStruggle(StruggleText)
				&& TryCreateBattleMoveDisplayResolver(Catalog.Catalog,
					Setup.GetCatalogReference(), RequiredMoves, Records, StruggleText,
					Displays, DisplayError)))
			{
				AddError(DisplayError.Diagnostic);
				return false;
			}
			FBattleActionFeedbackTestFixture::SetMoveDisplays(*GameMode, MoveTemp(Displays));
			TUniquePtr<FBattleEngine> Engine;
			FBattleRejection Rejection;
			if (!TestTrue(TEXT("Production self-heal battle begins"),
				FBattleEngine::TryCreate(Setup, Catalog.Catalog,
					MakeUnique<FSeededBattleRandom>(5), Engine, Rejection)
				&& Engine->TryBeginActionDecisionSequence(Rejection))) return false;
			const TArray<FBattleDecisionRequest> Requests = Engine->GetPendingDecisionRequests();
			FBattleDecision Decision;
			if (!TestTrue(TEXT("Legal self-heal and opponent decisions lock"),
				Requests.Num() == 1 && TryCreateMoveDecision(Requests[0], MoveId, Decision)
				&& Engine->SubmitDecision(Decision).WasAccepted()
				&& SubmitOpponentMove(*Engine, FName(TEXT("Move.NastyPlot"))))) return false;
			FBattleLockedAction Action;
			FBattleSnapshot Before;
			FBattleSnapshot After;
			TArray<FBattleEvent> Events;
			bool bFound = false;
			for (int32 ActionIndex = 0; ActionIndex < 2; ++ActionIndex)
			{
				Before = Engine->GetSnapshotForObserver(Bundle.LocalTrainerId);
				Events.Reset();
				if (!TestTrue(TEXT("Real locked Fight action resolves"),
					ResolveCurrentFightAction(*Engine, &Action, &Events, &Error)))
				{
					AddError(Error);
					return false;
				}
				After = Engine->GetSnapshotForObserver(Bundle.LocalTrainerId);
				if (Action.Decision.GetMoveId().GetDefinitionId().GetName() == MoveId)
				{
					bFound = true;
					break;
				}
			}
			if (!TestTrue(TEXT("The requested self-heal action resolved"), bFound)) return false;
			const FBattleObservedBattler* UserBefore = Before.FindObservedBattler(MakeNumericId<FBattlerId>(11));
			const FBattleObservedBattler* UserAfter = After.FindObservedBattler(MakeNumericId<FBattlerId>(11));
			const FBattleObservedBattler* FoeBefore = Before.FindObservedBattler(MakeNumericId<FBattlerId>(21));
			const FBattleObservedBattler* FoeAfter = After.FindObservedBattler(MakeNumericId<FBattlerId>(21));
			bValid &= TestTrue(TEXT("Self-heal spends one PP and leaves foe HP unchanged"),
				UserBefore != nullptr && UserAfter != nullptr && FoeBefore != nullptr && FoeAfter != nullptr
				&& UserBefore->Moves.Num() == 1 && UserAfter->Moves.Num() == 1
				&& UserBefore->Moves[0].CurrentPP == 10 && UserAfter->Moves[0].CurrentPP == 9
				&& FoeBefore->CurrentHP == FoeAfter->CurrentHP);
			if (UserBefore == nullptr || UserAfter == nullptr
				|| FoeBefore == nullptr || FoeAfter == nullptr) return false;
			bValid &= TestEqual(TEXT("One self-heal MoveUsed"),
				CountActionEvent(Events, Action.ActionId, EBattleEventType::MoveUsed), 1);
			TArray<FText> Messages;
			if (!TestTrue(TEXT("Real self-heal event feedback builds"),
				FBattleActionFeedbackTestFixture::TryBuildFeedback(*GameMode, Action,
					Before, After, Events, Messages, Error)))
			{
				AddError(Error);
				return false;
			}
			if (bInjured)
			{
				bValid &= TestTrue(TEXT("Injured heal changes HP without failure message"),
					UserBefore != nullptr && UserAfter != nullptr
					&& UserAfter->CurrentHP > UserBefore->CurrentHP
					&& CountActionEvent(Events, Action.ActionId, EBattleEventType::Healing) == 1
					&& CountActionEvent(Events, Action.ActionId, EBattleEventType::HPChanged) == 1
					&& CountActionEvent(Events, Action.ActionId, EBattleEventType::EffectCapped) == 0
					&& !Messages.ContainsByPredicate([](const FText& Text)
					{
					return Text.ToString() == TEXT("But it failed!");
					}));
			}
			else
			{
				const FBattleEvent* Cap = Events.FindByPredicate([&Action](const FBattleEvent& Event)
				{
					return Event.GetActionId() == Action.ActionId
						&& Event.GetType() == EBattleEventType::EffectCapped;
				});
				bValid &= TestTrue(TEXT("Full HP cap has one public matching zero-delta fact"),
					Cap != nullptr && UserBefore != nullptr && UserAfter != nullptr
					&& UserBefore->CurrentHP == UserBefore->MaxHP
					&& UserAfter->CurrentHP == UserBefore->CurrentHP
					&& Cap->GetVisibility().Level == EBattleVisibilityLevel::Public
					&& Cap->GetSource().DefinitionId == Action.Decision.GetMoveId().GetDefinitionId()
					&& !Cap->GetAffectedStat().IsSet() && !Cap->GetAffectedConditionId().IsSet()
					&& Cap->GetNumericBefore() == TOptional<int64>(UserBefore->MaxHP)
					&& Cap->GetNumericAfter() == TOptional<int64>(UserBefore->MaxHP)
					&& Cap->GetNumericDelta() == TOptional<int64>(0)
					&& CountActionEvent(Events, Action.ActionId, EBattleEventType::Healing) == 0
					&& CountActionEvent(Events, Action.ActionId, EBattleEventType::HPChanged) == 0);
				bValid &= TestEqual(TEXT("Announcement then one generic failure message"), Messages.Num(), 2);
				bValid &= TestEqual(TEXT("Exact generic failure text"),
					Messages.IsValidIndex(1) ? Messages[1].ToString() : FString(),
					FString(TEXT("But it failed!")));
				if (Cap != nullptr)
				{
					TArray<FBattleEvent> Duplicate = Events;
					Duplicate.Add(*Cap);
					bValid &= TestFalse(TEXT("Duplicate cap facts fail closed"),
						FBattleActionFeedbackTestFixture::TryBuildFeedback(*GameMode,
							Action, Before, After, Duplicate, Messages, Error));
					bValid &= TestTrue(TEXT("Rejected cap facts publish no messages"), Messages.IsEmpty());
					FBattleEventSpec WrongFact;
					WrongFact.EventOrdinal = Cap->GetEventOrdinal();
					WrongFact.BattleId = Cap->GetBattleId();
					WrongFact.TurnId = Cap->GetTurnId();
					WrongFact.ActionId = Cap->GetActionId();
					WrongFact.ResolutionId = Cap->GetResolutionId();
					WrongFact.Type = EBattleEventType::EffectCapped;
					WrongFact.Cause = Cap->GetCause();
					WrongFact.CauseActionKind = Cap->GetCauseActionKind();
					WrongFact.Source = Cap->GetSource();
					WrongFact.Targets.Append(Cap->GetTargets().GetData(), Cap->GetTargets().Num());
					WrongFact.NumericBefore = UserBefore->MaxHP - 1;
					WrongFact.NumericAfter = UserBefore->MaxHP - 1;
					WrongFact.NumericDelta = 0;
					WrongFact.Visibility = Cap->GetVisibility();
					FBattleEvent Malformed;
					if (!TestTrue(TEXT("Conflicting public cap fact can be represented"),
						FBattleEvent::TryCreate(WrongFact, Malformed))) return false;
					TArray<FBattleEvent> Conflicting = Events;
					for (FBattleEvent& Event : Conflicting)
						if (Event.GetEventOrdinal() == Cap->GetEventOrdinal()) Event = Malformed;
					bValid &= TestFalse(TEXT("Cap numeric facts conflicting with full-HP snapshot fail closed"),
						FBattleActionFeedbackTestFixture::TryBuildFeedback(*GameMode,
							Action, Before, After, Conflicting, Messages, Error));
					bValid &= TestTrue(TEXT("Conflicting cap facts publish no messages"), Messages.IsEmpty());
				}
			}
		}
	}
	return bValid;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleActionFeedbackTransformTest,
	"PokemonSolarus.Battle.Transform.ActionFeedback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleActionFeedbackTransformTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattleActionFeedbackTests;
	namespace Canonical = BattleCanonicalIntegrationTestSupport;
	FBattleRuntimeBundle Bundle;
	FBattleSelectionError SourceError;
	FBattleDataTableRuntimeSource Source{TSoftObjectPtr<UDataTable>(FSoftObjectPath(RuntimeTablePath))};
	Canonical::FCatalogFixture Catalog;
	FString Error;
	FTestWorldWrapper World;
	if (!TestTrue(TEXT("Production presentation dependencies load"),
			Source.TryCreateInitialBattle(Bundle, SourceError))
		|| !TestTrue(TEXT("The production catalog loads"),
			Canonical::TryLoadProductionFixture(*this, Catalog, Error))
		|| !TestTrue(TEXT("The feedback test world exists"), World.CreateTestWorld(EWorldType::Game)))
	{
		return false;
	}
	ABattleGameMode* GameMode = World.GetTestWorld()->SpawnActor<ABattleGameMode>();
	FBattleMovePresentationText StruggleText;
	if (!TestNotNull(TEXT("The feedback GameMode exists"), GameMode)
		|| !TestTrue(TEXT("The Struggle text resolves"),
			Bundle.MoveDisplays->TryResolveStruggle(StruggleText)))
	{
		return false;
	}
	FBattleActionFeedbackTestFixture::SetPresentationDependencies(*GameMode, Bundle);

	// Plays one turn of forced minimum draws, unless Draws says otherwise, and joins the text of the player's action.
	const auto PlayerActionText = [&](
		const Canonical::FBattlerSpec& Player,
		const Canonical::FBattlerSpec& Opponent,
		const TArray<BattleTest::FBattleExpectedRandomDraw>& Draws = {}) -> FString
	{
		Canonical::FSetupSpec Spec;
		Spec.BattleValue = 15840;
		Spec.Trainers = {
			{1, EBattleSide::Player, EBattleTrainerRole::Player, EBattleDecisionController::Human, {}},
			{2, EBattleSide::Opponent, EBattleTrainerRole::Opponent, EBattleDecisionController::EnemyAI, {}}};
		Spec.Battlers = {Player, Opponent};
		Spec.Active = {{EBattleSide::Player, EBattlePosition::Left, 1, 11},
			{EBattleSide::Opponent, EBattlePosition::Left, 2, 21}};
		const FName MoveName = Player.MoveIds[0];
		FBattleMovePresentationSourceRecord Record;
		Record.MoveId = MakeDefinitionId<FMoveId>(*MoveName.ToString());
		Record.Text.DisplayName = FText::FromString(MoveName.ToString().RightChop(5));
		Record.Text.ShortDescription = Record.Text.DisplayName;
		FBattleSetup Setup;
		TSharedPtr<const IBattleMoveDisplayResolver> Displays;
		FBattleSelectionError DisplayError;
		TUniquePtr<FBattleEngine> Engine;
		FBattleRejection Rejection;
		if (!Canonical::TryBuildSetup(Catalog.Catalog, Spec, Setup, Error))
		{
			return Error;
		}
		if (!TryCreateBattleMoveDisplayResolver(Catalog.Catalog, Setup.GetCatalogReference(),
				TArray<FMoveId>{Record.MoveId}, TArray<FBattleMovePresentationSourceRecord>{Record},
				StruggleText, Displays, DisplayError)
			|| !FBattleEngine::TryCreate(Setup, Catalog.Catalog,
				MakeUnique<BattleTest::FPurposeBattleRandom>(Draws),
				Engine, Rejection)
			|| !Engine->TryBeginActionDecisionSequence(Rejection))
		{
			return TEXT("The battle could not begin.");
		}
		FBattleActionFeedbackTestFixture::SetMoveDisplays(*GameMode, MoveTemp(Displays));
		const TArray<FBattleDecisionRequest> Requests = Engine->GetPendingDecisionRequests();
		FBattleDecision Decision;
		if (Requests.Num() != 1 || !TryCreateMoveDecision(Requests[0], MoveName, Decision)
			|| !Engine->SubmitDecision(Decision).WasAccepted()
			|| !SubmitOpponentMove(*Engine, Opponent.MoveIds[0]))
		{
			return TEXT("The decisions could not be locked.");
		}
		for (int32 ActionIndex = 0; ActionIndex < 2; ++ActionIndex)
		{
			const FBattleSnapshot Before = Engine->GetSnapshotForObserver(Bundle.LocalTrainerId);
			FBattleLockedAction Action;
			TArray<FBattleEvent> Events;
			if (!ResolveCurrentFightAction(*Engine, &Action, &Events, &Error))
			{
				return Error;
			}
			if (Action.Decision.GetMoveId() != Record.MoveId)
			{
				continue;
			}
			TArray<FText> Messages;
			if (!FBattleActionFeedbackTestFixture::TryBuildFeedback(*GameMode, Action, Before,
					Engine->GetSnapshotForObserver(Bundle.LocalTrainerId), Events, Messages, Error))
			{
				return Error;
			}
			return FString::JoinBy(Messages, TEXT(" | "), [](const FText& Text) { return Text.ToString(); });
		}
		return TEXT("The player's action did not resolve.");
	};
	const auto MakeBattler = [](const uint64 Trainer, const uint64 Battler,
		const TCHAR* Species, const TCHAR* Ability, const TCHAR* Move)
	{
		Canonical::FBattlerSpec Spec;
		Spec.TrainerValue = Trainer;
		Spec.BattlerValue = Battler;
		Spec.SpeciesId = FName(Species);
		Spec.AbilityId = FName(Ability);
		Spec.MoveIds = {FName(Move)};
		return Spec;
	};

	const Canonical::FBattlerSpec Ditto = MakeBattler(
		1, 11, TEXT("Species.Ditto"), TEXT("Ability.Limber"), TEXT("Move.Transform"));
	TestEqual(TEXT("A successful Transform names both species"),
		PlayerActionText(Ditto, MakeBattler(
			2, 21, TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), TEXT("Move.Harden"))),
		FString(TEXT("Ditto used Transform! | Ditto transformed into Blastoise!")));
	TestEqual(TEXT("A Transform stopped by a Substitute reports its failure"),
		PlayerActionText(Ditto, MakeBattler(
			2, 21, TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), TEXT("Move.Substitute"))),
		FString(TEXT("Ditto used Transform! | But it failed!")));
	TestEqual(TEXT("Burn Up by a user without its type reports its failure"),
		PlayerActionText(
			MakeBattler(1, 11, TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), TEXT("Move.BurnUp")),
			MakeBattler(2, 21, TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), TEXT("Move.Harden"))),
		FString(TEXT("Blastoise used BurnUp! | But it failed!")));
	TestEqual(TEXT("Burn Up that hits adds no line about the lost type"),
		PlayerActionText(
			MakeBattler(1, 11, TEXT("Species.Arcanine"), TEXT("Ability.Justified"), TEXT("Move.BurnUp")),
			MakeBattler(2, 21, TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), TEXT("Move.Harden"))),
		FString(TEXT("Arcanine used BurnUp!")));
	// These two have no text of their own yet; the feedback must still accept their events.
	TestEqual(TEXT("A Sucker Punch that met no attack is only announced"),
		PlayerActionText(
			MakeBattler(1, 11, TEXT("Species.Raticate"), TEXT("Ability.RunAway"), TEXT("Move.SuckerPunch")),
			MakeBattler(2, 21, TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), TEXT("Move.Harden"))),
		FString(TEXT("Raticate used SuckerPunch!")));
	Canonical::FBattlerSpec Kicker = MakeBattler(
		1, 11, TEXT("Species.Hitmonlee"), TEXT("Ability.Limber"), TEXT("Move.HighJumpKick"));
	Kicker.CurrentHP = 10;
	TestEqual(TEXT("A crash that knocks out the user reports the faint"),
		PlayerActionText(Kicker, MakeBattler(
			2, 21, TEXT("Species.Gengar"), TEXT("Ability.CursedBody"), TEXT("Move.Harden"))),
		FString(TEXT("Hitmonlee used HighJumpKick! | It doesn't affect Gengar... | Hitmonlee fainted!")));
	const Canonical::FBattlerSpec Puncher = MakeBattler(
		1, 11, TEXT("Species.Hitmonchan"), TEXT("Ability.IronFist"), TEXT("Move.FocusPunch"));
	TestEqual(TEXT("A Focus Punch that lost its focus reports that the user could not move"),
		PlayerActionText(Puncher, MakeBattler(
			2, 21, TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), TEXT("Move.Tackle"))),
		FString(TEXT("Hitmonchan couldn't move!")));
	// Body Slam paralyzes the user first; the user passes that check and loses its focus anyway.
	TestEqual(TEXT("Lost focus is not blamed on the user's paralysis"),
		PlayerActionText(Puncher, MakeBattler(
				2, 21, TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), TEXT("Move.BodySlam")),
			{{0, 99, 99, FBattleMajorStatusRules::GetParalysisActionGatePurpose()}}),
		FString(TEXT("Hitmonchan couldn't move!")));
	TestEqual(TEXT("A Counter with nothing to return is only announced"),
		PlayerActionText(
			MakeBattler(1, 11, TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), TEXT("Move.Counter")),
			MakeBattler(2, 21, TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), TEXT("Move.Harden"))),
		FString(TEXT("Snorlax used Counter!")));
	TestEqual(TEXT("A Counter that returns a hit is only announced"),
		PlayerActionText(
			MakeBattler(1, 11, TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), TEXT("Move.Counter")),
			MakeBattler(2, 21, TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), TEXT("Move.Tackle"))),
		FString(TEXT("Snorlax used Counter!")));
	TestEqual(TEXT("Rollout adds no line about its lock"),
		PlayerActionText(
			MakeBattler(1, 11, TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), TEXT("Move.Rollout")),
			MakeBattler(2, 21, TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), TEXT("Move.Harden"))),
		FString(TEXT("Snorlax used Rollout!")));
	TestEqual(TEXT("Defense Curl reports only the raised stat"),
		PlayerActionText(
			MakeBattler(1, 11, TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), TEXT("Move.DefenseCurl")),
			MakeBattler(2, 21, TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), TEXT("Move.Harden"))),
		FString(TEXT("Snorlax used DefenseCurl! | Snorlax's Defense rose!")));
	// Static rolls its paralysis, but the Electric type blocks it.
	TestEqual(TEXT("Static against an Electric attacker adds no immunity line"),
		PlayerActionText(
			MakeBattler(1, 11, TEXT("Species.Raichu"), TEXT("Ability.Static"), TEXT("Move.Tackle")),
			MakeBattler(2, 21, TEXT("Species.Electabuzz"), TEXT("Ability.Static"), TEXT("Move.Harden"))),
		FString(TEXT("Raichu used Tackle!")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
