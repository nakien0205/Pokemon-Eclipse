#include "UI/BattleHUDWidget.h"

#include "Components/Widget.h"
#include "UI/BattleBagWidget.h"
#include "UI/BattlePokemonHealthPanel.h"
#include "UI/BattlePokemonTargetPickerWidget.h"

namespace BattleHUDCommandChildFlowsPrivate
{
	bool IsChildCommand(const EBattleUICommand Command)
	{
		return Command == EBattleUICommand::Bag
			|| Command == EBattleUICommand::Pokemon;
	}
}

bool UBattleHUDWidget::OpenCommandChildFlow(const EBattleUICommand RequestedCommand)
{
	if (!bNativeConstructed || !bHasValidatedDisplayState
		|| !bPresentationVisible || GetVisibility() != ESlateVisibility::Visible
		|| !bCommandInputEnabled || !CommandUI
		|| !IsValid(Canvas_BagOverlay) || !IsValid(Canvas_PokemonOverlay)
		|| !CommandUI->IsCommandMenuActive() || bBattleInfoOpen
		|| IsMoveSelectorActive()
		|| !BattleHUDCommandChildFlowsPrivate::IsChildCommand(RequestedCommand))
	{
		return false;
	}
	EBattleUICommand FocusedCommand;
	if (!CommandUI->TryGetFocusedCommand(FocusedCommand)
		|| FocusedCommand != RequestedCommand || OpenChildFlowCommand.IsSet())
	{
		return false;
	}

	if (Canvas_BagOverlay)
	{
		Canvas_BagOverlay->SetVisibility(RequestedCommand == EBattleUICommand::Bag
			? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (Canvas_PokemonOverlay)
	{
		Canvas_PokemonOverlay->SetVisibility(RequestedCommand == EBattleUICommand::Pokemon
			? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	CommandUI->SetVisibility(ESlateVisibility::Collapsed);
	bCommandInputEnabled = false;
	OpenChildFlowCommand = RequestedCommand;
	return true;
}

bool UBattleHUDWidget::OpenBattleBag(const FBattleBagProjection& Projection)
{
	if (!BagBattleSkeleton || !Projection.IsValid()
		|| !OpenCommandChildFlow(EBattleUICommand::Bag))
	{
		return false;
	}
	if (!BagBattleSkeleton->ApplyProjection(Projection))
	{
		CollapseCommandChildFlows();
		return false;
	}
	return true;
}

bool UBattleHUDWidget::OpenPokemonSwitch(
	const FBattlePokemonSwitchProjection& Projection)
{
	if (!PokemonTargetPicker || !Projection.IsValid())
	{
		return false;
	}
	if (Projection.Mode == EBattlePokemonMenuMode::VoluntarySwitch)
	{
		if (!OpenCommandChildFlow(EBattleUICommand::Pokemon))
		{
			return false;
		}
	}
	else if (Projection.Mode == EBattlePokemonMenuMode::MandatoryReplacement)
	{
		if (!bNativeConstructed || !bHasValidatedDisplayState
			|| !bPresentationVisible || GetVisibility() != ESlateVisibility::Visible
			|| !CommandUI || !IsValid(Canvas_BagOverlay)
			|| !IsValid(Canvas_PokemonOverlay) || OpenChildFlowCommand.IsSet()
			|| bBattleFeedbackAcknowledgementPending || bBattleInfoOpen
			|| IsMoveSelectorActive())
		{
			return false;
		}
		Canvas_BagOverlay->SetVisibility(ESlateVisibility::Collapsed);
		Canvas_PokemonOverlay->SetVisibility(ESlateVisibility::Visible);
		CommandUI->SetVisibility(ESlateVisibility::Collapsed);
		bCommandInputEnabled = false;
		OpenChildFlowCommand = EBattleUICommand::Pokemon;
	}
	else
	{
		return false;
	}
	if (!PokemonTargetPicker->ApplySwitchProjection(Projection))
	{
		CollapseCommandChildFlows();
		return false;
	}
	return true;
}

bool UBattleHUDWidget::NavigateCommandChildFlow(
	const FVector2D& CardinalDirection)
{
	if (!OpenChildFlowCommand.IsSet())
	{
		return false;
	}
	if (OpenChildFlowCommand.GetValue() == EBattleUICommand::Pokemon)
	{
		return PokemonTargetPicker
			&& PokemonTargetPicker->Navigate(CardinalDirection);
	}
	return BagBattleSkeleton
		&& BagBattleSkeleton->Navigate(CardinalDirection);
}

bool UBattleHUDWidget::ConfirmCommandChildFlow()
{
	if (!OpenChildFlowCommand.IsSet())
	{
		return false;
	}
	if (OpenChildFlowCommand.GetValue() == EBattleUICommand::Pokemon)
	{
		return PokemonTargetPicker
			&& PokemonTargetPicker->ConfirmFocusedTarget();
	}
	return BagBattleSkeleton
		&& BagBattleSkeleton->ConfirmFocusedSelection();
}

bool UBattleHUDWidget::CloseCommandChildFlow()
{
	if (!OpenChildFlowCommand.IsSet())
	{
		return false;
	}
	if (OpenChildFlowCommand.GetValue() == EBattleUICommand::Pokemon
		&& PokemonTargetPicker && PokemonTargetPicker->IsMandatoryReplacement())
	{
		return false;
	}
	if (OpenChildFlowCommand.GetValue() == EBattleUICommand::Bag
		&& BagBattleSkeleton && BagBattleSkeleton->HandleCancel())
	{
		return true;
	}

	CollapseCommandChildFlows();
	if (!bNativeConstructed || !bHasValidatedDisplayState || !bPresentationVisible
		|| GetVisibility() != ESlateVisibility::Visible
		|| !CommandUI || !CommandUI->IsCommandMenuActive())
	{
		bCommandInputEnabled = false;
		return true;
	}
	CommandUI->SetVisibility(ESlateVisibility::Visible);
	bCommandInputEnabled = true;
	return true;
}

bool UBattleHUDWidget::PresentBagTargetRejection()
{
	if (!OpenChildFlowCommand.IsSet()
		|| OpenChildFlowCommand.GetValue() != EBattleUICommand::Bag
		|| !BagBattleSkeleton)
	{
		return false;
	}
	return BagBattleSkeleton->ShowTargetRejection();
}

bool UBattleHUDWidget::PresentPokemonSwitchRejection()
{
	if (!OpenChildFlowCommand.IsSet()
		|| OpenChildFlowCommand.GetValue() != EBattleUICommand::Pokemon
		|| !PokemonTargetPicker)
	{
		return false;
	}
	PokemonTargetPicker->ShowRejection();
	return true;
}

bool UBattleHUDWidget::BeginBattleFeedback(const FText& FeedbackText)
{
	if (bBattleFeedbackAcknowledgementPending || bPokemonTransitionLineActive
		|| FeedbackText.IsEmptyOrWhitespace())
	{
		return false;
	}
	CollapseCommandChildFlows();
	if (!PresentBattleStatusText(FeedbackText))
	{
		return false;
	}
	bBattleFeedbackAcknowledgementPending = true;
	return true;
}

uint64 UBattleHUDWidget::BeginPokemonTransitionLine(const FText& TransitionText)
{
	if (bBattleFeedbackAcknowledgementPending || bPokemonTransitionLineActive
		|| TransitionText.IsEmptyOrWhitespace()
		|| PokemonTransitionLineSerial == MAX_uint64)
	{
		return 0;
	}
	CollapseCommandChildFlows();
	if (!PresentBattleStatusText(TransitionText))
	{
		return 0;
	}
	if (CommandUI)
	{
		CommandUI->SetVisibility(ESlateVisibility::Collapsed);
	}
	++PokemonTransitionLineSerial;
	bPokemonTransitionLineActive = true;
	bPokemonTransitionLineReadable = false;
	return PokemonTransitionLineSerial;
}

bool UBattleHUDWidget::NotifyPokemonTransitionLineReadable()
{
	return MarkPokemonTransitionLineReadable(PokemonTransitionLineSerial);
}

bool UBattleHUDWidget::ForceCompletePokemonTransitionLine(
	const uint64 LineSerial)
{
	if (!bPokemonTransitionLineActive || LineSerial == 0
		|| LineSerial != PokemonTransitionLineSerial
		|| PresentedBattleStatusText.IsEmptyOrWhitespace())
	{
		return false;
	}
	OnCommandBattleTextChanged.Broadcast(PresentedBattleStatusText);
	return MarkPokemonTransitionLineReadable(LineSerial);
}

bool UBattleHUDWidget::MarkPokemonTransitionLineReadable(
	const uint64 LineSerial)
{
	if (!bPokemonTransitionLineActive || LineSerial == 0
		|| LineSerial != PokemonTransitionLineSerial)
	{
		return false;
	}
	if (!bPokemonTransitionLineReadable)
	{
		bPokemonTransitionLineReadable = true;
		PokemonTransitionLineReadableNative.Broadcast(LineSerial);
	}
	return true;
}

void UBattleHUDWidget::EndPokemonTransitionLine(const uint64 LineSerial)
{
	if (!bPokemonTransitionLineActive || LineSerial == 0
		|| LineSerial != PokemonTransitionLineSerial)
	{
		return;
	}
	bPokemonTransitionLineActive = false;
	bPokemonTransitionLineReadable = false;
}

bool UBattleHUDWidget::RequestPokemonTransitionSkip()
{
	if (!bPokemonTransitionLineActive || !bPokemonTransitionLineReadable)
	{
		return false;
	}
	PokemonTransitionSkipRequestedNative.Broadcast(PokemonTransitionLineSerial);
	return true;
}

void UBattleHUDWidget::SetPokemonTransitionHealthPanelVisible(
	const EBattleSide Side,
	const bool bVisible)
{
	UBattlePokemonHealthPanel* Panel = Side == EBattleSide::Player
		? HealthPanel_Player : HealthPanel_Opponent;
	if (Panel)
	{
		Panel->SetVisibility(
			bVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}

bool UBattleHUDWidget::AcknowledgeBattleFeedback()
{
	if (!bBattleFeedbackAcknowledgementPending || bBattleFeedbackAcknowledgementLocked)
	{
		return false;
	}
	bBattleFeedbackAcknowledgementPending = false;
	FeedbackAcknowledgedNative.Broadcast();
	return true;
}

bool UBattleHUDWidget::IsCommandChildFlowOpen() const
{
	return OpenChildFlowCommand.IsSet();
}

bool UBattleHUDWidget::TryGetOpenCommandChildFlow(EBattleUICommand& OutCommand) const
{
	if (!OpenChildFlowCommand.IsSet())
	{
		return false;
	}
	OutCommand = OpenChildFlowCommand.GetValue();
	return true;
}

void UBattleHUDWidget::CollapseCommandChildFlows()
{
	if (BagBattleSkeleton)
	{
		BagBattleSkeleton->DeactivateBag();
	}
	if (PokemonTargetPicker)
	{
		PokemonTargetPicker->DeactivateTargetPicker();
	}
	if (Canvas_BagOverlay)
	{
		Canvas_BagOverlay->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (Canvas_PokemonOverlay)
	{
		Canvas_PokemonOverlay->SetVisibility(ESlateVisibility::Collapsed);
	}
	OpenChildFlowCommand.Reset();
}

void UBattleHUDWidget::BindBagFlowDelegates()
{
	if (BagBattleSkeleton)
	{
		BagBattleSkeleton->GetUseRequestedNativeDelegate().RemoveAll(this);
		BagBattleSkeleton->GetUseRequestedNativeDelegate().AddUObject(
			this, &UBattleHUDWidget::HandleBagUseRequested);
	}
	if (PokemonTargetPicker)
	{
		PokemonTargetPicker->GetSwitchRequestedNativeDelegate().RemoveAll(this);
		PokemonTargetPicker->GetSwitchRequestedNativeDelegate().AddUObject(
			this, &UBattleHUDWidget::HandlePokemonSwitchRequested);
	}
}

void UBattleHUDWidget::UnbindBagFlowDelegates()
{
	if (BagBattleSkeleton)
	{
		BagBattleSkeleton->GetUseRequestedNativeDelegate().RemoveAll(this);
	}
	if (PokemonTargetPicker)
	{
		PokemonTargetPicker->GetSwitchRequestedNativeDelegate().RemoveAll(this);
	}
}

void UBattleHUDWidget::HandleBagUseRequested(const FBattleBagUseIntent& Intent)
{
	if (OpenChildFlowCommand.IsSet()
		&& OpenChildFlowCommand.GetValue() == EBattleUICommand::Bag
		&& BagBattleSkeleton && BagBattleSkeleton->IsTargetSelectionActive()
		&& Intent.IsValid())
	{
		BagUseRequestedNative.Broadcast(Intent);
	}
}

void UBattleHUDWidget::HandlePokemonSwitchRequested(
	const FBattlePokemonSwitchIntent& Intent)
{
	if (OpenChildFlowCommand.IsSet()
		&& OpenChildFlowCommand.GetValue() == EBattleUICommand::Pokemon
		&& Intent.IsValid())
	{
		PokemonSwitchRequestedNative.Broadcast(Intent);
	}
}
