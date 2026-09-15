#include "UI/BattleHUDWidget.h"

#include "UI/BattleInfoWidget.h"

namespace BattleHUDWidgetBattleInfoPrivate
{
	constexpr int32 PlayerVisibleTargetIndex = 0;
	constexpr int32 OpponentVisibleTargetIndex = 1;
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
		&& BattleInfo
		&& BattleInfo->GetVisibility() == ESlateVisibility::Visible;
}

void UBattleHUDWidget::RefreshBattleInfoProjection()
{
	if (!bHasValidatedDisplayState
		|| !BattleInfo)
	{
		return;
	}

	const FBattleHUDHealthDisplayState& SelectedPokemon =
		BattleInfoVisibleTargetIndex
		== BattleHUDWidgetBattleInfoPrivate::OpponentVisibleTargetIndex
		? LastValidatedDisplayState.Opponent
		: LastValidatedDisplayState.Player;
	const FBattleInfoStatStagesDisplayState& SelectedStatStages =
		BattleInfoVisibleTargetIndex
		== BattleHUDWidgetBattleInfoPrivate::OpponentVisibleTargetIndex
		? LastValidatedDisplayState.OpponentStatStages
		: LastValidatedDisplayState.PlayerStatStages;
	FBattleInfoDisplayState DisplayState;
	DisplayState.Pokemon = SelectedPokemon;
	DisplayState.StatStages = SelectedStatStages;
	DisplayState.bShowPokemonExactHP = BattleInfoVisibleTargetIndex
		== BattleHUDWidgetBattleInfoPrivate::PlayerVisibleTargetIndex;
	if (!BattleInfo->ApplyDisplayState(DisplayState))
	{
		return;
	}
}

void UBattleHUDWidget::SetBattleInfoArrowOutline(const int32 PressedArrowIndex)
{
	if (BattleInfo)
	{
		BattleInfo->SetNavigationArrowOutline(PressedArrowIndex);
	}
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
