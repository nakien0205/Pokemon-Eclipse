#include "UI/BattlePokemonTargetPickerWidget.h"

#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"

#define LOCTEXT_NAMESPACE "BattlePokemonTargetPickerWidget"

namespace BattlePokemonTargetPickerWidgetPrivate
{
	FString MakeIconAssetName(const FName SpeciesFormId)
	{
		FString DefinitionName = SpeciesFormId.ToString();
		DefinitionName.RemoveFromStart(TEXT("Species."));
		FString Result;
		for (int32 Index = 0; Index < DefinitionName.Len(); ++Index)
		{
			const TCHAR Character = DefinitionName[Index];
			const bool bStartsNewWord = FChar::IsUpper(Character) && Index > 0
				&& (FChar::IsLower(DefinitionName[Index - 1])
					|| (Index + 1 < DefinitionName.Len()
						&& FChar::IsLower(DefinitionName[Index + 1])));
			if (bStartsNewWord)
			{
				Result.AppendChar(TEXT('-'));
			}
			Result.AppendChar(FChar::ToLower(Character));
		}
		return Result;
	}

	UTexture2D* ResolvePokemonIcon(const FName SpeciesFormId)
	{
		if (SpeciesFormId.IsNone())
		{
			return nullptr;
		}
		const FString AssetName = MakeIconAssetName(SpeciesFormId);
		const FString AssetPath = FString::Printf(
			TEXT("/Game/Art/PokemonIcon/%s.%s"), *AssetName, *AssetName);
		return LoadObject<UTexture2D>(nullptr, *AssetPath);
	}

	UTextBlock* FindOrCreateFaintedText(UUserWidget* Card, const UTextBlock* HPValue)
	{
		if (!Card)
		{
			return nullptr;
		}
		if (UTextBlock* FaintedText = Cast<UTextBlock>(Card->GetWidgetFromName(TEXT("Text_Fainted"))))
		{
			return FaintedText;
		}
		UCanvasPanel* CardRoot = Cast<UCanvasPanel>(Card->GetRootWidget());
		if (!CardRoot)
		{
			return nullptr;
		}
		UTextBlock* FaintedText = NewObject<UTextBlock>(Card, TEXT("Text_Fainted"));
		UCanvasPanelSlot* FaintedSlot = CardRoot->AddChildToCanvas(FaintedText);
		FaintedSlot->SetPosition(FVector2D(176.0f, 57.0f));
		FaintedSlot->SetSize(FVector2D(106.0f, 16.0f));
		FaintedSlot->SetZOrder(16);
		if (HPValue)
		{
			FaintedText->SetFont(HPValue->GetFont());
			FaintedText->SetColorAndOpacity(HPValue->GetColorAndOpacity());
		}
		return FaintedText;
	}
}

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
	CurrentSwitchProjection = FBattlePokemonSwitchProjection();
	MenuMode = EBattlePokemonMenuMode::BagTarget;
	FocusedTargetIndex = Projection.PartyTargets.IndexOfByPredicate(
		[&Projection](const FBattleBagPartyTargetDisplayState& Target)
		{
			return Target.NativeBattlerId
				== Projection.Request.GetActingBattlerId();
		});
	if (FocusedTargetIndex == INDEX_NONE)
	{
		DeactivateTargetPicker();
		return false;
	}
	bShowingRejection = false;
	bInputEnabled = true;
	RefreshVisuals();
	return true;
}

bool UBattlePokemonTargetPickerWidget::ApplySwitchProjection(
	const FBattlePokemonSwitchProjection& Projection)
{
	if (!Projection.IsValid())
	{
		DeactivateTargetPicker();
		return false;
	}
	CurrentProjection = FBattleBagProjection();
	CurrentItemIntent = FBattleBagItemSelectionIntent();
	CurrentSwitchProjection = Projection;
	MenuMode = Projection.Mode;
	FocusedTargetIndex = INDEX_NONE;
	for (int32 Index = 0; Index < Projection.Cards.Num(); ++Index)
	{
		const FBattlePokemonCardDisplayState& Card = Projection.Cards[Index];
		if ((MenuMode == EBattlePokemonMenuMode::VoluntarySwitch && Card.bActive)
			|| (MenuMode == EBattlePokemonMenuMode::MandatoryReplacement
				&& Card.bSelectable))
		{
			FocusedTargetIndex = Index;
			break;
		}
	}
	if (FocusedTargetIndex == INDEX_NONE)
	{
		DeactivateTargetPicker();
		return false;
	}
	bShowingRejection = false;
	bInputEnabled = true;
	RefreshVisuals();
	return true;
}

bool UBattlePokemonTargetPickerWidget::Navigate(const FVector2D& CardinalDirection)
{
	if (!bInputEnabled || CardinalDirection.IsNearlyZero())
	{
		return false;
	}
	int32 TargetIndex = FocusedTargetIndex;
	if (FMath::Abs(CardinalDirection.X) >= FMath::Abs(CardinalDirection.Y))
	{
		if (CardinalDirection.X > 0.0f && FocusedTargetIndex % 2 == 0)
		{
			TargetIndex = FocusedTargetIndex + 1;
		}
		else if (CardinalDirection.X < 0.0f && FocusedTargetIndex % 2 == 1)
		{
			TargetIndex = FocusedTargetIndex - 1;
		}
	}
	else if (CardinalDirection.Y > 0.0f)
	{
		TargetIndex = FocusedTargetIndex - 2;
	}
	else if (CardinalDirection.Y < 0.0f)
	{
		TargetIndex = FocusedTargetIndex + 2;
	}

	const bool bOccupied = MenuMode == EBattlePokemonMenuMode::BagTarget
		? CurrentProjection.PartyTargets.IsValidIndex(TargetIndex)
		: CurrentSwitchProjection.Cards.IsValidIndex(TargetIndex)
			&& CurrentSwitchProjection.Cards[TargetIndex].bOccupied;
	if (TargetIndex < 0 || TargetIndex >= FPartySlotId::PartySize || !bOccupied)
	{
		return true;
	}
	FocusedTargetIndex = TargetIndex;
	bShowingRejection = false;
	RefreshVisuals();
	return true;
}

bool UBattlePokemonTargetPickerWidget::ConfirmFocusedTarget()
{
	if (!bInputEnabled)
	{
		return false;
	}
	if (MenuMode == EBattlePokemonMenuMode::BagTarget)
	{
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
	if (!CurrentSwitchProjection.Cards.IsValidIndex(FocusedTargetIndex))
	{
		return false;
	}
	const FBattlePokemonCardDisplayState& Card =
		CurrentSwitchProjection.Cards[FocusedTargetIndex];
	if (!Card.bSelectable)
	{
		ShowRejection();
		return false;
	}
	FBattleDecision Decision;
	const FBattleDecisionRequest& Request = CurrentSwitchProjection.Request;
	const bool bCreated = MenuMode == EBattlePokemonMenuMode::VoluntarySwitch
		? FBattleDecision::TryCreateSwitch(
			Request.GetStateVersion(), Request.GetRequestKind(),
			Request.GetDecisionOwnerTrainerId(), Request.GetActingBattlerId(),
			Card.NativePartySlotId, Request.GetActingSlotId(), Decision)
		: FBattleDecision::TryCreateReplacement(
			Request.GetStateVersion(), Request.GetDecisionOwnerTrainerId(),
			Card.NativePartySlotId, Request.GetActingSlotId(), Decision);
	FBattlePokemonSwitchIntent Intent;
	Intent.Mode = MenuMode;
	Intent.Request = Request;
	Intent.Decision = Decision;
	Intent.PartySlotId = Card.NativePartySlotId;
	Intent.BattlerId = Card.NativeBattlerId;
	if (!bCreated || !Intent.IsValid())
	{
		return false;
	}
	SwitchRequestedNative.Broadcast(Intent);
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
	CurrentSwitchProjection = FBattlePokemonSwitchProjection();
	MenuMode = EBattlePokemonMenuMode::Inactive;
}

FName UBattlePokemonTargetPickerWidget::GetCardWidgetNameForVisualSlot(
	const int32 VisualSlotIndex)
{
	// The visual asset names its cards down the left column, then down the right.
	// Switching navigation and party order are row-major, so bind them explicitly.
	static const FName CardNames[FPartySlotId::PartySize] = {
		TEXT("PartyCard_01_Battle"), TEXT("PartyCard_04_Battle"),
		TEXT("PartyCard_02_Battle"), TEXT("PartyCard_05_Battle"),
		TEXT("PartyCard_03_Battle"), TEXT("PartyCard_06_Battle")};
	return VisualSlotIndex >= 0 && VisualSlotIndex < FPartySlotId::PartySize
		? CardNames[VisualSlotIndex] : NAME_None;
}

void UBattlePokemonTargetPickerWidget::RefreshBattleFocusOverlay()
{
	const bool bFocusedCardOccupied = MenuMode == EBattlePokemonMenuMode::BagTarget
		? CurrentProjection.PartyTargets.IsValidIndex(FocusedTargetIndex)
		: CurrentSwitchProjection.Cards.IsValidIndex(FocusedTargetIndex)
			&& CurrentSwitchProjection.Cards[FocusedTargetIndex].bOccupied;
	const ESlateVisibility FocusVisibility = bInputEnabled && bFocusedCardOccupied
		? ESlateVisibility::Visible : ESlateVisibility::Collapsed;
	FVector2D Translation = FVector2D::ZeroVector;
	if (FocusVisibility == ESlateVisibility::Visible)
	{
		UUserWidget* FirstCard = Cast<UUserWidget>(GetWidgetFromName(
			GetCardWidgetNameForVisualSlot(0)));
		UUserWidget* FocusedCard = Cast<UUserWidget>(GetWidgetFromName(
			GetCardWidgetNameForVisualSlot(FocusedTargetIndex)));
		const UCanvasPanelSlot* FirstSlot = FirstCard
			? Cast<UCanvasPanelSlot>(FirstCard->Slot) : nullptr;
		const UCanvasPanelSlot* FocusedSlot = FocusedCard
			? Cast<UCanvasPanelSlot>(FocusedCard->Slot) : nullptr;
		if (!FirstSlot || !FocusedSlot)
		{
			return;
		}
		Translation = FocusedSlot->GetPosition() - FirstSlot->GetPosition();
	}

	static const FName FocusOverlayNames[] = {
		TEXT("Text_Card01_FocusArrow"),
		TEXT("Border_Card01_FocusTop"),
		TEXT("Border_Card01_FocusBottom"),
		TEXT("Border_Card01_FocusLeft"),
		TEXT("Border_Card01_FocusRight")};
	for (const FName OverlayName : FocusOverlayNames)
	{
		if (UWidget* Overlay = GetWidgetFromName(OverlayName))
		{
			Overlay->SetVisibility(FocusVisibility);
			Overlay->SetRenderTranslation(Translation);
		}
	}
}

void UBattlePokemonTargetPickerWidget::RefreshVisuals()
{
	UTextBlock* Prompt = Cast<UTextBlock>(GetWidgetFromName(TEXT("Text_BattlePrompt")));
	if (Prompt)
	{
		Prompt->SetText(bShowingRejection
			? LOCTEXT("CannotSelectPokemon", "That Pokémon can't be selected.")
			: MenuMode == EBattlePokemonMenuMode::MandatoryReplacement
				? LOCTEXT("ChooseReplacement", "Choose a Pokémon to send out.")
				: LOCTEXT("ChooseTarget", "Choose a Pokémon."));
	}
	for (int32 Index = 0; Index < FPartySlotId::PartySize; ++Index)
	{
		UUserWidget* Card = Cast<UUserWidget>(GetWidgetFromName(
			GetCardWidgetNameForVisualSlot(Index)));
		if (!Card)
		{
			continue;
		}
		const FBattleBagPartyTargetDisplayState* BagTarget =
			MenuMode == EBattlePokemonMenuMode::BagTarget
			&& CurrentProjection.PartyTargets.IsValidIndex(Index)
				? &CurrentProjection.PartyTargets[Index] : nullptr;
		const FBattlePokemonCardDisplayState* SwitchCard =
			MenuMode != EBattlePokemonMenuMode::BagTarget
			&& CurrentSwitchProjection.Cards.IsValidIndex(Index)
			&& CurrentSwitchProjection.Cards[Index].bOccupied
				? &CurrentSwitchProjection.Cards[Index] : nullptr;
		const bool bOccupied = BagTarget != nullptr || SwitchCard != nullptr;
		const FText PokemonName = BagTarget ? BagTarget->PokemonName
			: SwitchCard ? SwitchCard->PokemonName : FText::GetEmpty();
		const FName PokemonSpriteId = BagTarget ? BagTarget->PokemonSpriteId
			: SwitchCard ? SwitchCard->PokemonSpriteId : NAME_None;
		const int32 LevelValue = BagTarget ? BagTarget->Level
			: SwitchCard ? SwitchCard->Level : 0;
		const int32 CurrentHP = BagTarget ? BagTarget->CurrentHP
			: SwitchCard ? SwitchCard->CurrentHP : 0;
		const int32 MaxHP = BagTarget ? BagTarget->MaxHP
			: SwitchCard ? SwitchCard->MaxHP : 0;
		const bool bHeldItem = BagTarget ? BagTarget->bHasHeldItem
			: SwitchCard ? SwitchCard->bHasHeldItem : false;
		const bool bFainted = SwitchCard ? SwitchCard->bFainted : CurrentHP == 0;
		const ESlateVisibility PartyContentVisibility = bOccupied
			? ESlateVisibility::Visible : ESlateVisibility::Collapsed;
		Card->SetRenderOpacity(bOccupied && bFainted ? 0.55f : 1.0f);
		if (UTextBlock* Name = Cast<UTextBlock>(Card->GetWidgetFromName(TEXT("Text_Name"))))
		{
			Name->SetText(PokemonName);
		}
		if (UTextBlock* Level = Cast<UTextBlock>(Card->GetWidgetFromName(TEXT("Text_Level"))))
		{
			Level->SetText(bOccupied
				? FText::Format(LOCTEXT("LevelFormat", "Lv. {0}"), LevelValue)
				: FText::GetEmpty());
		}
		if (UTextBlock* HP = Cast<UTextBlock>(Card->GetWidgetFromName(TEXT("Text_HPValue"))))
		{
			HP->SetVisibility(bOccupied && !bFainted
				? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
			HP->SetText(bOccupied && !bFainted
				? FText::Format(LOCTEXT("HPFormat", "{0}/{1}"), CurrentHP, MaxHP)
				: FText::GetEmpty());
			if (UTextBlock* FaintedText = BattlePokemonTargetPickerWidgetPrivate::FindOrCreateFaintedText(Card, HP))
			{
				FaintedText->SetVisibility(bOccupied && bFainted
					? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
				FaintedText->SetText(bOccupied && bFainted
					? LOCTEXT("Fainted", "Fainted") : FText::GetEmpty());
			}
		}
		if (UBorder* HPFrame = Cast<UBorder>(Card->GetWidgetFromName(TEXT("Border_HPFrame"))))
		{
			HPFrame->SetVisibility(PartyContentVisibility);
		}
		if (UProgressBar* HPBar = Cast<UProgressBar>(Card->GetWidgetFromName(TEXT("Progress_HP"))))
		{
			HPBar->SetVisibility(PartyContentVisibility);
			HPBar->SetPercent(MaxHP > 0 ? static_cast<float>(CurrentHP) / MaxHP : 0.0f);
		}
		if (UBorder* SpriteBay = Cast<UBorder>(Card->GetWidgetFromName(TEXT("Border_SpriteBay"))))
		{
			SpriteBay->SetVisibility(PartyContentVisibility);
			SpriteBay->SetBrushFromTexture(bOccupied
				? BattlePokemonTargetPickerWidgetPrivate::ResolvePokemonIcon(PokemonSpriteId)
				: nullptr);
		}
		if (UBorder* HeldItem = Cast<UBorder>(Card->GetWidgetFromName(TEXT("Border_HeldItemCylinder"))))
		{
			HeldItem->SetVisibility(bOccupied && bHeldItem
				? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		}
		const ESlateVisibility FocusVisibility = bInputEnabled && bOccupied
			&& Index == FocusedTargetIndex
			? ESlateVisibility::Visible : ESlateVisibility::Collapsed;
		if (UBorder* Focus = Cast<UBorder>(Card->GetWidgetFromName(TEXT("Border_FocusOutline"))))
		{
			Focus->SetVisibility(FocusVisibility);
		}
		if (UTextBlock* Arrow = Cast<UTextBlock>(Card->GetWidgetFromName(TEXT("Text_FocusArrow"))))
		{
			Arrow->SetVisibility(FocusVisibility);
		}
	}
	RefreshBattleFocusOverlay();
}

#undef LOCTEXT_NAMESPACE
