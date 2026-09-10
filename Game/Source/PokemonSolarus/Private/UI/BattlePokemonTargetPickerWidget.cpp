#include "UI/BattlePokemonTargetPickerWidget.h"

#include "Components/Border.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

#define LOCTEXT_NAMESPACE "BattlePokemonTargetPickerWidget"

bool UBattlePokemonTargetPickerWidget::ApplyTargetProjection(
	const FBattleBagProjection& Projection,
	const FBattleBagItemSelectionIntent& ItemIntent)
{
	if (!Projection.IsValid() || !ItemIntent.IsValid()
		|| !AreBattleDecisionRequestsExactlyEqual(Projection.Request, ItemIntent.Request))
	{
		DeactivateTargetPicker();
		return false;
	}
	CurrentProjection = Projection;
	CurrentItemIntent = ItemIntent;
	FocusedTargetIndex = 0;
	bShowingRejection = false;
	bInputEnabled = true;
	RefreshVisuals();
	return true;
}

bool UBattlePokemonTargetPickerWidget::Navigate(const FVector2D& CardinalDirection)
{
	// Step 3 exposes exactly one target; arrows intentionally preserve focus.
	return bInputEnabled && !CardinalDirection.IsNearlyZero();
}

bool UBattlePokemonTargetPickerWidget::ConfirmFocusedTarget()
{
	if (!bInputEnabled || !CurrentProjection.PartyTargets.IsValidIndex(FocusedTargetIndex))
	{
		return false;
	}
	const FBattleBagPartyTargetDisplayState& Target =
		CurrentProjection.PartyTargets[FocusedTargetIndex];
	FBattleBagUseIntent Intent;
	Intent.Request = CurrentProjection.Request;
	Intent.ItemId = CurrentItemIntent.ItemId;
	Intent.PartySlotId = Target.NativePartySlotId;
	Intent.TargetBattlerId = Target.NativeBattlerId;
	if (!Intent.IsValid())
	{
		return false;
	}
	UseRequestedNative.Broadcast(Intent);
	return true;
}

void UBattlePokemonTargetPickerWidget::ShowRejection()
{
	if (!bInputEnabled)
	{
		return;
	}
	bShowingRejection = true;
	RefreshVisuals();
}

void UBattlePokemonTargetPickerWidget::DeactivateTargetPicker()
{
	bInputEnabled = false;
	bShowingRejection = false;
	FocusedTargetIndex = 0;
	CurrentProjection = FBattleBagProjection();
	CurrentItemIntent = FBattleBagItemSelectionIntent();
}

void UBattlePokemonTargetPickerWidget::RefreshVisuals()
{
	UTextBlock* Prompt = Cast<UTextBlock>(GetWidgetFromName(TEXT("Text_BattlePrompt")));
	if (Prompt)
	{
		Prompt->SetText(bShowingRejection
			? LOCTEXT("CannotUseItem", "You cannot use that item right now")
			: LOCTEXT("ChooseTarget", "Choose a Pokémon."));
	}
	if (!CurrentProjection.PartyTargets.IsValidIndex(FocusedTargetIndex))
	{
		return;
	}
	UUserWidget* Card = Cast<UUserWidget>(GetWidgetFromName(TEXT("PartyCard_01_Battle")));
	if (!Card)
	{
		return;
	}
	const FBattleBagPartyTargetDisplayState& Target =
		CurrentProjection.PartyTargets[FocusedTargetIndex];
	if (UTextBlock* Name = Cast<UTextBlock>(Card->GetWidgetFromName(TEXT("Text_Name"))))
	{
		Name->SetText(Target.PokemonName);
	}
	if (UTextBlock* Level = Cast<UTextBlock>(Card->GetWidgetFromName(TEXT("Text_Level"))))
	{
		Level->SetText(FText::Format(LOCTEXT("LevelFormat", "Lv. {0}"), Target.Level));
	}
	if (UTextBlock* HP = Cast<UTextBlock>(Card->GetWidgetFromName(TEXT("Text_HPValue"))))
	{
		HP->SetText(FText::Format(LOCTEXT("HPFormat", "{0}/{1}"), Target.CurrentHP, Target.MaxHP));
	}
	if (UProgressBar* HPBar = Cast<UProgressBar>(Card->GetWidgetFromName(TEXT("Progress_HP"))))
	{
		HPBar->SetPercent(static_cast<float>(Target.CurrentHP) / Target.MaxHP);
	}
	if (UBorder* HeldItem = Cast<UBorder>(Card->GetWidgetFromName(TEXT("Border_HeldItemCylinder"))))
	{
		HeldItem->SetVisibility(Target.bHasHeldItem
			? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}

#undef LOCTEXT_NAMESPACE
