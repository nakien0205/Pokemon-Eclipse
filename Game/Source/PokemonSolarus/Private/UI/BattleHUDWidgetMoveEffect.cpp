#include "UI/BattleHUDWidget.h"

#include "Components/Widget.h"

void UBattleHUDWidget::SetBattleTextBoxHiddenForMoveEffect(const bool bHidden)
{
	if (bHidden == bBattleTextBoxHiddenForMoveEffect)
	{
		return;
	}
	bBattleTextBoxHiddenForMoveEffect = bHidden;
	if (!Border_BattleTextBox)
	{
		return;
	}
	if (bHidden)
	{
		// Hidden, not Collapsed: the text box shares a layout stack with the health panel.
		BattleTextBoxVisibilityBeforeMoveEffect = Border_BattleTextBox->GetVisibility();
		Border_BattleTextBox->SetVisibility(ESlateVisibility::Hidden);
		return;
	}
	// Restore only what this gate changed; keep any visibility authored meanwhile.
	if (Border_BattleTextBox->GetVisibility() == ESlateVisibility::Hidden)
	{
		Border_BattleTextBox->SetVisibility(BattleTextBoxVisibilityBeforeMoveEffect);
	}
}
