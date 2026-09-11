#include "UI/BattleHUDWidget.h"

#include "Components/Widget.h"
#include "UI/BattleBagWidget.h"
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
	if (!BagBattleSkeleton || !PokemonTargetPicker || !Projection.IsValid()
		|| !OpenCommandChildFlow(EBattleUICommand::Bag))
	{
		return false;
	}
	ActiveBagProjection = Projection;
	bBagTargetPickerOpen = false;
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
	return bBagTargetPickerOpen
		? PokemonTargetPicker && PokemonTargetPicker->Navigate(CardinalDirection)
		: BagBattleSkeleton && BagBattleSkeleton->Navigate(CardinalDirection);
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
	return bBagTargetPickerOpen
		? PokemonTargetPicker && PokemonTargetPicker->ConfirmFocusedTarget()
		: BagBattleSkeleton && BagBattleSkeleton->ConfirmFocusedItem();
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
		&& bBagTargetPickerOpen)
	{
		if (PokemonTargetPicker)
		{
			PokemonTargetPicker->DeactivateTargetPicker();
		}
		if (Canvas_PokemonOverlay)
		{
			Canvas_PokemonOverlay->SetVisibility(ESlateVisibility::Collapsed);
		}
		if (Canvas_BagOverlay)
		{
			Canvas_BagOverlay->SetVisibility(ESlateVisibility::Visible);
		}
		bBagTargetPickerOpen = false;
		return BagBattleSkeleton
			&& BagBattleSkeleton->ApplyProjection(ActiveBagProjection);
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
	if (!bBagTargetPickerOpen || !PokemonTargetPicker)
	{
		return false;
	}
	PokemonTargetPicker->ShowRejection();
	return true;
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
	if (bBattleFeedbackAcknowledgementPending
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

bool UBattleHUDWidget::AcknowledgeBattleFeedback()
{
	if (!bBattleFeedbackAcknowledgementPending)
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
	ActiveBagProjection = FBattleBagProjection();
	bBagTargetPickerOpen = false;
}

void UBattleHUDWidget::BindBagFlowDelegates()
{
	if (BagBattleSkeleton)
	{
		BagBattleSkeleton->GetItemSelectedNativeDelegate().RemoveAll(this);
		BagBattleSkeleton->GetItemSelectedNativeDelegate().AddUObject(
			this, &UBattleHUDWidget::HandleBagItemSelected);
	}
	if (PokemonTargetPicker)
	{
		PokemonTargetPicker->GetUseRequestedNativeDelegate().RemoveAll(this);
		PokemonTargetPicker->GetUseRequestedNativeDelegate().AddUObject(
			this, &UBattleHUDWidget::HandleBagUseRequested);
		PokemonTargetPicker->GetSwitchRequestedNativeDelegate().RemoveAll(this);
		PokemonTargetPicker->GetSwitchRequestedNativeDelegate().AddUObject(
			this, &UBattleHUDWidget::HandlePokemonSwitchRequested);
	}
}

void UBattleHUDWidget::UnbindBagFlowDelegates()
{
	if (BagBattleSkeleton)
	{
		BagBattleSkeleton->GetItemSelectedNativeDelegate().RemoveAll(this);
	}
	if (PokemonTargetPicker)
	{
		PokemonTargetPicker->GetUseRequestedNativeDelegate().RemoveAll(this);
		PokemonTargetPicker->GetSwitchRequestedNativeDelegate().RemoveAll(this);
	}
}

void UBattleHUDWidget::HandleBagItemSelected(
	const FBattleBagItemSelectionIntent& Intent)
{
	if (!OpenChildFlowCommand.IsSet()
		|| OpenChildFlowCommand.GetValue() != EBattleUICommand::Bag
		|| bBagTargetPickerOpen || !PokemonTargetPicker
		|| !PokemonTargetPicker->ApplyTargetProjection(ActiveBagProjection, Intent))
	{
		return;
	}
	if (Canvas_BagOverlay)
	{
		Canvas_BagOverlay->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (Canvas_PokemonOverlay)
	{
		Canvas_PokemonOverlay->SetVisibility(ESlateVisibility::Visible);
	}
	bBagTargetPickerOpen = true;
}

void UBattleHUDWidget::HandleBagUseRequested(const FBattleBagUseIntent& Intent)
{
	if (bBagTargetPickerOpen && Intent.IsValid())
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
