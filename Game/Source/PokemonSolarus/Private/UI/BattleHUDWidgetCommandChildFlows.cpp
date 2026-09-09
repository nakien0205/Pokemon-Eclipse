#include "UI/BattleHUDWidget.h"

#include "Components/Widget.h"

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

bool UBattleHUDWidget::CloseCommandChildFlow()
{
	if (!OpenChildFlowCommand.IsSet())
	{
		return false;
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
