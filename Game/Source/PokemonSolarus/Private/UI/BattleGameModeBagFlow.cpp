#include "UI/BattleGameMode.h"

#include "Battle/BattleDisplayNameResolver.h"
#include "Battle/BattleEvent.h"
#include "Battle/BattleOpponentPolicy.h"
#include "Battle/BattleSnapshot.h"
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
	if (!SelectedTarget || SelectedTarget->TrainerId != LocalTrainerId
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
	const FBattleOpponentPolicyResult OpponentResult =
		BattleEngine->RunSingleOpponentUniformPolicy();
	if (OpponentResult.GetStatus() != EBattleOpponentPolicyStatus::Accepted
		|| !OpponentResult.GetAcceptedResolution().IsSet()
		|| !OpponentResult.GetAcceptedResolution()->WasAccepted()
		|| !BattleEngine->GetPendingDecisionRequests().IsEmpty()
		|| BattleEngine->GetSnapshot().GetPhase() != EBattlePhase::Locked)
	{
		OutError = TEXT("The opponent policy did not lock the Battle Bag turn.");
		return false;
	}

	ResetPresentedRequest();
	const FBattleResolution ActionStart = BattleEngine->BeginNextLockedAction();
	const TOptional<FBattleLockedAction> CurrentAction =
		BattleEngine->GetCurrentLockedAction();
	if (!ActionStart.WasAccepted() || !CurrentAction.IsSet()
		|| CurrentAction->Decision.GetActionKind() != EBattleActionKind::Bag)
	{
		OutError = TEXT("The player's locked Battle Bag action could not begin first.");
		return false;
	}

	const FBattleResolution ItemResolution = BattleEngine->ExecuteCurrentBagItem();
	if (!ItemResolution.WasAccepted())
	{
		OutError = TEXT("The current Battle Bag transaction was rejected.");
		return false;
	}
	int64 RestoredHP = 0;
	int32 HealingEventCount = 0;
	for (const FBattleEvent& Event : ItemResolution.GetEvents())
	{
		if (Event.GetType() != EBattleEventType::Healing)
		{
			continue;
		}
		if (!Event.GetNumericDelta().IsSet()
			|| Event.GetNumericDelta().GetValue() <= 0
			|| Event.GetTargets().Num() != 1
			|| Event.GetTargets()[0].BattlerId != Intent.TargetBattlerId)
		{
			OutError = TEXT("The Battle Bag healing event did not match the selected target.");
			return false;
		}
		RestoredHP = Event.GetNumericDelta().GetValue();
		++HealingEventCount;
	}
	if (HealingEventCount != 1 || RestoredHP <= 0)
	{
		OutError = TEXT("The accepted Hyper Potion transaction published no single healing delta.");
		return false;
	}

	const FBattleSnapshot AfterSnapshot =
		BattleEngine->GetSnapshotForObserver(LocalTrainerId);
	const FBattleObservedBattler* Target =
		AfterSnapshot.FindObservedBattler(Intent.TargetBattlerId);
	FText TargetName;
	if (!AfterSnapshot.IsValid() || !Target
		|| !BattleDisplayNames->TryResolveSpeciesName(Target->SpeciesFormId, TargetName))
	{
		OutError = TEXT("The post-item HP projection could not be presented.");
		return false;
	}
	if (Intent.TargetBattlerId == DisplayedPlayerBattlerId
		&& !HUD->AnimatePlayerHPTo(Target->CurrentHP, Target->MaxHP, 0.25f))
	{
		OutError = TEXT("The healed active Pokemon's HP could not be presented.");
		return false;
	}

	const FText Feedback = FText::Format(
		NSLOCTEXT("BattleGameModeBagFlow", "HyperPotionRestored",
			"Hyper Potion restored {0} HP to {1}!"),
		FText::AsNumber(RestoredHP), TargetName);
	if (!HUD->BeginBagUseFeedback(Feedback))
	{
		OutError = TEXT("The Battle HUD could not enter item-use feedback.");
		return false;
	}
	bAwaitingBagUseFeedback = true;
	UE_LOG(LogBattleGameModeBagFlow, Log,
		TEXT("Hyper Potion restored %lld HP; waiting for C or X before the opponent action."),
		RestoredHP);
	return true;
}
