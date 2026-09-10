#include "UI/BattleBagWidget.h"

#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"

namespace BattleBagWidgetPrivate
{
	EBattleBagDisplayCategory CategoryFromIndex(const int32 Index)
	{
		return static_cast<EBattleBagDisplayCategory>(Index);
	}

	UUserWidget* FindUserWidget(UUserWidget& Owner, const FName Name)
	{
		return Cast<UUserWidget>(Owner.GetWidgetFromName(Name));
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
	FocusedCategoryIndex = 0;
	FocusedItemIndex = 0;
	bInputEnabled = true;
	RefreshVisuals();
	return true;
}

bool UBattleBagWidget::Navigate(const FVector2D& CardinalDirection)
{
	if (!bInputEnabled || CardinalDirection.IsNearlyZero())
	{
		return false;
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

	TArray<const FBattleBagItemDisplayState*> CategoryItems;
	for (const FBattleBagItemDisplayState& Item : CurrentProjection.Items)
	{
		if (Item.Category == BattleBagWidgetPrivate::CategoryFromIndex(FocusedCategoryIndex))
		{
			CategoryItems.Add(&Item);
		}
	}
	if (CategoryItems.IsEmpty())
	{
		return false;
	}
	const int32 Delta = CardinalDirection.Y > 0.0 ? -1 : 1;
	FocusedItemIndex = (FocusedItemIndex + Delta + CategoryItems.Num()) % CategoryItems.Num();
	RefreshVisuals();
	return true;
}

bool UBattleBagWidget::ConfirmFocusedItem()
{
	const FBattleBagItemDisplayState* Item = FindFocusedItem();
	if (!bInputEnabled || Item == nullptr)
	{
		return false;
	}
	FBattleBagItemSelectionIntent Intent;
	Intent.Request = CurrentProjection.Request;
	Intent.ItemId = Item->NativeItemId;
	if (!Intent.IsValid())
	{
		return false;
	}
	bInputEnabled = false;
	ItemSelectedNative.Broadcast(Intent);
	return true;
}

void UBattleBagWidget::DeactivateBag()
{
	bInputEnabled = false;
	CurrentProjection = FBattleBagProjection();
	FocusedCategoryIndex = 0;
	FocusedItemIndex = 0;
}

const FBattleBagItemDisplayState* UBattleBagWidget::FindFocusedItem() const
{
	int32 CategoryItemIndex = 0;
	for (const FBattleBagItemDisplayState& Item : CurrentProjection.Items)
	{
		if (Item.Category != BattleBagWidgetPrivate::CategoryFromIndex(FocusedCategoryIndex))
		{
			continue;
		}
		if (CategoryItemIndex++ == FocusedItemIndex)
		{
			return &Item;
		}
	}
	return nullptr;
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
		TextBlock = NewObject<UTextBlock>(Button);
		Button->SetContent(TextBlock);
	}
	TextBlock->SetText(Text);
}

void UBattleBagWidget::RefreshVisuals()
{
	const FBattleBagItemDisplayState* Item = FindFocusedItem();
	SetButtonText(*this, TEXT("Button_ItemDescriptionPlaceholder"),
		Item ? Item->Description : FText::GetEmpty());

	UUserWidget* FirstRow = BattleBagWidgetPrivate::FindUserWidget(*this, TEXT("BagItemRow_01"));
	if (FirstRow)
	{
		FirstRow->SetVisibility(Item ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		SetButtonText(*FirstRow, TEXT("Button_ItemNamePlaceholder"),
			Item ? Item->DisplayName : FText::GetEmpty());
		SetButtonText(*FirstRow, TEXT("Button_ItemQuantityPlaceholder"),
			Item ? FText::AsNumber(Item->Count) : FText::GetEmpty());
	}
}
