#include "UI/BattleGameMode.h"

#include "Battle/BattleDecision.h"
#include "Battle/BattleEngine.h"
#include "Battle/BattleEvent.h"
#include "Battle/BattleSnapshot.h"
#include "UI/BattleDebugReturnTravelOption.h"
#include "UI/BattleHUDDisplayState.h"
#include "UI/BattleHUDWidget.h"
#include "UI/BattleMoveSelectorState.h"
#include "UI/BattlePlayerController.h"
#include "UI/BattlePokemonFieldPresentation.h"
#include "UI/BattlePokemonFieldSpriteCatalog.h"
#include "UI/BattlePresentationAdapter.h"

DEFINE_LOG_CATEGORY_STATIC(LogBattleGameModeFourMoveFlow, Log, All);

namespace BattleGameModePrivate
{
	constexpr int32 MaxLockedActionSteps = 8;
}

void ABattleGameMode::HandleBattleCommandRequested(
	const EBattleUICommand RequestedCommand)
{
	if (bBattleRuntimeFailed)
	{
		return;
	}
	ABattlePlayerController* PlayerController = BattlePlayerController.Get();
	UBattleHUDWidget* HUD = PlayerController
		? PlayerController->GetBattleHUDWidget()
		: nullptr;
	if (bBattleTurnInProgress || !PlayerController
		|| !PlayerController->IsBattleHUDAvailable()
		|| BoundBattleHUD.Get() != HUD)
	{
		UE_LOG(LogBattleGameModeFourMoveFlow, Warning,
			TEXT("Ignored a Battle command while the Step 1 HUD or turn flow was unavailable."));
		return;
	}
	if (RequestedCommand == EBattleUICommand::Bag)
	{
		FString Error;
		if (!TryOpenBattleBag(Error) && !Error.IsEmpty())
		{
			FailBattleRuntime(Error);
		}
		return;
	}
	if (RequestedCommand == EBattleUICommand::Pokemon)
	{
		FBattleSnapshot Snapshot;
		FBattleDecisionRequest Request;
		FString Error;
		if (!TryGetCurrentPresentationContext(Snapshot, Request, Error)
			|| !IsSamePresentedRequest(
				Request, PlayerController->GetBattleHUDPresentationGeneration()))
		{
			ResetPresentedRequest();
			(void)RefreshBattleHUDPresentation(false);
			return;
		}
		if (!TryOpenPokemonSwitch(
				EBattlePokemonMenuMode::VoluntarySwitch, Request, Error))
		{
			FailBattleRuntime(Error.IsEmpty()
				? TEXT("The voluntary Pokemon switch menu could not open.")
				: Error);
		}
		return;
	}
	if (RequestedCommand == EBattleUICommand::Fight)
	{
		if (!HUD->OpenMoveSelector())
		{
			FailBattleRuntime(TEXT("The playable Step 1 command did not open Fight selection."));
		}
		return;
	}
	if (RequestedCommand == EBattleUICommand::Run)
	{
		if (bSelfVsSelfDebugBattle)
		{
			// The debug scenario is a Trainer Battle, where Run is unavailable.
			return;
		}
		FBattleSnapshot Snapshot;
		FBattleDecisionRequest Request;
		FString Error;
		if (!TryGetCurrentPresentationContext(Snapshot, Request, Error)
			|| !IsSamePresentedRequest(Request, PlayerController->GetBattleHUDPresentationGeneration()))
		{
			ResetPresentedRequest();
			(void)RefreshBattleHUDPresentation(false);
			return;
		}
		FBattleDecision Decision;
		if (!FBattleDecision::TryCreateSimpleAction(
			Request.GetStateVersion(), Request.GetRequestKind(),
			Request.GetDecisionOwnerTrainerId(), Request.GetActingBattlerId(),
			EBattleActionKind::Run, Decision))
		{
			FailBattleRuntime(TEXT("Could not construct the typed Run decision."));
			return;
		}
		FBattleRejection Rejection;
		if (!Request.Allows(Decision, Rejection))
		{
			ResetPresentedRequest();
			(void)RefreshBattleHUDPresentation(false);
			return;
		}
		TGuardValue<bool> TurnGuard(bBattleTurnInProgress, true);
		const FBattleResolution PlayerResult = BattleEngine->SubmitDecision(Decision);
		if (!PlayerResult.WasAccepted())
		{
			FailBattleRuntime(TEXT("BattleEngine rejected the current allowed Run decision."));
			return;
		}
		const FBattleOpponentPolicyResult OpponentResult =
			BattleEngine->RunSingleOpponentStrategicPolicy();
		if (OpponentResult.GetStatus() != EBattleOpponentPolicyStatus::Accepted
			|| !OpponentResult.GetAcceptedResolution().IsSet()
			|| !OpponentResult.GetAcceptedResolution()->WasAccepted()
			|| BattleEngine->GetSnapshot().GetPhase() != EBattlePhase::Locked)
		{
			FailBattleRuntime(TEXT("The opponent policy did not lock the Run turn."));
			return;
		}
		const FBattleResolution ActionStart = BattleEngine->BeginNextLockedAction();
		if (!ActionStart.WasAccepted())
		{
			FailBattleRuntime(TEXT("The locked Run action could not begin."));
			return;
		}
		const TOptional<FBattleLockedAction> CurrentAction = BattleEngine->GetCurrentLockedAction();
		if (!CurrentAction.IsSet() || CurrentAction->Decision.GetActionKind() != EBattleActionKind::Run)
		{
			FailBattleRuntime(TEXT("The locked queue did not place Run first."));
			return;
		}
		const FBattleResolution RunResult = BattleEngine->ExecuteCurrentWildAction();
		if (!RunResult.WasAccepted())
		{
			FailBattleRuntime(TEXT("The current Run action was rejected."));
			return;
		}
		const FBattleSnapshot FinalSnapshot = BattleEngine->GetSnapshot();
		if (FinalSnapshot.GetOutcome() == EBattleOutcome::Escape)
		{
			ResetPresentedRequest();
			if (!TryPresentTerminalState(FinalSnapshot, Error))
			{
				FailBattleRuntime(Error);
			}
			return;
		}
		ResetPresentedRequest();
		if (!TryContinueFightTurnAfterFeedback(Error))
		{
			FailBattleRuntime(Error.IsEmpty()
				? TEXT("The Battle turn could not continue after a failed Run.")
				: Error);
		}
		return;
	}
	FailBattleRuntime(TEXT("The Battle HUD requested an unsupported command."));
}

void ABattleGameMode::HandleBattleMoveSelectionRequested(
	const FBattleMoveSelectionIntent& Intent)
{
	if (bBattleRuntimeFailed || bBattleTurnInProgress)
	{
		return;
	}

	ABattlePlayerController* PlayerController = BattlePlayerController.Get();
	FBattleSnapshot Snapshot;
	FBattleDecisionRequest Request;
	FString Error;
	if (!PlayerController
		|| !TryGetCurrentPresentationContext(Snapshot, Request, Error))
	{
		FailBattleRuntime(Error.IsEmpty()
			? TEXT("The current player move request is unavailable.")
			: Error);
		return;
	}

	if (!IsSamePresentedRequest(
			Request, PlayerController->GetBattleHUDPresentationGeneration())
		|| !AreBattleDecisionRequestsExactlyEqual(Intent.Request, Request))
	{
		ResetPresentedRequest();
		if (!RefreshBattleHUDPresentation(true))
		{
			FailBattleRuntime(
				TEXT("A stale player move intent could not refresh the current request."));
		}
		return;
	}

	TGuardValue<bool> TurnGuard(bBattleTurnInProgress, true);
	FBattleSelectionError SelectionError;
	if (!TryResolveRequestedTurn(Intent, SelectionError, Error))
	{
		if (SelectionError.IsSet())
		{
			FailBattleRuntime(SelectionError);
		}
		else
		{
			FailBattleRuntime(Error);
		}
	}
}

void ABattleGameMode::HandleBattleMoveSelectionCanceled()
{
	// The HUD owns the local return to Command Selection. No Battle call occurs.
}

void ABattleGameMode::HandleBattleMoveSelectionError(
	const FBattleSelectionError& Error)
{
	if (!bBattleRuntimeFailed && Error.IsSet())
	{
		FailBattleRuntime(Error);
	}
}

bool ABattleGameMode::TryResolveRequestedTurn(
	const FBattleMoveSelectionIntent& Intent,
	FBattleSelectionError& OutSelectionError,
	FString& OutError)
{
	OutSelectionError.Reset();
	OutError.Reset();
	ABattlePlayerController* PlayerController = BattlePlayerController.Get();
	if (!BattleEngine || !PlayerController
		|| !PlayerController->IsBattleHUDAvailable()
		|| BoundBattleHUD.Get() != PlayerController->GetBattleHUDWidget())
	{
		OutError = TEXT("The Battle runtime or bound HUD is unavailable for a move selection.");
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
		OutSelectionError.Code = EBattleSelectionErrorCode::ContradictoryMoveData;
		OutSelectionError.MoveId = Intent.MoveId;
		OutSelectionError.RequestStateVersion = Intent.Request.GetStateVersion();
		OutSelectionError.Diagnostic =
			TEXT("The selected move intent is stale or does not match the presented request.");
		return false;
	}
	if (!TrySubmitPlayerAndOpponentDecisions(
		Intent, Request, OutSelectionError, OutError))
	{
		return false;
	}

	ResetPresentedRequest();
	if (bSelfVsSelfDebugBattle)
	{
		if (!TryPresentNextSelfVsSelfDecision(OutError)) return false;
		if (BattleEngine->GetSnapshot().GetPhase() == EBattlePhase::Selecting)
		{
			return true;
		}
	}
	return TryContinueFightTurnAfterFeedback(OutError);
}

bool ABattleGameMode::TrySubmitPlayerAndOpponentDecisions(
	const FBattleMoveSelectionIntent& Intent,
	const FBattleDecisionRequest& CurrentRequest,
	FBattleSelectionError& OutSelectionError,
	FString& OutError)
{
	OutSelectionError.Reset();
	OutError.Reset();
	if (!BattleEngine)
	{
		OutError = TEXT("The Battle engine is unavailable for move submission.");
		return false;
	}
	if (!Intent.IsValid()
		|| !CurrentRequest.IsValid()
		|| !AreBattleDecisionRequestsExactlyEqual(
			Intent.Request, CurrentRequest))
	{
		OutSelectionError.Code = EBattleSelectionErrorCode::ContradictoryMoveData;
		OutSelectionError.MoveId = Intent.MoveId;
		OutSelectionError.RequestStateVersion = Intent.Request.GetStateVersion();
		OutSelectionError.Diagnostic =
			TEXT("The selected move intent is stale or does not match the current request.");
		return false;
	}

	FBattleRejection IntentRejection;
	if (!CurrentRequest.Allows(Intent.Decision, IntentRejection))
	{
		OutSelectionError.Code = EBattleSelectionErrorCode::ContradictoryMoveData;
		OutSelectionError.MoveId = Intent.MoveId;
		OutSelectionError.RejectionReason = IntentRejection.Reason;
		OutSelectionError.RequestStateVersion = Intent.Request.GetStateVersion();
		OutSelectionError.Diagnostic =
			TEXT("The current request rejected the selector's prevalidated decision.");
		return false;
	}
	const FBattleResolution PlayerSubmission =
		BattleEngine->SubmitDecision(Intent.Decision);
	if (!PlayerSubmission.WasAccepted())
	{
		OutSelectionError.Code = EBattleSelectionErrorCode::ContradictoryMoveData;
		OutSelectionError.MoveId = Intent.MoveId;
		OutSelectionError.RejectionReason = PlayerSubmission.GetRejection().Reason;
		OutSelectionError.RequestStateVersion = Intent.Request.GetStateVersion();
		OutSelectionError.Diagnostic =
			TEXT("BattleEngine rejected a decision that matched the current request.");
		return false;
	}
	UE_LOG(LogBattleGameModeFourMoveFlow, Log,
		TEXT("Accepted the selected player Fight move %s."),
		*Intent.MoveId.GetDefinitionId().GetName().ToString());
	if (bSelfVsSelfDebugBattle)
	{
		const EBattlePhase Phase = BattleEngine->GetSnapshot().GetPhase();
		if (Phase != EBattlePhase::Selecting && Phase != EBattlePhase::Locked)
		{
			OutError = TEXT("The SvS Fight selection left an unexpected phase.");
			return false;
		}
		return true;
	}

	const FBattleOpponentPolicyResult OpponentResult =
		BattleEngine->RunSingleOpponentStrategicPolicy();
	if (OpponentResult.GetStatus() == EBattleOpponentPolicyStatus::Failed)
	{
		OutSelectionError = OpponentResult.GetError().IsSet()
			? OpponentResult.GetError().GetValue()
			: FBattleSelectionError{
				EBattleSelectionErrorCode::OpponentPolicyInternalFailure};
		return false;
	}
	if (OpponentResult.GetStatus() != EBattleOpponentPolicyStatus::Accepted
		|| !OpponentResult.GetAcceptedResolution().IsSet()
		|| !OpponentResult.GetAcceptedResolution()->WasAccepted()
		|| !BattleEngine->GetPendingDecisionRequests().IsEmpty()
		|| BattleEngine->GetSnapshot().GetPhase() != EBattlePhase::Locked)
	{
		OutSelectionError.Code = EBattleSelectionErrorCode::OpponentPolicyInternalFailure;
		OutSelectionError.Diagnostic =
			TEXT("The opponent policy did not atomically lock the expected Single Battle turn.");
		return false;
	}
	return true;
}


bool ABattleGameMode::TryAdvanceLockedFightTurn(FString& OutError)
{
	OutError.Reset();
	if (!BattleEngine)
	{
		OutError = TEXT("The Battle engine is unavailable for turn advancement.");
		return false;
	}

	int32 StepCount = 0;
	while (BattleEngine->GetSnapshot().GetPhase() == EBattlePhase::Locked
		|| BattleEngine->GetSnapshot().GetPhase() == EBattlePhase::Resolving)
	{
		if (StepCount++ >= BattleGameModePrivate::MaxLockedActionSteps)
		{
			OutError = TEXT("The Battle turn exceeded the guarded locked-action limit.");
			return false;
		}
		if (!BattleEngine->GetPendingDecisionRequests().IsEmpty())
		{
			OutError = TEXT("An unexpected decision request interrupted locked-action resolution.");
			return false;
		}

		const FBattleResolution ActionStart = BattleEngine->BeginNextLockedAction();
		if (!ActionStart.WasAccepted())
		{
			OutError = FString::Printf(
				TEXT("BeginNextLockedAction was rejected (reason %d)."),
				static_cast<int32>(ActionStart.GetRejection().Reason));
			return false;
		}
		const TOptional<FBattleLockedAction> CurrentAction =
			BattleEngine->GetCurrentLockedAction();
		if (!CurrentAction.IsSet())
		{
			continue;
		}
		if (CurrentAction->Decision.GetActionKind() == EBattleActionKind::Switch)
		{
			return TryExecuteCurrentVoluntarySwitch(OutError);
		}
		if (CurrentAction->Decision.GetActionKind() == EBattleActionKind::Bag)
		{
			return TryPresentCurrentBagAction(OutError);
		}
		if (CurrentAction->Decision.GetActionKind() != EBattleActionKind::Fight)
		{
			OutError = TEXT("The playable Fight turn contained a non-Fight locked action.");
			return false;
		}
		const FBattleSnapshot BeforeSnapshot =
			BattleEngine->GetSnapshotForObserver(LocalTrainerId);
		if (!BeforeSnapshot.IsValid())
		{
			OutError = TEXT("The Battle engine returned an invalid pre-action snapshot.");
			return false;
		}
		TArray<FBattleEvent> ActionEvents;
		auto AppendEvents = [&ActionEvents](const FBattleResolution& Resolution)
		{
			ActionEvents.Append(Resolution.GetEvents().GetData(), Resolution.GetEvents().Num());
		};
		auto PresentCanceledAction = [&]()
		{
			const bool bHasPublicCancellation = ActionEvents.ContainsByPredicate(
				[&CurrentAction](const FBattleEvent& Event)
				{
					return Event.GetActionId() == CurrentAction->ActionId
						&& Event.GetType() == EBattleEventType::ActionCanceled
						&& Event.GetVisibility().Level == EBattleVisibilityLevel::Public
						&& Event.GetSource().BattlerId == CurrentAction->Decision.GetActingBattlerId();
				});
			if (!bHasPublicCancellation)
			{
				OutError = TEXT("The Fight action ended without a matching public cancellation fact.");
				return false;
			}
			const FBattleSnapshot AfterSnapshot = BattleEngine->GetSnapshotForObserver(LocalTrainerId);
			return TryPresentFightActionFeedback(CurrentAction.GetValue(), BeforeSnapshot,
				AfterSnapshot, ActionEvents, OutError);
		};

		const FBattleResolution MoveCommit =
			BattleEngine->CommitCurrentMoveAfterPreMoveGates();
		if (!MoveCommit.WasAccepted())
		{
			OutError = FString::Printf(
				TEXT("CommitCurrentMoveAfterPreMoveGates was rejected (reason %d)."),
				static_cast<int32>(MoveCommit.GetRejection().Reason));
			return false;
		}
		AppendEvents(MoveCommit);
		if (!BattleEngine->GetCurrentLockedAction().IsSet())
		{
			return PresentCanceledAction();
		}

		const FBattleResolution TargetResolution =
			BattleEngine->ResolveCurrentMoveTargets();
		if (!TargetResolution.WasAccepted())
		{
			OutError = FString::Printf(
				TEXT("ResolveCurrentMoveTargets was rejected (reason %d)."),
				static_cast<int32>(TargetResolution.GetRejection().Reason));
			return false;
		}
		AppendEvents(TargetResolution);
		if (!BattleEngine->GetCurrentLockedAction().IsSet())
		{
			return PresentCanceledAction();
		}

		const FBattleResolution EffectResolution =
			BattleEngine->ExecuteCurrentMoveEffects();
		if (!EffectResolution.WasAccepted())
		{
			OutError = FString::Printf(
				TEXT("ExecuteCurrentMoveEffects was rejected (reason %d)."),
				static_cast<int32>(EffectResolution.GetRejection().Reason));
			return false;
		}
		AppendEvents(EffectResolution);
		const FBattleSnapshot AfterSnapshot =
			BattleEngine->GetSnapshotForObserver(LocalTrainerId);
		if (!AfterSnapshot.IsValid()
			|| !TryPresentFightActionFeedback(
				CurrentAction.GetValue(),
				BeforeSnapshot,
				AfterSnapshot,
				ActionEvents,
				OutError))
		{
			if (OutError.IsEmpty())
			{
				OutError = TEXT("The resolved Fight action could not present feedback.");
			}
			return false;
		}
		return true;
	}

	const EBattlePhase BoundaryPhase = BattleEngine->GetSnapshot().GetPhase();
	if (BoundaryPhase == EBattlePhase::Terminal)
	{
		return true;
	}
	if (BoundaryPhase == EBattlePhase::MandatoryReplacement)
	{
		return TryHandleMandatoryReplacement(OutError);
	}
	if (BoundaryPhase != EBattlePhase::EndOfTurn)
	{
		OutError = TEXT("The locked actions reached neither an end-turn nor terminal boundary.");
		return false;
	}
	const FBattleSnapshot BeforeEndTurnSnapshot =
		BattleEngine->GetSnapshotForObserver(LocalTrainerId);
	if (!BeforeEndTurnSnapshot.IsValid())
	{
		OutError = TEXT("The Battle engine returned an invalid pre-end-turn observer snapshot.");
		return false;
	}
	const FBattleResolution EndTurnResolution = BattleEngine->ResolveEndTurn();
	if (!EndTurnResolution.WasAccepted())
	{
		OutError = FString::Printf(
			TEXT("ResolveEndTurn was rejected (reason %d)."),
			static_cast<int32>(EndTurnResolution.GetRejection().Reason));
		return false;
	}
	const FBattleSnapshot AfterEndTurnSnapshot =
		BattleEngine->GetSnapshotForObserver(LocalTrainerId);
	if (!AfterEndTurnSnapshot.IsValid())
	{
		OutError = TEXT("The Battle engine returned an invalid post-end-turn observer snapshot.");
		return false;
	}
	bool bPresentedEndTurnFeedback = false;
	if (!TryPresentEndTurnSpecialEffectFeedback(
			BeforeEndTurnSnapshot,
			AfterEndTurnSnapshot,
			EndTurnResolution.GetEvents(),
			bPresentedEndTurnFeedback,
			OutError))
	{
		return false;
	}
	if (bPresentedEndTurnFeedback)
	{
		return true;
	}
	if (BattleEngine->GetSnapshot().GetPhase() == EBattlePhase::MandatoryReplacement)
	{
		return TryHandleMandatoryReplacement(OutError);
	}
	return true;
}

bool ABattleGameMode::TryPresentPostTurnState(FString& OutError)
{
	OutError.Reset();
	if (!BattleEngine || !LocalTrainerId.IsValid())
	{
		OutError = TEXT("The Battle runtime is unavailable after turn resolution.");
		return false;
	}

	const FBattleSnapshot Snapshot =
		BattleEngine->GetSnapshotForObserver(LocalTrainerId);
	if (!Snapshot.IsValid())
	{
		OutError = TEXT("The Battle engine returned an invalid post-turn snapshot.");
		return false;
	}
	if (Snapshot.GetOutcome() == EBattleOutcome::InProgress)
	{
		if (Snapshot.GetPhase() != EBattlePhase::Selecting)
		{
			OutError = TEXT("An active Battle did not return to command selection.");
			return false;
		}
		ResetPresentedRequest();
		if (!RefreshBattleHUDPresentation())
		{
			OutError = TEXT("The next Battle command request could not be presented.");
			return false;
		}
		UE_LOG(LogBattleGameModeFourMoveFlow, Log,
			TEXT("Completed one Battle turn and presented the next Fight request."));
		return true;
	}

	if (Snapshot.GetPhase() != EBattlePhase::Terminal)
	{
		OutError = TEXT("A completed Battle outcome was published outside Terminal phase.");
		return false;
	}
	return TryPresentTerminalState(Snapshot, OutError);
}

bool ABattleGameMode::TryPresentTerminalState(
	const FBattleSnapshot& Snapshot,
	FString& OutError)
{
	OutError.Reset();
	if (!DisplayedPlayerBattlerId.IsValid()
		|| !DisplayedOpponentBattlerId.IsValid())
	{
		OutError = TEXT("The terminal presentation has no remembered displayed battlers.");
		return false;
	}
	ABattlePlayerController* PlayerController = BattlePlayerController.Get();
	UBattleHUDWidget* HUD = PlayerController
		? PlayerController->GetBattleHUDWidget()
		: nullptr;
	if (!PlayerController || !PlayerController->IsBattleHUDAvailable()
		|| !IsValid(HUD) || !HUD->IsPresentationVisible())
	{
		OutError = TEXT("The Battle HUD is unavailable for the terminal presentation.");
		return false;
	}
	FBattleHUDDisplayState LastDisplayState;
	if (!HUD->TryGetLastValidatedDisplayState(LastDisplayState))
	{
		OutError = TEXT("The Battle HUD has no validated state to preserve at terminal outcome.");
		return false;
	}

	const FBattleObservedBattler* PlayerBattler =
		Snapshot.FindObservedBattler(DisplayedPlayerBattlerId);
	const FBattleObservedBattler* OpponentBattler =
		Snapshot.FindObservedBattler(DisplayedOpponentBattlerId);
	FBattleSnapshot CompleteSnapshot;
	if (!PlayerBattler || !OpponentBattler)
	{
		// Observer projections omit removed opponents. Read only the already-displayed
		// battlers' final health from the matching complete public snapshot.
		CompleteSnapshot = BattleEngine->GetSnapshot();
		if (!CompleteSnapshot.IsValid()
			|| CompleteSnapshot.GetStateVersion() != Snapshot.GetStateVersion()
			|| CompleteSnapshot.GetBattleId() != Snapshot.GetBattleId())
		{
			OutError = TEXT("The terminal Battle state is unavailable for displayed health.");
			return false;
		}
		PlayerBattler = PlayerBattler
			? PlayerBattler
			: CompleteSnapshot.FindObservedBattler(DisplayedPlayerBattlerId);
		OpponentBattler = OpponentBattler
			? OpponentBattler
			: CompleteSnapshot.FindObservedBattler(DisplayedOpponentBattlerId);
	}
	if (!PlayerBattler || !OpponentBattler
		|| PlayerBattler->MaxHP <= 0 || OpponentBattler->MaxHP <= 0
		|| PlayerBattler->CurrentHP < 0
		|| PlayerBattler->CurrentHP > PlayerBattler->MaxHP
		|| OpponentBattler->CurrentHP < 0
		|| OpponentBattler->CurrentHP > OpponentBattler->MaxHP
		|| PlayerBattler->bFainted != (PlayerBattler->CurrentHP == 0)
		|| OpponentBattler->bFainted != (OpponentBattler->CurrentHP == 0))
	{
		OutError = TEXT("The terminal Battle state has invalid displayed battler health.");
		return false;
	}
	if (!HUD->InitializeHealthPanels(
		LastDisplayState.Player.PokemonName,
		PlayerBattler->CurrentHP,
		PlayerBattler->MaxHP,
		LastDisplayState.Opponent.PokemonName,
		OpponentBattler->CurrentHP,
		OpponentBattler->MaxHP,
		PlayerBattler->Level,
		OpponentBattler->Level))
	{
		OutError = TEXT("The Battle HUD rejected authoritative terminal health.");
		return false;
	}

	FText ResultText;
	if (Snapshot.GetOutcome() == EBattleOutcome::Victory)
	{
		ResultText = NSLOCTEXT("BattleGameMode", "PlayerVictory", "You won.");
	}
	else if (Snapshot.GetOutcome() == EBattleOutcome::Defeat)
	{
		ResultText = NSLOCTEXT("BattleGameMode", "PlayerDefeat", "You lost.");
	}
	else if (Snapshot.GetOutcome() == EBattleOutcome::Escape)
	{
		ResultText = NSLOCTEXT("BattleGameMode", "PlayerEscape", "You escaped.");
	}
	else
	{
		OutError = FString::Printf(
			TEXT("The playable prototype reached unsupported terminal outcome %d."),
			static_cast<int32>(Snapshot.GetOutcome()));
		return false;
	}
	const bool bOfferDebugReturn =
		BattleDebugReturnTravelOption::ShouldOfferReturn(
			Snapshot.GetOutcome(), OptionsString);
	if (!HUD->PresentBattleStatusText(ResultText))
	{
		OutError = TEXT("The Battle HUD rejected the terminal result text.");
		return false;
	}

	bDebugBattleReturnReady = bOfferDebugReturn;
	ResetPresentedRequest();
	UE_LOG(LogBattleGameModeFourMoveFlow, Log,
		TEXT("Completed the playable Battle with outcome %d."),
		static_cast<int32>(Snapshot.GetOutcome()));
	return true;
}

void ABattleGameMode::FailBattleRuntime(const FString& Error)
{
	CancelPokemonTransition();
	bBattleRuntimeFailed = true;
	ResetPresentedRequest();
	ReportPendingDebugStartupFailure(Error);
	UE_LOG(LogBattleGameModeFourMoveFlow, Error,
		TEXT("Battle runtime advancement stopped: %s"), *Error);

	ABattlePlayerController* PlayerController = BattlePlayerController.Get();
	if (!PlayerController)
	{
		return;
	}
	PlayerController->DisableBattleHUDInputPreservingPresentation();
	if (UBattleHUDWidget* HUD = PlayerController->GetBattleHUDWidget();
		IsValid(HUD) && HUD->IsPresentationVisible()
		&& !HUD->PresentBattleStatusText(
			NSLOCTEXT("BattleGameMode", "BattleError", "Battle error.")))
	{
		UE_LOG(LogBattleGameModeFourMoveFlow, Error,
			TEXT("The Battle HUD could not present the runtime failure text."));
	}
}

void ABattleGameMode::FailBattleRuntime(
	const FBattleSelectionError& Error)
{
	CancelPokemonTransition();
	bBattleRuntimeFailed = true;
	ResetPresentedRequest();
	ReportPendingDebugStartupFailure(Error.Diagnostic);
	UE_LOG(LogBattleGameModeFourMoveFlow, Error,
		TEXT("Battle Step 1 advancement stopped: %s"),
		*Error.Diagnostic);

	ABattlePlayerController* PlayerController = BattlePlayerController.Get();
	if (!PlayerController)
	{
		return;
	}
	PlayerController->DisableBattleHUDInputPreservingPresentation();
	if (UBattleHUDWidget* HUD = PlayerController->GetBattleHUDWidget();
		IsValid(HUD) && HUD->IsPresentationVisible()
		&& !HUD->PresentSelectionError(Error))
	{
		UE_LOG(LogBattleGameModeFourMoveFlow, Error,
			TEXT("The Battle HUD could not present the typed Step 1 failure."));
	}
}

bool ABattleGameMode::TryFindCurrentInputActionRequest(
	const FBattleSnapshot& Snapshot,
	const FBattleDecisionRequest*& OutRequest,
	FString& OutError) const
{
	OutRequest = nullptr;
	const FTrainerId InputTrainerId = GetCurrentInputTrainerId();
	for (const FBattleDecisionRequest& Request : Snapshot.GetPendingDecisionRequests())
	{
		if (Request.GetRequestKind() != EBattleDecisionRequestKind::Action
			|| Request.GetDecisionOwnerTrainerId() != InputTrainerId)
		{
			continue;
		}
		if (OutRequest != nullptr)
		{
			OutError = TEXT("The input trainer has multiple pending action requests.");
			return false;
		}
		OutRequest = &Request;
	}
	if (OutRequest == nullptr)
	{
		OutError = TEXT("The input trainer has no pending action request.");
		return false;
	}
	return true;
}

bool ABattleGameMode::TryGetCurrentPresentationContext(
	FBattleSnapshot& OutSnapshot,
	FBattleDecisionRequest& OutRequest,
	FString& OutError) const
{
	OutSnapshot = FBattleSnapshot();
	OutRequest = FBattleDecisionRequest();
	OutError.Reset();
	if (!BattleEngine || !LocalTrainerId.IsValid()
		|| !BattleDisplayNames.IsValid()
		|| !BattleMoveDisplays.IsValid())
	{
		OutError = TEXT("The Battle runtime presentation dependencies are invalid.");
		return false;
	}

	FBattleSnapshot Snapshot = BattleEngine->GetSnapshotForObserver(GetCurrentInputTrainerId());
	if (!Snapshot.IsValid()
		|| Snapshot.GetPhase() != EBattlePhase::Selecting
		|| Snapshot.GetOutcome() != EBattleOutcome::InProgress)
	{
		OutError = TEXT("The Battle runtime is not awaiting a local action selection.");
		return false;
	}

	const FBattleDecisionRequest* Request = nullptr;
	if (!TryFindCurrentInputActionRequest(Snapshot, Request, OutError))
	{
		return false;
	}
	OutRequest = *Request;
	OutSnapshot = MoveTemp(Snapshot);
	return true;
}

void ABattleGameMode::DisableInvalidPresentation(
	ABattlePlayerController& PlayerController)
{
	PlayerController.DisableBattleHUDInputPreservingPresentation();
	ResetPresentedRequest();
}

bool ABattleGameMode::RejectPresentationUpdate(
	ABattlePlayerController& PlayerController,
	const FString& Error)
{
	UE_LOG(LogBattleGameModeFourMoveFlow, Warning,
		TEXT("The Battle HUD update was rejected: %s"), *Error);
	DisableInvalidPresentation(PlayerController);
	return false;
}

bool ABattleGameMode::RejectPresentationUpdate(
	ABattlePlayerController& PlayerController,
	const FBattleSelectionError& Error)
{
	UE_LOG(LogBattleGameModeFourMoveFlow, Warning,
		TEXT("The Battle selector update was rejected: %s"),
		*Error.Diagnostic);
	DisableInvalidPresentation(PlayerController);
	if (UBattleHUDWidget* HUD = PlayerController.GetBattleHUDWidget();
		IsValid(HUD) && HUD->IsPresentationVisible())
	{
		(void)HUD->PresentSelectionError(Error);
	}
	return false;
}

bool ABattleGameMode::TryApplyHUDDisplayState(
	ABattlePlayerController& PlayerController,
	const FBattleSnapshot& Snapshot,
	const FBattleDecisionRequest& Request,
	const bool bActivateMoveSelector,
	FBattleSelectionError& OutSelectionError,
	FString& OutError)
{
	OutSelectionError.Reset();
	FBattlerId PlayerBattlerId;
	FBattlerId OpponentBattlerId;
	if (!TryResolveDisplayedBattlers(
		Snapshot,
		Request,
		PlayerBattlerId,
		OpponentBattlerId,
		OutError))
	{
		return false;
	}

	FBattleHUDDisplayState DisplayState;
	if (!FBattlePresentationAdapter::TryBuildHUDDisplayState(
		Snapshot, Request.GetActingSlotId(), *BattleDisplayNames,
		DisplayState, OutError))
	{
		return false;
	}
	if (Request.GetDecisionOwnerTrainerId() != LocalTrainerId)
	{
		Swap(DisplayState.Player, DisplayState.Opponent);
		Swap(DisplayState.PlayerStatStages, DisplayState.OpponentStatStages);
	}

	FBattleMoveSelectorProjection MoveProjection;
	if (!FBattlePresentationAdapter::TryBuildMoveSelectorProjection(
		Snapshot,
		Request,
		*BattleMoveDisplays,
		MoveProjection,
		OutSelectionError))
	{
		return false;
	}
	if (bInitialPokemonDeploymentComplete)
	{
		UWorld* World = GetWorld();
		if (PokemonFieldPresentation)
		{
			PokemonFieldPresentation->SetCatalog(
				BattleFieldSpriteCatalog.LoadSynchronous());
		}
		if (!World || !PokemonFieldPresentation
			|| !PokemonFieldPresentation->TryApplyInitialSprites(
				*World,
				Snapshot.FindObservedBattler(PlayerBattlerId)->SpeciesFormId,
				Snapshot.FindObservedBattler(OpponentBattlerId)->SpeciesFormId,
				OutError))
		{
			if (OutError.IsEmpty())
			{
				OutError = TEXT("The Battle field sprite presentation is unavailable.");
			}
			return false;
		}
	}

	if (!PlayerController.ApplyStep1BattleHUDDisplayState(
		DisplayState,
		MoveProjection,
		bActivateMoveSelector,
		OutSelectionError))
	{
		if (!OutSelectionError.IsSet())
		{
			OutError = TEXT("The Battle controller rejected a complete Step 1 HUD display state.");
		}
		return false;
	}
	DisplayedPlayerBattlerId = PlayerBattlerId;
	DisplayedOpponentBattlerId = OpponentBattlerId;
	if (!bInitialPokemonDeploymentComplete
		&& !bAwaitingInitialPokemonDeployment
		&& !TryStartInitialPokemonDeployment(
			Snapshot, PlayerBattlerId, OpponentBattlerId, OutError))
	{
		return false;
	}
	return true;
}

bool ABattleGameMode::TryResolveDisplayedBattlers(
	const FBattleSnapshot& Snapshot,
	const FBattleDecisionRequest& Request,
	FBattlerId& OutPlayerBattlerId,
	FBattlerId& OutOpponentBattlerId,
	FString& OutError) const
{
	OutPlayerBattlerId = FBattlerId();
	OutOpponentBattlerId = FBattlerId();
	OutError.Reset();
	if (Snapshot.GetFormat() != EBattleFormat::Single
		|| Request.GetDecisionOwnerTrainerId() != Snapshot.GetObserverTrainerId()
		|| !Request.GetActingBattlerId().IsValid()
		|| !Request.GetActingSlotId().IsValid())
	{
		OutError = TEXT("The playable HUD requires one valid local Single Battle request.");
		return false;
	}

	int32 PlayerSlotCount = 0;
	int32 OpponentSlotCount = 0;
	for (const FBattleObservedActiveSlot& Slot : Snapshot.GetObservedActiveSlots())
	{
		if (!Slot.bAvailable)
		{
			continue;
		}
		if (Slot.TrainerId == LocalTrainerId)
		{
			OutPlayerBattlerId = Slot.BattlerId;
			++PlayerSlotCount;
		}
		else
		{
			OutOpponentBattlerId = Slot.BattlerId;
			++OpponentSlotCount;
		}
	}
	if (PlayerSlotCount != 1 || OpponentSlotCount != 1
		|| !OutPlayerBattlerId.IsValid() || !OutOpponentBattlerId.IsValid())
	{
		OutError = TEXT("The playable HUD requires one active battler on each side.");
		return false;
	}
	return true;
}

FTrainerId ABattleGameMode::GetCurrentInputTrainerId() const
{
	if (bSelfVsSelfDebugBattle && BattleEngine)
	{
		const TArray<FBattleDecisionRequest> Requests = BattleEngine->GetPendingDecisionRequests();
		if (!Requests.IsEmpty() && Requests[0].GetDecisionOwnerTrainerId().IsValid())
		{
			return Requests[0].GetDecisionOwnerTrainerId();
		}
	}
	return LocalTrainerId;
}

bool ABattleGameMode::TryPresentNextSelfVsSelfDecision(FString& OutError)
{
	OutError.Reset();
	if (!bSelfVsSelfDebugBattle || !BattleEngine)
	{
		OutError = TEXT("No SvS Battle is active.");
		return false;
	}
	const EBattlePhase Phase = BattleEngine->GetSnapshot().GetPhase();
	if (Phase == EBattlePhase::Locked) return true;
	if (Phase != EBattlePhase::Selecting
		|| BattleEngine->GetPendingDecisionRequests().IsEmpty())
	{
		OutError = TEXT("The SvS Battle has no next action request.");
		return false;
	}
	ResetPresentedRequest();
	if (!RefreshBattleHUDPresentation())
	{
		OutError = TEXT("The second SvS command request could not be presented.");
		return false;
	}
	return true;
}

bool ABattleGameMode::RefreshBattleHUDPresentation()
{
	return RefreshBattleHUDPresentation(false);
}

bool ABattleGameMode::RefreshBattleHUDPresentation(
	const bool bRequireMoveSelector)
{
	ABattlePlayerController* PlayerController = BattlePlayerController.Get();
	if (PlayerController == nullptr || !PlayerController->IsBattleHUDAvailable())
	{
		return false;
	}

	FBattleSnapshot Snapshot;
	FBattleDecisionRequest Request;
	FString PresentationError;
	if (!TryGetCurrentPresentationContext(Snapshot, Request, PresentationError))
	{
		return RejectPresentationUpdate(*PlayerController, PresentationError);
	}

	const uint64 HUDGeneration =
		PlayerController->GetBattleHUDPresentationGeneration();
	if (HUDGeneration == 0)
	{
		return RejectPresentationUpdate(
			*PlayerController, TEXT("The available Battle HUD has no generation."));
	}
	if (IsSamePresentedRequest(Request, HUDGeneration))
	{
		return true;
	}

	const bool bRestoreMoveSelector = bRequireMoveSelector
		|| PlayerController->IsBattleMoveSelectorInputReady();
	FBattleSelectionError SelectionError;
	if (!TryApplyHUDDisplayState(
		*PlayerController,
		Snapshot,
		Request,
		bRestoreMoveSelector,
		SelectionError,
		PresentationError))
	{
		return SelectionError.IsSet()
			? RejectPresentationUpdate(*PlayerController, SelectionError)
			: RejectPresentationUpdate(*PlayerController, PresentationError);
	}
	if (bAwaitingInitialPokemonDeployment)
	{
		return true;
	}

	RememberPresentedRequest(Request, HUDGeneration);
	return true;
}

bool ABattleGameMode::RefreshCommandSelectionPresentation()
{
	return RefreshBattleHUDPresentation();
}

bool ABattleGameMode::IsSamePresentedRequest(
	const FBattleDecisionRequest& Request,
	const uint64 HUDGeneration) const
{
	return bHasPresentedRequest
		&& PresentedHUDGeneration == HUDGeneration
		&& PresentedStateVersion == Request.GetStateVersion()
		&& PresentedTrainerId == Request.GetDecisionOwnerTrainerId()
		&& PresentedBattlerId == Request.GetActingBattlerId()
		&& PresentedActiveSlotId == Request.GetActingSlotId();
}

void ABattleGameMode::RememberPresentedRequest(
	const FBattleDecisionRequest& Request,
	const uint64 HUDGeneration)
{
	bHasPresentedRequest = true;
	PresentedHUDGeneration = HUDGeneration;
	PresentedStateVersion = Request.GetStateVersion();
	PresentedTrainerId = Request.GetDecisionOwnerTrainerId();
	PresentedBattlerId = Request.GetActingBattlerId();
	PresentedActiveSlotId = Request.GetActingSlotId();
}

void ABattleGameMode::ResetPresentedRequest()
{
	bHasPresentedRequest = false;
	PresentedHUDGeneration = 0;
	PresentedStateVersion = 0;
	PresentedTrainerId = FTrainerId();
	PresentedBattlerId = FBattlerId();
	PresentedActiveSlotId = FActiveSlotId();
}
