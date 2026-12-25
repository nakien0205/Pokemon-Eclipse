#include "UI/BattleGameMode.h"

#include "Battle/BattleDecision.h"
#include "Battle/BattleDisplayNameResolver.h"
#include "Battle/BattleEvent.h"
#include "Battle/BattleSnapshot.h"
#include "UI/BattleHUDWidget.h"
#include "UI/BattlePokemonTransitionCoordinator.h"
#include "UI/BattlePlayerController.h"
#include "UI/BattlePresentationAdapter.h"

DEFINE_LOG_CATEGORY_STATIC(LogBattleGameModeSwitchFlow, Log, All);

namespace BattleGameModeSwitchFlowPrivate
{
	const FBattleObservedBattler* FindBattler(
		const FBattleSnapshot& Primary,
		const FBattleSnapshot& Fallback,
		const FBattlerId BattlerId)
	{
		const FBattleObservedBattler* Match = Primary.FindObservedBattler(BattlerId);
		return Match != nullptr ? Match : Fallback.FindObservedBattler(BattlerId);
	}

	bool HasTargetEvent(
		const TConstArrayView<FBattleEvent> Events,
		const EBattleEventType Type,
		const FBattlerId BattlerId)
	{
		return Events.ContainsByPredicate(
			[Type, BattlerId](const FBattleEvent& Event)
			{
				return Event.GetType() == Type
					&& Event.GetTargets().ContainsByPredicate(
						[BattlerId](const FBattleEventTarget& Target)
						{
							return Target.BattlerId == BattlerId;
						});
			});
	}

	const FBattleObservedBattler* FindPartyBattler(
		const FBattleSnapshot& Snapshot,
		const FTrainerId TrainerId,
		const FPartySlotId PartySlotId)
	{
		return Snapshot.GetObservedBattlers().FindByPredicate(
			[TrainerId, PartySlotId](const FBattleObservedBattler& Battler)
			{
				return Battler.TrainerId == TrainerId
					&& Battler.bPartySlotVisible
					&& Battler.PartySlotId == PartySlotId;
			});
	}
}

bool ABattleGameMode::TryInitializePlayerBattleDisplayOrder(FString& OutError)
{
	OutError.Reset();
	PlayerBattleDisplayOrder.Reset();
	if (!BattleEngine || !LocalTrainerId.IsValid())
	{
		OutError = TEXT("The Battle runtime is unavailable for card-order initialization.");
		return false;
	}
	const FBattleSnapshot Snapshot = BattleEngine->GetSnapshotForObserver(LocalTrainerId);
	if (!Snapshot.IsValid())
	{
		OutError = TEXT("The Battle runtime returned an invalid initial observer snapshot.");
		return false;
	}
	TArray<const FBattleObservedBattler*> Party;
	for (const FBattleObservedBattler& Battler : Snapshot.GetObservedBattlers())
	{
		if (Battler.TrainerId == LocalTrainerId && Battler.bPartySlotVisible)
		{
			Party.Add(&Battler);
		}
	}
	Party.Sort(
		[](const FBattleObservedBattler& Left, const FBattleObservedBattler& Right)
		{
			return Left.PartySlotId.GetIndex() < Right.PartySlotId.GetIndex();
		});
	if (Party.IsEmpty() || Party.Num() > FPartySlotId::PartySize)
	{
		OutError = TEXT("The local party cannot initialize the fixed six-card order.");
		return false;
	}
	for (const FBattleObservedBattler* Battler : Party)
	{
		if (Battler == nullptr || !Battler->BattlerId.IsValid()
			|| PlayerBattleDisplayOrder.Contains(Battler->BattlerId))
		{
			OutError = TEXT("The local party contains an invalid or duplicate battler identity.");
			PlayerBattleDisplayOrder.Reset();
			return false;
		}
		PlayerBattleDisplayOrder.Add(Battler->BattlerId);
	}
	return true;
}

bool ABattleGameMode::TryOpenPokemonSwitch(
	const EBattlePokemonMenuMode Mode,
	const FBattleDecisionRequest& Request,
	FString& OutError)
{
	OutError.Reset();
	ABattlePlayerController* PlayerController = BattlePlayerController.Get();
	UBattleHUDWidget* HUD = PlayerController
		? PlayerController->GetBattleHUDWidget() : nullptr;
	if (!BattleEngine || !BattleDisplayNames.IsValid() || !HUD
		|| BoundBattleHUD.Get() != HUD)
	{
		OutError = TEXT("The Battle runtime or HUD is unavailable for Pokemon switching.");
		return false;
	}
	const FBattleSnapshot Snapshot = BattleEngine->GetSnapshotForObserver(
		Request.GetDecisionOwnerTrainerId());
	FBattlePokemonSwitchProjection Projection;
	if (!FBattlePresentationAdapter::TryBuildPokemonSwitchProjection(
			Snapshot, Request, *BattleDisplayNames,
			Request.GetDecisionOwnerTrainerId() == LocalTrainerId
				? TConstArrayView<FBattlerId>(PlayerBattleDisplayOrder)
				: TConstArrayView<FBattlerId>(),
			Mode, Projection, OutError)
		|| !HUD->OpenPokemonSwitch(Projection))
	{
		if (OutError.IsEmpty())
		{
			OutError = TEXT("The Battle HUD rejected the complete Pokemon switch projection.");
		}
		return false;
	}
	bAwaitingMandatoryReplacementSelection =
		Mode == EBattlePokemonMenuMode::MandatoryReplacement;
	return true;
}

void ABattleGameMode::HandleBattlePokemonSwitchRequested(
	const FBattlePokemonSwitchIntent& Intent)
{
	if (bBattleRuntimeFailed || bBattleTurnInProgress)
	{
		return;
	}
	TGuardValue<bool> TurnGuard(bBattleTurnInProgress, true);
	const uint64 BeforeStateVersion = BattleEngine
		? BattleEngine->GetSnapshot().GetStateVersion() : 0;
	FString Error;
	if (TryResolvePokemonSwitchIntent(Intent, Error))
	{
		return;
	}
	if (BattleEngine
		&& BattleEngine->GetSnapshot().GetStateVersion() != BeforeStateVersion)
	{
		FailBattleRuntime(Error.IsEmpty()
			? TEXT("Pokemon switching failed after authoritative state changed.")
			: Error);
		return;
	}
	UE_LOG(LogBattleGameModeSwitchFlow, Warning,
		TEXT("Rejected a Pokemon switch intent without submitting another action: %s"),
		*Error);
	if (UBattleHUDWidget* HUD = BoundBattleHUD.Get())
	{
		(void)HUD->PresentPokemonSwitchRejection();
	}
}

bool ABattleGameMode::TryResolvePokemonSwitchIntent(
	const FBattlePokemonSwitchIntent& Intent,
	FString& OutError)
{
	OutError.Reset();
	if (!BattleEngine || !Intent.IsValid())
	{
		OutError = TEXT("The Pokemon switch intent is invalid.");
		return false;
	}
	const TArray<FBattleDecisionRequest> CurrentRequests =
		BattleEngine->GetPendingDecisionRequests();
	const FBattleDecisionRequest* CurrentRequest =
		CurrentRequests.FindByPredicate(
			[&Intent](const FBattleDecisionRequest& Request)
			{
				return AreBattleDecisionRequestsExactlyEqual(Request, Intent.Request);
			});
	FBattleRejection Rejection;
	if (CurrentRequest == nullptr)
	{
		OutError = TEXT("The Pokemon switch intent does not match the current request.");
		return false;
	}
	if (!CurrentRequest->Allows(Intent.Decision, Rejection))
	{
		OutError = FString::Printf(
			TEXT("The current request rejected the Pokemon switch decision (reason %d)."),
			static_cast<int32>(Rejection.Reason));
		return false;
	}

	if (Intent.Mode == EBattlePokemonMenuMode::VoluntarySwitch)
	{
		if (BattleEngine->GetSnapshot().GetPhase() != EBattlePhase::Selecting)
		{
			OutError = TEXT("The voluntary switch arrived outside action selection.");
			return false;
		}
		const FBattleResolution Submission = BattleEngine->SubmitDecision(Intent.Decision);
		if (!Submission.WasAccepted())
		{
			OutError = TEXT("BattleEngine rejected a currently allowed voluntary switch.");
			return false;
		}
		if (bSelfVsSelfDebugBattle)
		{
			if (!TryPresentNextSelfVsSelfDecision(OutError)) return false;
			if (BattleEngine->GetSnapshot().GetPhase() == EBattlePhase::Selecting)
			{
				return true;
			}
			ResetPresentedRequest();
			return TryContinueFightTurnAfterFeedback(OutError);
		}
		const FBattleOpponentPolicyResult OpponentResult =
			BattleEngine->RunSingleOpponentStrategicPolicy();
		if (OpponentResult.GetStatus() != EBattleOpponentPolicyStatus::Accepted
			|| !OpponentResult.GetAcceptedResolution().IsSet()
			|| !OpponentResult.GetAcceptedResolution()->WasAccepted()
			|| BattleEngine->GetSnapshot().GetPhase() != EBattlePhase::Locked)
		{
			OutError = TEXT("The opponent policy did not lock the voluntary-switch turn.");
			return false;
		}
		ResetPresentedRequest();
		return TryContinueFightTurnAfterFeedback(OutError);
	}

	if (Intent.Mode != EBattlePokemonMenuMode::MandatoryReplacement
		|| !bAwaitingMandatoryReplacementSelection
		|| BattleEngine->GetSnapshot().GetPhase() != EBattlePhase::MandatoryReplacement)
	{
		OutError = TEXT("The replacement intent arrived outside mandatory replacement.");
		return false;
	}
	const FBattleSnapshot BeforeSnapshot =
		BattleEngine->GetSnapshotForObserver(LocalTrainerId);
	const FBattlerId OutgoingBattlerId = DisplayedPlayerBattlerId;
	const FBattleResolution Resolution = BattleEngine->SubmitDecision(Intent.Decision);
	const FBattleSnapshot AfterSnapshot =
		BattleEngine->GetSnapshotForObserver(LocalTrainerId);
	if (!Resolution.WasAccepted() || !AfterSnapshot.IsValid()
		|| !BattleGameModeSwitchFlowPrivate::HasTargetEvent(
			Resolution.GetEvents(), EBattleEventType::EnteredActiveSlot, Intent.BattlerId)
		|| !BattleGameModeSwitchFlowPrivate::HasTargetEvent(
			Resolution.GetEvents(), EBattleEventType::Switched, Intent.BattlerId)
		|| (CurrentRequest->GetDecisionOwnerTrainerId() == LocalTrainerId
			&& !TryApplyPlayerBattleDisplaySwap(
				OutgoingBattlerId, Intent.BattlerId, OutError)))
	{
		if (OutError.IsEmpty())
		{
			OutError = TEXT("The mandatory replacement lacked its confirmed engine transition.");
		}
		return false;
	}
	bAwaitingMandatoryReplacementSelection = false;
	return TryPresentPokemonSwitchFeedback(
		BeforeSnapshot, AfterSnapshot, Resolution.GetEvents(),
		FBattlerId(), Intent.BattlerId, false, OutError);
}

bool ABattleGameMode::TryExecuteCurrentVoluntarySwitch(FString& OutError)
{
	OutError.Reset();
	if (!BattleEngine)
	{
		OutError = TEXT("The Battle engine is unavailable for voluntary switching.");
		return false;
	}
	const TOptional<FBattleLockedAction> Action = BattleEngine->GetCurrentLockedAction();
	if (!Action.IsSet() || Action->Decision.GetActionKind() != EBattleActionKind::Switch)
	{
		OutError = TEXT("The current locked action is not a voluntary switch.");
		return false;
	}
	const FBattleSnapshot BeforeSnapshot =
		BattleEngine->GetSnapshotForObserver(LocalTrainerId);
	const FBattleSnapshot OwnerBeforeSnapshot =
		BattleEngine->GetSnapshotForObserver(
			Action->Decision.GetDecisionOwnerTrainerId());
	const FBattlerId OutgoingBattlerId = Action->Decision.GetActingBattlerId();
	const FBattleObservedBattler* IncomingBefore =
		BattleGameModeSwitchFlowPrivate::FindPartyBattler(
			OwnerBeforeSnapshot, Action->Decision.GetDecisionOwnerTrainerId(),
			Action->Decision.GetSwitchPartySlotId());
	if (!BeforeSnapshot.IsValid() || IncomingBefore == nullptr)
	{
		OutError = TEXT("The selected reserve is unavailable in the pre-switch observer snapshot.");
		return false;
	}
	const FBattlerId IncomingBattlerId = IncomingBefore->BattlerId;
	const FBattleResolution Resolution = BattleEngine->ExecuteCurrentSwitch();
	const FBattleSnapshot AfterSnapshot =
		BattleEngine->GetSnapshotForObserver(LocalTrainerId);
	if (!Resolution.WasAccepted() || !AfterSnapshot.IsValid()
		|| !BattleGameModeSwitchFlowPrivate::HasTargetEvent(
			Resolution.GetEvents(), EBattleEventType::LeftActiveSlot, OutgoingBattlerId)
		|| !BattleGameModeSwitchFlowPrivate::HasTargetEvent(
			Resolution.GetEvents(), EBattleEventType::EnteredActiveSlot, IncomingBattlerId)
		|| !BattleGameModeSwitchFlowPrivate::HasTargetEvent(
			Resolution.GetEvents(), EBattleEventType::Switched, IncomingBattlerId)
		|| (Action->Decision.GetDecisionOwnerTrainerId() == LocalTrainerId
			&& !TryApplyPlayerBattleDisplaySwap(
				OutgoingBattlerId, IncomingBattlerId, OutError)))
	{
		if (OutError.IsEmpty())
		{
			OutError = TEXT("The voluntary switch lacked its complete engine event transition.");
		}
		return false;
	}
	return TryPresentPokemonSwitchFeedback(
		BeforeSnapshot, AfterSnapshot, Resolution.GetEvents(),
		OutgoingBattlerId, IncomingBattlerId, true, OutError);
}

bool ABattleGameMode::TryApplyPlayerBattleDisplaySwap(
	const FBattlerId OutgoingBattlerId,
	const FBattlerId IncomingBattlerId,
	FString& OutError)
{
	const int32 OutgoingIndex = PlayerBattleDisplayOrder.IndexOfByKey(OutgoingBattlerId);
	const int32 IncomingIndex = PlayerBattleDisplayOrder.IndexOfByKey(IncomingBattlerId);
	if (OutgoingIndex == INDEX_NONE || IncomingIndex == INDEX_NONE
		|| OutgoingIndex == IncomingIndex)
	{
		OutError = TEXT("The confirmed switch identities do not match the battle-only card order.");
		return false;
	}
	PlayerBattleDisplayOrder.Swap(OutgoingIndex, IncomingIndex);
	return true;
}

bool ABattleGameMode::TryPresentPokemonSwitchFeedback(
	const FBattleSnapshot& BeforeSnapshot,
	const FBattleSnapshot& AfterSnapshot,
	const TConstArrayView<FBattleEvent> Events,
	const FBattlerId OutgoingBattlerId,
	const FBattlerId IncomingBattlerId,
	const bool bIncludeRecall,
	FString& OutError)
{
	using namespace BattleGameModeSwitchFlowPrivate;
	OutError.Reset();
	UBattleHUDWidget* HUD = BoundBattleHUD.Get();
	const FBattleObservedBattler* Incoming =
		FindBattler(AfterSnapshot, BeforeSnapshot, IncomingBattlerId);
	FText IncomingName;
	if (!HUD || !BattleDisplayNames.IsValid() || !Incoming
		|| !HasTargetEvent(Events, EBattleEventType::EnteredActiveSlot, IncomingBattlerId)
		|| !BattleDisplayNames->TryResolveSpeciesName(
			Incoming->OwnSpeciesFormId, IncomingName))
	{
		OutError = TEXT("The confirmed switch cannot be presented from observer-safe facts.");
		return false;
	}
	FBattlePokemonTransitionRequest TransitionRequest;
	if (!TryBuildPokemonTransitionRequest(
		BeforeSnapshot,
		AfterSnapshot,
		Events,
		OutgoingBattlerId,
		IncomingBattlerId,
		bIncludeRecall,
		TransitionRequest,
		OutError))
	{
		return false;
	}

	const bool bIncomingIsPlayer = Incoming->TrainerId == LocalTrainerId;
	const FBattlerId PlayerBattlerId = bIncomingIsPlayer
		? IncomingBattlerId : DisplayedPlayerBattlerId;
	const FBattlerId OpponentBattlerId = bIncomingIsPlayer
		? DisplayedOpponentBattlerId : IncomingBattlerId;
	const FBattleObservedBattler* Player = FindBattler(
		AfterSnapshot, BeforeSnapshot, PlayerBattlerId);
	const FBattleObservedBattler* Opponent = FindBattler(
		AfterSnapshot, BeforeSnapshot, OpponentBattlerId);
	FText PlayerName;
	FText OpponentName;
	if (!Player || !Opponent
		|| !BattleDisplayNames->TryResolveSpeciesName(
			Player->OwnSpeciesFormId, PlayerName)
		|| !BattleDisplayNames->TryResolveSpeciesName(
			Opponent->OwnSpeciesFormId, OpponentName)
		|| !HUD->InitializeHealthPanels(
			PlayerName, Player->CurrentHP, Player->MaxHP,
			OpponentName, Opponent->CurrentHP, Opponent->MaxHP,
			Player->Level, Opponent->Level))
	{
		OutError = TEXT("The confirmed switch could not update the active health panels.");
		return false;
	}
	if (!TryStartPokemonTransition(TransitionRequest, false, OutError))
	{
		if (OutError.IsEmpty())
		{
			OutError = TEXT("The confirmed switch could not start its presentation.");
		}
		return false;
	}
	if (bIncomingIsPlayer)
	{
		DisplayedPlayerBattlerId = IncomingBattlerId;
	}
	else
	{
		DisplayedOpponentBattlerId = IncomingBattlerId;
	}
	return true;
}

bool ABattleGameMode::TryHandleMandatoryReplacement(FString& OutError)
{
	OutError.Reset();
	if (!BattleEngine
		|| BattleEngine->GetSnapshot().GetPhase() != EBattlePhase::MandatoryReplacement)
	{
		OutError = TEXT("The Battle engine is not awaiting mandatory replacement.");
		return false;
	}
	const TArray<FBattleDecisionRequest> Requests =
		BattleEngine->GetPendingDecisionRequests();
	if (Requests.Num() != 1
		|| Requests[0].GetRequestKind()
			!= EBattleDecisionRequestKind::MandatoryReplacement)
	{
		OutError = TEXT("The playable Single Battle requires exactly one replacement request.");
		return false;
	}
	const FBattleDecisionRequest& Request = Requests[0];
	if (Request.GetDecisionOwnerTrainerId() == LocalTrainerId || bSelfVsSelfDebugBattle)
	{
		return TryOpenPokemonSwitch(
			EBattlePokemonMenuMode::MandatoryReplacement, Request, OutError);
	}

	if (Request.GetLegalSwitchPartySlots().IsEmpty())
	{
		OutError = TEXT("Jack's replacement request has no legal canonical slot.");
		return false;
	}
	const FPartySlotId PartySlotId = Request.GetLegalSwitchPartySlots()[0];
	const FBattleSnapshot CompleteBefore = BattleEngine->GetSnapshot();
	const FBattleObservedBattler* IncomingBefore =
		BattleGameModeSwitchFlowPrivate::FindPartyBattler(
			CompleteBefore, Request.GetDecisionOwnerTrainerId(), PartySlotId);
	FBattleDecision Decision;
	FBattleRejection Rejection;
	if (!IncomingBefore
		|| !FBattleDecision::TryCreateReplacement(
			Request.GetStateVersion(), Request.GetDecisionOwnerTrainerId(),
			PartySlotId, Request.GetActingSlotId(), Decision)
		|| !Request.Allows(Decision, Rejection))
	{
		OutError = TEXT("Jack's fixed next-slot replacement could not create an allowed decision.");
		return false;
	}
	const FBattlerId IncomingBattlerId = IncomingBefore->BattlerId;
	const FBattleSnapshot BeforeSnapshot =
		BattleEngine->GetSnapshotForObserver(LocalTrainerId);
	const FBattleResolution Resolution = BattleEngine->SubmitDecision(Decision);
	const FBattleSnapshot AfterSnapshot =
		BattleEngine->GetSnapshotForObserver(LocalTrainerId);
	if (!Resolution.WasAccepted() || !AfterSnapshot.IsValid()
		|| !BattleGameModeSwitchFlowPrivate::HasTargetEvent(
			Resolution.GetEvents(), EBattleEventType::EnteredActiveSlot, IncomingBattlerId)
		|| !BattleGameModeSwitchFlowPrivate::HasTargetEvent(
			Resolution.GetEvents(), EBattleEventType::Switched, IncomingBattlerId))
	{
		OutError = TEXT("BattleEngine rejected Jack's exact fixed replacement.");
		return false;
	}
	return TryPresentPokemonSwitchFeedback(
		BeforeSnapshot, AfterSnapshot, Resolution.GetEvents(),
		FBattlerId(), IncomingBattlerId, false, OutError);
}
