#include "UI/BattleDebugSearchOptionWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"

void UBattleDebugSearchOptionWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (ensure(OptionButton && OptionLabel))
	{
		UnhighlightedTint = OptionButton->GetBackgroundColor();
		OptionButton->OnClicked.AddUniqueDynamic(this, &ThisClass::Choose);
	}
}

void UBattleDebugSearchOptionWidget::SetKeyboardHighlighted(const bool bHighlighted)
{
	if (OptionButton)
	{
		OptionButton->SetBackgroundColor(bHighlighted
			? KeyboardHighlightTint : UnhighlightedTint);
	}
}

void UBattleDebugSearchOptionWidget::SetOption(const FString& Label, const FName Id)
{
	OptionId = Id;
	if (OptionLabel)
	{
		OptionLabel->SetText(FText::FromString(Label));
	}
}

void UBattleDebugSearchOptionWidget::Choose()
{
	OnChosen.Broadcast(OptionId);
}
