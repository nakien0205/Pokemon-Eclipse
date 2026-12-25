#include "UI/BattleGameMode.h"

#include "Battle/BattleDisplayNameResolver.h"
#include "Battle/BattleEvent.h"
#include "Battle/BattleOpponentPolicy.h"
#include "Battle/BattleSnapshot.h"
#include "BattleBagUseFeedback.h"
#include "UI/BattleBagFlowState.h"
#include "UI/BattleHUDWidget.h"
#include "UI/BattlePlayerController.h"
#include "UI/BattlePresentationAdapter.h"

DEFINE_LOG_CATEGORY_STATIC(LogBattleGameModeBagFlow, Log, All);

bool ABattleGameMode::TryOpenBattleBag(FString& OutError)
{
	OutError.Reset();
	ABattlePlayerController* PlayerController = BattlePlayerController.Get();
	UBattleHUDWidget* HUD = PlayerController
		? PlayerController->GetBattleHUDWidget()
		: nullptr;
	FBattleSnapshot Snapshot;
	FBattleDecisionRequest Request;
	if (!PlayerController || !HUD || !BattleDisplayNames.IsValid()
		|| !BattleItemDisplays.IsValid()
		|| !TryGetCurrentPresentationContext(Snapshot, Request, OutError))
	{
		if (OutError.IsEmpty())
		{
			OutError = TEXT("The Battle Bag presentation dependencies are unavailable.");
		}
		return false;
	}
	if (!IsSamePresentedRequest(
		Request, PlayerController->GetBattleHUDPresentationGeneration()))
	{
		ResetPresentedRequest();
		(void)RefreshBattleHUDPresentation(false);
		return false;
	}

	FBattleBagProjection Projection;
	if (!FBattlePresentationAdapter::TryBuildBagProjection(
		Snapshot, Request, *BattleDisplayNames, *BattleItemDisplays,
		Request.GetDecisionOwnerTrainerId() == LocalTrainerId
			? TConstArrayView<FBattlerId>(PlayerBattleDisplayOrder)
			: TConstArrayView<FBattlerId>(),
		Projection, OutError))
	{
		return false;
	}
	if (!HUD->OpenBattleBag(Projection))
	{
		OutError = TEXT("The Battle HUD rejected the current Bag projection.");
		return false;
	}
	return true;
}

void ABattleGameMode::HandleBattleBagUseRequested(
	const FBattleBagUseIntent& Intent)
{
	if (bBattleRuntimeFailed || bBattleTurnInProgress || bAwaitingBagUseFeedback)
	{
		return;
	}
	TGuardValue<bool> TurnGuard(bBattleTurnInProgress, true);
	FString Error;
	if (!TryResolveBagUse(Intent, Error) && !Error.IsEmpty())
	{
		FailBattleRuntime(Error);
	}
}

bool ABattleGameMode::TryResolveBagUse(
	const FBattleBagUseIntent& Intent,
	FString& OutError)
{
	OutError.Reset();
	ABattlePlayerController* PlayerController = BattlePlayerController.Get();
	UBattleHUDWidget* HUD = PlayerController
		? PlayerController->GetBattleHUDWidget()
		: nullptr;
	if (!BattleEngine || !PlayerController || !HUD || !Intent.IsValid()
		|| BoundBattleHUD.Get() != HUD)
	{
		OutError = TEXT("The Battle runtime or Bag intent is unavailable.");
		return false;
	}

	FBattleSnapshot Snapshot;
	FBattleDecisionRequest Request;
	if (!TryGetCurrentPresentationContext(Snapshot, Request, OutError))
	{
		return false;
	}
	if (!IsSamePresentedRequest(
		Request, PlayerController->GetBattleHUDPresentationGeneration())
		|| !AreBattleDecisionRequestsExactlyEqual(Intent.Request, Request))
	{
		ResetPresentedRequest();
		HUD->CloseCommandChildFlow();
		(void)RefreshBattleHUDPresentation(false);
		return false;
	}
	const FBattleObservedBattler* SelectedTarget =
		Snapshot.FindObservedBattler(Intent.TargetBattlerId);
	if (!SelectedTarget
		|| SelectedTarget->TrainerId != Request.GetDecisionOwnerTrainerId()
		|| !SelectedTarget->bPartySlotVisible
		|| SelectedTarget->PartySlotId != Intent.PartySlotId)
	{
		OutError = TEXT("The Battle Bag target identity does not match the selected party slot.");
		return false;
	}

	FBattleDecision Decision;
	if (!FBattleDecision::TryCreateBag(
		Request.GetStateVersion(), Request.GetDecisionOwnerTrainerId(),
		Request.GetActingBattlerId(), Intent.ItemId, Intent.PartySlotId,
		FActiveSlotId(), Decision))
	{
		OutError = TEXT("Could not construct the typed Battle Bag decision.");
		return false;
	}
	FBattleRejection Rejection;
	if (!Request.Allows(Decision, Rejection))
	{
		if (!HUD->PresentBagTargetRejection())
		{
			OutError = TEXT("The Battle HUD could not present the rejected Bag target.");
			return false;
		}
		return true;
	}

	const FBattleResolution PlayerSubmission = BattleEngine->SubmitDecision(Decision);
	if (!PlayerSubmission.WasAccepted())
	{
		OutError = TEXT("BattleEngine rejected the current allowed Bag decision.");
		return false;
	}
	if (bSelfVsSelfDebugBattle)
	{
		if (!TryPresentNextSelfVsSelfDecision(OutError)) return false;
		if (BattleEngine->GetSnapshot().GetPhase() == EBattlePhase::Selecting)
		{
			return true;
		}
	}
	else
	{
		const FBattleOpponentPolicyResult OpponentResult =
			BattleEngine->RunSingleOpponentStrategicPolicy();
		if (OpponentResult.GetStatus() != EBattleOpponentPolicyStatus::Accepted
			|| !OpponentResult.GetAcceptedResolution().IsSet()
			|| !OpponentResult.GetAcceptedResolution()->WasAccepted())
		{
			OutError = TEXT("The opponent policy did not lock the Battle Bag turn.");
			return false;
		}
	}
	if (!BattleEngine->GetPendingDecisionRequests().IsEmpty()
		|| BattleEngine->GetSnapshot().GetPhase() != EBattlePhase::Locked)
	{
		OutError = TEXT("The Battle Bag decisions did not lock the turn.");
		return false;
	}

	ResetPresentedRequest();
	return TryContinueFightTurnAfterFeedback(OutError);
}

bool ABattleGameMode::TryPresentCurrentBagAction(FString& OutError)
{
	OutError.Reset();
	UBattleHUDWidget* HUD = BoundBattleHUD.Get();
	const TOptional<FBattleLockedAction> CurrentAction = BattleEngine
		? BattleEngine->GetCurrentLockedAction() : TOptional<FBattleLockedAction>();
	if (!HUD || !CurrentAction.IsSet()
		|| CurrentAction->Decision.GetActionKind() != EBattleActionKind::Bag
		|| !BattleDisplayNames.IsValid() || !BattleItemDisplays.IsValid())
	{
		OutError = TEXT("The current locked Bag action cannot be presented.");
		return false;
	}
	const FBattleDecision& Decision = CurrentAction->Decision;
	const FBattleResolution ItemResolution = BattleEngine->ExecuteCurrentBagItem();
	if (!ItemResolution.WasAccepted())
	{
		OutError = TEXT("The current Battle Bag transaction was rejected.");
		return false;
	}
	const FBattleSnapshot AfterSnapshot = BattleEngine->GetSnapshotForObserver(
		Decision.GetDecisionOwnerTrainerId());
	const FBattleObservedBattler* Target = AfterSnapshot.GetObservedBattlers().FindByPredicate(
		[&Decision](const FBattleObservedBattler& Candidate)
		{
			return Candidate.TrainerId == Decision.GetDecisionOwnerTrainerId()
				&& Candidate.PartySlotId == Decision.GetItemPartyTargetId();
		});
	FText TargetName;
	if (!AfterSnapshot.IsValid() || !Target || !Target->BattlerId.IsValid()
		|| !BattleDisplayNames->TryResolveSpeciesName(Target->OwnSpeciesFormId, TargetName))
	{
		OutError = TEXT("The post-item HP projection could not be presented.");
		return false;
	}
	FBattleBagUseFeedbackPresentation Feedback;
	if (!BattleBagUseFeedback::TryBuild(
			Decision.GetItemId(), Target->BattlerId, TargetName,
			*BattleItemDisplays, ItemResolution.GetEvents(), Feedback, OutError))
	{
		return false;
	}
	if (Feedback.bAnimateHP && Target->BattlerId == DisplayedPlayerBattlerId
		&& !HUD->AnimatePlayerHPTo(Target->CurrentHP, Target->MaxHP, 0.25f))
	{
		OutError = TEXT("The healed active Pokemon's HP could not be presented.");
		return false;
	}
	if (Feedback.bAnimateHP && Target->BattlerId == DisplayedOpponentBattlerId
		&& !HUD->AnimateOpponentHPTo(Target->CurrentHP, Target->MaxHP, 0.25f))
	{
		OutError = TEXT("The healed opponent Pokemon's HP could not be presented.");
		return false;
	}
	if (!HUD->BeginBagUseFeedback(Feedback.Message))
	{
		OutError = TEXT("The Battle HUD could not enter item-use feedback.");
		return false;
	}
	bAwaitingBagUseFeedback = true;
	UE_LOG(LogBattleGameModeBagFlow, Log,
		TEXT("Presented resolved Bag feedback: %s"), *Feedback.Message.ToString());
	return true;
}
