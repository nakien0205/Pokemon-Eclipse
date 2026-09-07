#include "UI/BattleHUDWidget.h"

#include "UI/BattleSelectionErrorText.h"

namespace
{
	void SetHUDSelectionError(
		FBattleSelectionError& OutError,
		const TCHAR* Diagnostic)
	{
		OutError.Reset();
		OutError.Code = EBattleSelectionErrorCode::ContradictoryMoveData;
		OutError.Diagnostic = Diagnostic;
	}
}

void UBattleHUDWidget::DisableBattleInputPreservingPresentation()
{
	bCommandInputEnabled = false;
	if (MoveSelector)
	{
		MoveSelector->DeactivateSelector();
	}
}

bool UBattleHUDWidget::ApplyStep1HUDDisplayState(
	const FBattleHUDDisplayState& DisplayState,
	const FBattleMoveSelectorProjection& MoveProjection,
	const bool bActivateMoveSelector,
	FBattleSelectionError& OutError)
{
	OutError.Reset();
	if (!IsStructurallyReady())
	{
		SetHUDSelectionError(
			OutError,
			TEXT("Required Step 1 Battle HUD widget bindings are unavailable."));
		return RejectDisplayState(
			TEXT("Rejected a Step 1 HUD state because required widget bindings are unavailable."),
			true);
	}
	if (!DisplayState.IsValid())
	{
		SetHUDSelectionError(
			OutError,
			TEXT("The base Battle HUD display state is invalid."));
		return RejectDisplayState(
			TEXT("Rejected an invalid Step 1 base HUD state."),
			false);
	}
	if (!MoveSelector->CanApplyProjection(MoveProjection, OutError))
	{
		DisableBattleInputPreservingPresentation();
		return false;
	}

	DisableBattleInputPreservingPresentation();
	if (!MoveSelector->ApplyProjection(
		MoveProjection, bActivateMoveSelector, OutError))
	{
		return false;
	}
	if (!ApplyValidatedHUDChildren(DisplayState))
	{
		SetHUDSelectionError(
			OutError,
			TEXT("A structurally ready HUD rejected prevalidated Step 1 display state."));
		return RejectDisplayState(
			TEXT("A structurally ready HUD rejected prevalidated Step 1 display state."),
			false);
	}

	LastValidatedDisplayState = DisplayState;
	PresentedBattleStatusText = FText::GetEmpty();
	bHasValidatedDisplayState = true;
	bPresentationVisible = true;
	SetVisibility(ESlateVisibility::Visible);
	if (bActivateMoveSelector)
	{
		CommandUI->DeactivateCommandMenu();
		MoveSelector->SetVisibility(ESlateVisibility::Visible);
		bCommandInputEnabled = false;
	}
	else
	{
		MoveSelector->DeactivateSelector();
		MoveSelector->SetVisibility(ESlateVisibility::Collapsed);
		CommandUI->SetVisibility(ESlateVisibility::Visible);
		bCommandInputEnabled = true;
	}
	OutError.Reset();
	return true;
}

bool UBattleHUDWidget::ApplyMoveSelectorProjection(
	const FBattleMoveSelectorProjection& MoveProjection,
	const bool bActivateInput,
	FBattleSelectionError& OutError)
{
	OutError.Reset();
	if (!IsStructurallyReady() || !IsPresentationVisible())
	{
		SetHUDSelectionError(
			OutError,
			TEXT("The Battle HUD is unavailable for a selector projection."));
		DisableBattleInputPreservingPresentation();
		return false;
	}
	if (!MoveSelector->ApplyProjection(MoveProjection, bActivateInput, OutError))
	{
		DisableBattleInputPreservingPresentation();
		return false;
	}
	if (bActivateInput)
	{
		bCommandInputEnabled = false;
		CommandUI->DeactivateCommandMenu();
		MoveSelector->SetVisibility(ESlateVisibility::Visible);
	}
	else
	{
		MoveSelector->SetVisibility(ESlateVisibility::Collapsed);
	}
	return true;
}

bool UBattleHUDWidget::OpenMoveSelector()
{
	if (!IsPresentationVisible() || !MoveSelector)
	{
		DisableBattleInputPreservingPresentation();
		return false;
	}

	bCommandInputEnabled = false;
	CommandUI->DeactivateCommandMenu();
	MoveSelector->SetVisibility(ESlateVisibility::Visible);
	if (!MoveSelector->ActivateSelector())
	{
		DisableBattleInputPreservingPresentation();
		return false;
	}
	PresentedBattleStatusText = FText::GetEmpty();
	return true;
}

bool UBattleHUDWidget::NavigateMoveSelector(
	const FVector2D& CardinalDirection)
{
	if (!IsMoveSelectorActive()
		|| !MoveSelector->Navigate(CardinalDirection))
	{
		return false;
	}

	FText UnavailableText;
	const bool bHasUnavailableText =
		MoveSelector->TryGetCurrentUnavailableText(UnavailableText);
	if (bHasUnavailableText || !PresentedBattleStatusText.IsEmptyOrWhitespace())
	{
		PresentedBattleStatusText = bHasUnavailableText
			? UnavailableText
			: FText::GetEmpty();
		OnCommandBattleTextChanged.Broadcast(PresentedBattleStatusText);
	}
	return true;
}

bool UBattleHUDWidget::StartMoveSelectorConfirm()
{
	return IsMoveSelectorActive()
		&& MoveSelector->HandleConfirmStarted();
}

bool UBattleHUDWidget::CompleteMoveSelectorConfirm()
{
	return MoveSelector
		&& MoveSelector->HandleConfirmCompleted();
}

void UBattleHUDWidget::CancelMoveSelectorConfirm()
{
	if (MoveSelector)
	{
		MoveSelector->HandleConfirmCanceled();
	}
}

bool UBattleHUDWidget::CancelMoveSelector()
{
	return IsMoveSelectorActive()
		&& MoveSelector->HandleCancel();
}

bool UBattleHUDWidget::ToggleBattleInfo()
{
	return IsMoveSelectorActive()
		&& MoveSelector->ToggleBattleInfo();
}

bool UBattleHUDWidget::IsMoveSelectorActive() const
{
	return IsPresentationVisible()
		&& IsValid(MoveSelector)
		&& MoveSelector->GetVisibility() == ESlateVisibility::Visible
		&& MoveSelector->IsSelectorActive();
}

bool UBattleHUDWidget::PresentSelectionError(
	const FBattleSelectionError& Error)
{
	DisableBattleInputPreservingPresentation();
	FText ErrorText;
	if (!Error.IsSet() || !TryBuildBattleSelectionErrorText(Error, ErrorText))
	{
		return false;
	}
	PresentedBattleStatusText = ErrorText;
	OnCommandBattleTextChanged.Broadcast(PresentedBattleStatusText);
	return true;
}

void UBattleHUDWidget::BindMoveSelectorDelegates()
{
	if (!MoveSelector)
	{
		return;
	}
	MoveSelector->GetSelectionRequestedNativeDelegate().AddUObject(
		this,
		&UBattleHUDWidget::HandleMoveSelectionRequested);
	MoveSelector->GetSelectionCanceledNativeDelegate().AddUObject(
		this,
		&UBattleHUDWidget::HandleMoveSelectionCanceled);
	MoveSelector->GetSelectionErrorNativeDelegate().AddUObject(
		this,
		&UBattleHUDWidget::HandleMoveSelectionError);
	MoveSelector->OnUnavailableMoveAttempted.AddUniqueDynamic(
		this,
		&UBattleHUDWidget::HandleMoveUnavailableAttempted);
}

void UBattleHUDWidget::UnbindMoveSelectorDelegates()
{
	if (!MoveSelector)
	{
		return;
	}
	MoveSelector->GetSelectionRequestedNativeDelegate().RemoveAll(this);
	MoveSelector->GetSelectionCanceledNativeDelegate().RemoveAll(this);
	MoveSelector->GetSelectionErrorNativeDelegate().RemoveAll(this);
	MoveSelector->OnUnavailableMoveAttempted.RemoveDynamic(
		this,
		&UBattleHUDWidget::HandleMoveUnavailableAttempted);
}

void UBattleHUDWidget::HandleMoveSelectionRequested(
	const FBattleMoveSelectionIntent& Intent)
{
	if (!Intent.IsValid()
		|| !IsPresentationVisible()
		|| !MoveSelector
		|| MoveSelector->GetVisibility() != ESlateVisibility::Visible)
	{
		return;
	}
	DisableBattleInputPreservingPresentation();
	MoveSelectionRequestedNative.Broadcast(Intent);
}

void UBattleHUDWidget::HandleMoveSelectionCanceled()
{
	if (!bHasValidatedDisplayState || !IsPresentationVisible())
	{
		return;
	}
	MoveSelector->SetVisibility(ESlateVisibility::Collapsed);
	if (!CommandUI->ApplyDisplayState(LastValidatedDisplayState.Command))
	{
		DisableBattleInputPreservingPresentation();
		return;
	}
	PresentedBattleStatusText = FText::GetEmpty();
	bCommandInputEnabled = true;
	MoveSelectionCanceledNative.Broadcast();
}

void UBattleHUDWidget::HandleMoveSelectionError(
	const FBattleSelectionError& Error)
{
	(void)PresentSelectionError(Error);
	MoveSelectionErrorNative.Broadcast(Error);
}

void UBattleHUDWidget::HandleMoveUnavailableAttempted(
	const FText UnavailableReason)
{
	if (!IsMoveSelectorActive() || UnavailableReason.IsEmptyOrWhitespace())
	{
		return;
	}
	PresentedBattleStatusText = UnavailableReason;
	OnCommandBattleTextChanged.Broadcast(PresentedBattleStatusText);
}
