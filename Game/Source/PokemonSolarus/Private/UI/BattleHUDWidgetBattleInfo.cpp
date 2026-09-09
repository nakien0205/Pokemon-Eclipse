#include "UI/BattleHUDWidget.h"

#include "Components/TextBlock.h"

#define LOCTEXT_NAMESPACE "BattleHUDWidgetBattleInfo"

namespace BattleHUDWidgetBattleInfoPrivate
{
	constexpr int32 PlayerVisibleTargetIndex = 0;
	constexpr int32 OpponentVisibleTargetIndex = 1;
	const FLinearColor InactiveArrowOutline = FLinearColor::Black;
	const FLinearColor ActiveArrowOutline(1.0f, 0.0f, 0.0f, 1.0f);
}

bool UBattleHUDWidget::OpenBattleInfo()
{
	if (bBattleInfoOpen
		|| !IsCommandMenuActive()
		|| !CommandUI->TryGetFocusedCommand(BattleInfoRestoreFocus))
	{
		return false;
	}

	BattleInfoVisibleTargetIndex = BattleHUDWidgetBattleInfoPrivate::PlayerVisibleTargetIndex;
	RefreshBattleInfoProjection();
	SetBattleInfoArrowOutline(INDEX_NONE);
	CommandUI->SetIsEnabled(false);
	bCommandInputEnabled = false;
	bBattleInfoOpen = true;
	SetBattleInfoModalVisible(true);
	return true;
}

bool UBattleHUDWidget::CloseBattleInfo()
{
	if (!bBattleInfoOpen)
	{
		return false;
	}

	SetBattleInfoModalVisible(false);
	bBattleInfoOpen = false;
	BattleInfoVisibleTargetIndex = BattleHUDWidgetBattleInfoPrivate::PlayerVisibleTargetIndex;
	SetBattleInfoArrowOutline(INDEX_NONE);
	if (CommandUI)
	{
		CommandUI->SetIsEnabled(true);
	}
	bCommandInputEnabled = IsPresentationVisible()
		&& CommandUI
		&& CommandUI->IsCommandMenuActive();
	return bCommandInputEnabled;
}

bool UBattleHUDWidget::NavigateBattleInfo(const FVector2D& CardinalDirection)
{
	if (!bBattleInfoOpen
		|| FMath::IsNearlyZero(CardinalDirection.X)
		|| !FMath::IsNearlyZero(CardinalDirection.Y))
	{
		return false;
	}

	const int32 VisibleTargetCount = GetBattleInfoVisibleTargetCount();
	if (VisibleTargetCount != 2)
	{
		return false;
	}

	BattleInfoVisibleTargetIndex = BattleInfoVisibleTargetIndex
		== BattleHUDWidgetBattleInfoPrivate::PlayerVisibleTargetIndex
		? BattleHUDWidgetBattleInfoPrivate::OpponentVisibleTargetIndex
		: BattleHUDWidgetBattleInfoPrivate::PlayerVisibleTargetIndex;
	RefreshBattleInfoProjection();
	SetBattleInfoArrowOutline(CardinalDirection.X < 0.0f ? 0 : 1);
	return true;
}

bool UBattleHUDWidget::IsBattleInfoOpen() const
{
	return bBattleInfoOpen
		&& IsPresentationVisible()
		&& Canvas_BattleInfoModal
		&& Canvas_BattleInfoModal->GetVisibility() == ESlateVisibility::Visible;
}

void UBattleHUDWidget::RefreshBattleInfoProjection()
{
	if (!bHasValidatedDisplayState
		|| !Text_SelectedPokemonName
		|| !Text_SelectedPokemonHealth)
	{
		return;
	}

	const FBattleHUDHealthDisplayState& SelectedPokemon =
		BattleInfoVisibleTargetIndex
		== BattleHUDWidgetBattleInfoPrivate::OpponentVisibleTargetIndex
		? LastValidatedDisplayState.Opponent
		: LastValidatedDisplayState.Player;
	Text_SelectedPokemonName->SetText(SelectedPokemon.PokemonName);
	FFormatNamedArguments HealthArguments;
	HealthArguments.Add(TEXT("CurrentHP"), SelectedPokemon.CurrentHP);
	HealthArguments.Add(TEXT("MaxHP"), SelectedPokemon.MaxHP);
	Text_SelectedPokemonHealth->SetText(FText::Format(
		LOCTEXT("HealthFormat", "{CurrentHP}/{MaxHP}"),
		HealthArguments));
}

void UBattleHUDWidget::SetBattleInfoArrowOutline(const int32 PressedArrowIndex)
{
	const auto ApplyOutline = [PressedArrowIndex](
		UTextBlock* Arrow,
		const int32 ArrowIndex)
	{
		if (!Arrow)
		{
			return;
		}

		FSlateFontInfo Font = Arrow->GetFont();
		Font.OutlineSettings.OutlineColor = PressedArrowIndex == ArrowIndex
			? BattleHUDWidgetBattleInfoPrivate::ActiveArrowOutline
			: BattleHUDWidgetBattleInfoPrivate::InactiveArrowOutline;
		Arrow->SetFont(Font);
	};

	ApplyOutline(Text_BattleInfoLeftArrow, 0);
	ApplyOutline(Text_BattleInfoRightArrow, 1);
}

void UBattleHUDWidget::ClearBattleInfoSession()
{
	SetBattleInfoModalVisible(false);
	bBattleInfoOpen = false;
	BattleInfoVisibleTargetIndex = BattleHUDWidgetBattleInfoPrivate::PlayerVisibleTargetIndex;
	SetBattleInfoArrowOutline(INDEX_NONE);
	if (CommandUI)
	{
		CommandUI->SetIsEnabled(true);
	}
}

int32 UBattleHUDWidget::GetBattleInfoVisibleTargetCount() const
{
	// The local target list is intentionally bounded to the two active Single Battle battlers.
	return 2;
}

#undef LOCTEXT_NAMESPACE
