#include "UI/BattleBagWidget.h"

#include "BattlePokemonIconResolver.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"

namespace BattleBagWidgetPrivate
{
	constexpr int32 ItemRowCapacity = 7;

	EBattleBagDisplayCategory CategoryFromIndex(const int32 Index)
	{
		return static_cast<EBattleBagDisplayCategory>(Index);
	}

	UUserWidget* FindUserWidget(UUserWidget& Owner, const FName Name)
	{
		return Cast<UUserWidget>(Owner.GetWidgetFromName(Name));
	}

	void SetButtonBrushTexture(UButton& Button, UTexture2D* Texture)
	{
		FButtonStyle Style = Button.GetStyle();
		FSlateBrush* Brushes[] = {
			&Style.Normal, &Style.Hovered, &Style.Pressed, &Style.Disabled};
		for (FSlateBrush* Brush : Brushes)
		{
			Brush->SetResourceObject(Texture);
			Brush->DrawAs = Texture
				? ESlateBrushDrawType::Image : ESlateBrushDrawType::NoDrawType;
		}
		Button.SetStyle(Style);
	}


}

bool UBattleBagWidget::ApplyProjection(const FBattleBagProjection& Projection)
{
	if (!Projection.IsValid())
	{
		DeactivateBag();
		return false;
	}
	CurrentProjection = Projection;
	CurrentItemIntent = FBattleBagItemSelectionIntent();
	FocusedCategoryIndex = 0;
	FocusedItemIndex = 0;
	FocusedTargetIndex = 0;
	bInputEnabled = true;
	bTargetSelectionActive = false;
	bShowingTargetRejection = false;
	RefreshVisuals();
	return true;
}

bool UBattleBagWidget::Navigate(const FVector2D& CardinalDirection)
{
	if (!bInputEnabled || CardinalDirection.IsNearlyZero())
	{
		return false;
	}
	if (bTargetSelectionActive)
	{
		if (FMath::Abs(CardinalDirection.Y) <= FMath::Abs(CardinalDirection.X))
		{
			return false;
		}
		const int32 Delta = CardinalDirection.Y > 0.0 ? -1 : 1;
		const int32 NewTargetIndex = FocusedTargetIndex + Delta;
		if (!CurrentProjection.PartyTargets.IsValidIndex(NewTargetIndex))
		{
			return true;
		}
		FocusedTargetIndex = NewTargetIndex;
		bShowingTargetRejection = false;
		RefreshVisuals();
		return true;
	}
	if (!FMath::IsNearlyZero(CardinalDirection.X))
	{
		const int32 Delta = CardinalDirection.X > 0.0 ? 1 : -1;
		const int32 NewCategory = FMath::Clamp(FocusedCategoryIndex + Delta, 0, 3);
		if (NewCategory == FocusedCategoryIndex)
		{
			return false;
		}
		FocusedCategoryIndex = NewCategory;
		FocusedItemIndex = 0;
		RefreshVisuals();
		return true;
	}

	const TArray<const FBattleBagItemDisplayState*> CategoryItems =
		GetFocusedCategoryItems();
	if (CategoryItems.IsEmpty())
	{
		return false;
	}
	const int32 Delta = CardinalDirection.Y > 0.0 ? -1 : 1;
	FocusedItemIndex =
		(FocusedItemIndex + Delta + CategoryItems.Num()) % CategoryItems.Num();
	RefreshVisuals();
	return true;
}

bool UBattleBagWidget::ConfirmFocusedSelection()
{
	if (!bInputEnabled)
	{
		return false;
	}
	if (bShowingTargetRejection)
	{
		bShowingTargetRejection = false;
		RefreshVisuals();
		return true;
	}
	if (!bTargetSelectionActive)
	{
		const FBattleBagItemDisplayState* Item = FindFocusedItem();
		if (!Item)
		{
			return false;
		}
		CurrentItemIntent.Request = CurrentProjection.Request;
		CurrentItemIntent.ItemId = Item->NativeItemId;
		if (!CurrentItemIntent.IsValid()
			|| CurrentProjection.PartyTargets.IsEmpty())
		{
			CurrentItemIntent = FBattleBagItemSelectionIntent();
			return false;
		}
		FocusedTargetIndex = 0;
		bTargetSelectionActive = true;
		RefreshVisuals();
		return true;
	}
	if (!CurrentProjection.PartyTargets.IsValidIndex(FocusedTargetIndex))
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

bool UBattleBagWidget::HandleCancel()
{
	if (!bInputEnabled)
	{
		return false;
	}
	if (bShowingTargetRejection)
	{
		bShowingTargetRejection = false;
		RefreshVisuals();
		return true;
	}
	if (!bTargetSelectionActive)
	{
		return false;
	}
	bTargetSelectionActive = false;
	FocusedTargetIndex = 0;
	CurrentItemIntent = FBattleBagItemSelectionIntent();
	RefreshVisuals();
	return true;
}

bool UBattleBagWidget::ShowTargetRejection()
{
	if (!bInputEnabled || !bTargetSelectionActive)
	{
		return false;
	}
	bShowingTargetRejection = true;
	RefreshVisuals();
	return true;
}

void UBattleBagWidget::DeactivateBag()
{
	bInputEnabled = false;
	bTargetSelectionActive = false;
	bShowingTargetRejection = false;
	CurrentProjection = FBattleBagProjection();
	CurrentItemIntent = FBattleBagItemSelectionIntent();
	FocusedCategoryIndex = 0;
	FocusedItemIndex = 0;
	FocusedTargetIndex = 0;
	if (ItemSelectionArrow)
	{
		ItemSelectionArrow->SetVisibility(ESlateVisibility::Collapsed);
	}
}

TArray<const FBattleBagItemDisplayState*>
	UBattleBagWidget::GetFocusedCategoryItems() const
{
	TArray<const FBattleBagItemDisplayState*> CategoryItems;
	for (const FBattleBagItemDisplayState& Item : CurrentProjection.Items)
	{
		if (Item.Category == BattleBagWidgetPrivate::CategoryFromIndex(
			FocusedCategoryIndex))
		{
			CategoryItems.Add(&Item);
		}
	}
	return CategoryItems;
}

const FBattleBagItemDisplayState* UBattleBagWidget::FindFocusedItem() const
{
	const TArray<const FBattleBagItemDisplayState*> CategoryItems =
		GetFocusedCategoryItems();
	return CategoryItems.IsValidIndex(FocusedItemIndex)
		? CategoryItems[FocusedItemIndex] : nullptr;
}

FName UBattleBagWidget::GetItemRowWidgetName(const int32 VisualRowIndex)
{
	static const FName RowNames[BattleBagWidgetPrivate::ItemRowCapacity] = {
		TEXT("BagItemRow_01"), TEXT("BagItemRow_02"),
		TEXT("BagItemRow_03"), TEXT("BagItemRow_04"),
		TEXT("BagItemRow_05"), TEXT("BagItemRow_06"),
		TEXT("BagItemRow_07")};
	return VisualRowIndex >= 0
		&& VisualRowIndex < BattleBagWidgetPrivate::ItemRowCapacity
		? RowNames[VisualRowIndex] : NAME_None;
}

FName UBattleBagWidget::GetPartyCardWidgetName(const int32 VisualSlotIndex)
{
	static const FName CardNames[FPartySlotId::PartySize] = {
		TEXT("BagPartyCard_01"), TEXT("BagPartyCard_02"),
		TEXT("BagPartyCard_03"), TEXT("BagPartyCard_04"),
		TEXT("BagPartyCard_05"), TEXT("BagPartyCard_06")};
	return VisualSlotIndex >= 0 && VisualSlotIndex < FPartySlotId::PartySize
		? CardNames[VisualSlotIndex] : NAME_None;
}

void UBattleBagWidget::SetButtonText(
	UUserWidget& Owner,
	const FName ButtonName,
	const FText& Text)
{
	UButton* Button = Cast<UButton>(Owner.GetWidgetFromName(ButtonName));
	if (!Button)
	{
		return;
	}
	UTextBlock* TextBlock = Cast<UTextBlock>(Button->GetContent());
	if (!TextBlock)
	{
		return;
	}
	TextBlock->SetText(Text);
}

void UBattleBagWidget::RefreshPartyCards()
{
	for (int32 Index = 0; Index < FPartySlotId::PartySize; ++Index)
	{
		UUserWidget* Card = BattleBagWidgetPrivate::FindUserWidget(
			*this, GetPartyCardWidgetName(Index));
		if (!Card)
		{
			continue;
		}
		const FBattleBagPartyTargetDisplayState* Target =
			CurrentProjection.PartyTargets.IsValidIndex(Index)
				? &CurrentProjection.PartyTargets[Index] : nullptr;
		const bool bOccupied = Target != nullptr;
		const bool bFainted = Target && Target->CurrentHP == 0;
		const bool bFocused = bTargetSelectionActive && bOccupied
			&& Index == FocusedTargetIndex;
		Card->SetRenderScale(bFocused
			? FocusedTargetScale
			: NormalTargetScale);
		Card->SetRenderOpacity(bOccupied && bFainted ? FaintedCardOpacity : NormalCardOpacity);

		UButton* Sprite = Cast<UButton>(Card->GetWidgetFromName(
			TEXT("Button_PokemonSpritePlaceholder")));
		if (Sprite)
		{
			Sprite->SetVisibility(bOccupied
				? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
			BattleBagWidgetPrivate::SetButtonBrushTexture(
				*Sprite,
				bOccupied ? BattlePokemonIconResolver::ResolvePokemonIcon(
					Target->PokemonSpriteId) : nullptr);
		}
		UTextBlock* Level = Cast<UTextBlock>(Card->GetWidgetFromName(
			TEXT("Text_Level")));
		if (Level)
		{
			Level->SetVisibility(bOccupied
				? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
			Level->SetText(bOccupied
				? FText::AsNumber(Target->Level) : FText::GetEmpty());
		}
		if (UWidget* LevelLabel = Card->GetWidgetFromName(TEXT("Text_LevelLabel")))
		{
			LevelLabel->SetVisibility(bOccupied
				? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
		if (UButton* HeldItem = Cast<UButton>(Card->GetWidgetFromName(
			TEXT("Button_HeldItemCylinderPlaceholder"))))
		{
			HeldItem->SetVisibility(bOccupied && Target->bHasHeldItem
				? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
		if (UButton* HealthButton = Cast<UButton>(Card->GetWidgetFromName(
			TEXT("Button_HealthBarPlaceholder"))))
		{
			HealthButton->SetVisibility(bOccupied
				? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
		UProgressBar* HealthProgress = Cast<UProgressBar>(
			Card->GetWidgetFromName(TEXT("Progress_HP")));
		UImage* FaintedImage = Cast<UImage>(
			Card->GetWidgetFromName(TEXT("Image_Fainted")));
		if (HealthProgress)
		{
			HealthProgress->SetVisibility(bOccupied && !bFainted
				? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
			HealthProgress->SetPercent(bOccupied && Target->MaxHP > 0
				? static_cast<float>(Target->CurrentHP) / Target->MaxHP : 0.0f);
		}
		if (FaintedImage)
		{
			FaintedImage->SetVisibility(bOccupied && bFainted
				? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
	}
}

void UBattleBagWidget::RefreshItemRows()
{
	const TArray<const FBattleBagItemDisplayState*> CategoryItems =
		GetFocusedCategoryItems();
	for (int32 Index = 0;
		Index < BattleBagWidgetPrivate::ItemRowCapacity; ++Index)
	{
		UUserWidget* Row = BattleBagWidgetPrivate::FindUserWidget(
			*this, GetItemRowWidgetName(Index));
		if (!Row)
		{
			continue;
		}
		const FBattleBagItemDisplayState* Item =
			CategoryItems.IsValidIndex(Index) ? CategoryItems[Index] : nullptr;
		Row->SetVisibility(ESlateVisibility::Visible);
		SetButtonText(*Row, TEXT("Button_ItemNamePlaceholder"),
			Item ? Item->DisplayName : FText::GetEmpty());
		SetButtonText(*Row, TEXT("Button_ItemQuantityPlaceholder"),
			Item ? FText::AsNumber(Item->Count) : FText::GetEmpty());
	}
}

void UBattleBagWidget::RefreshItemSelectionArrow()
{
	ItemSelectionArrow = nullptr;
	for (int32 Index = 0; Index < BattleBagWidgetPrivate::ItemRowCapacity; ++Index)
	{
		UUserWidget* Row = BattleBagWidgetPrivate::FindUserWidget(
			*this, GetItemRowWidgetName(Index));
		UImage* Arrow = Row ? Cast<UImage>(Row->GetWidgetFromName(
			TEXT("Image_ItemSelectionArrow"))) : nullptr;
		if (!Arrow)
		{
			continue;
		}
		const bool bFocused = bInputEnabled && !bTargetSelectionActive
			&& FindFocusedItem() && Index == FocusedItemIndex;
		Arrow->SetVisibility(bFocused
			? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (bFocused)
		{
			ItemSelectionArrow = Arrow;
		}
	}
}

void UBattleBagWidget::RefreshVisuals()
{
	const FBattleBagItemDisplayState* Item = FindFocusedItem();
	SetButtonText(*this, TEXT("Button_ItemDescriptionPlaceholder"),
		bShowingTargetRejection
			? TargetRejectionText
			: Item ? Item->Description : FText::GetEmpty());

	if (UImage* SelectedItemIcon = Cast<UImage>(
		GetWidgetFromName(TEXT("Image_SelectedItemIcon"))))
	{
		const TObjectPtr<UTexture2D>* Texture = Item
			? ItemIcons.Find(Item->ItemDefinitionId) : nullptr;
		SelectedItemIcon->SetBrushFromTexture(Texture ? Texture->Get() : nullptr, false);
		SelectedItemIcon->SetVisibility(Item
			? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	RefreshItemRows();
	RefreshItemSelectionArrow();
	RefreshPartyCards();
	OnBagPresentationUpdated(Item ? Item->ItemDefinitionId : NAME_None,
		bTargetSelectionActive, bTargetSelectionActive ? FocusedTargetIndex : INDEX_NONE);
}
