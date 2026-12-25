#include "UI/BattleInfoWidget.h"

#include "Battle/BattleDataTableRows.h"
#include "BattlePokemonIconResolver.h"
#include "UI/BattlePokemonHealthPanel.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "Engine/DataTable.h"

#define LOCTEXT_NAMESPACE "BattleInfoWidget"

namespace BattleInfoWidgetPrivate
{
	constexpr int32 StatStageIndicatorCount = FBattleStatStages::MaximumStage;
	const FLinearColor InactiveArrowOutline = FLinearColor::Black;
	const FLinearColor ActiveArrowOutline(1.0f, 0.0f, 0.0f, 1.0f);

	UWidgetSwitcher* GetIndicator(const UWidget* Widget)
	{
		const UUserWidget* Indicator = Cast<UUserWidget>(Widget);
		return Indicator ? Cast<UWidgetSwitcher>(
			Indicator->GetWidgetFromName(TEXT("Switch_Indicator"))) : nullptr;
	}

	void ApplyTexture(UImage& Image, UTexture2D* Texture)
	{
		Image.SetBrushFromTexture(Texture, false);
		Image.SetVisibility(Texture ? ESlateVisibility::HitTestInvisible
			: ESlateVisibility::Hidden);
	}
}

bool UBattleInfoWidget::IsStructurallyReady() const
{
	return IsValid(HealthPanel_SelectedPokemon)
		&& HealthPanel_SelectedPokemon->IsStructurallyReady()
		&& IsValid(Image_SelectedPokemon)
		&& IsValid(Image_TypeBadge1)
		&& IsValid(Image_TypeBadge2)
		&& IsValid(Text_BattleInfoLeftArrow)
		&& IsValid(Text_BattleInfoRightArrow)
		&& IsStatStageRowStructurallyReady(Stat_Attack)
		&& IsStatStageRowStructurallyReady(Stat_Defense)
		&& IsStatStageRowStructurallyReady(Stat_SpAttack)
		&& IsStatStageRowStructurallyReady(Stat_SpDefense)
		&& IsStatStageRowStructurallyReady(Stat_Speed)
		&& IsStatStageRowStructurallyReady(Stat_Accuracy)
		&& IsStatStageRowStructurallyReady(Stat_Evasiveness);
}

bool UBattleInfoWidget::ApplyDisplayState(
	const FBattleInfoDisplayState& DisplayState)
{
	if (!IsStructurallyReady() || !DisplayState.IsValid())
	{
		return false;
	}

	if (!HealthPanel_SelectedPokemon->ApplyDisplayState(
		DisplayState.Pokemon.PokemonName, DisplayState.Pokemon.CurrentHP,
		DisplayState.Pokemon.MaxHP, DisplayState.bShowPokemonExactHP))
	{
		return false;
	}
	HealthPanel_SelectedPokemon->SetPokemonLevel(DisplayState.Pokemon.Level);
	BattleInfoWidgetPrivate::ApplyTexture(*Image_SelectedPokemon,
		BattlePokemonIconResolver::ResolvePokemonIcon(DisplayState.Pokemon.SpeciesFormId));
	const FBattleSpeciesFormTableRow* Species = SpeciesDefinitions
		&& !DisplayState.Pokemon.SpeciesFormId.IsNone()
		? SpeciesDefinitions->FindRow<FBattleSpeciesFormTableRow>(
			DisplayState.Pokemon.SpeciesFormId, TEXT("BattleInfo"), false) : nullptr;
	const FBattleHUDHealthDisplayState& Pokemon = DisplayState.Pokemon;
	const FName PrimaryType = Pokemon.bCurrentTypesKnown
		? Pokemon.CurrentPrimaryType : Species ? Species->PrimaryType : NAME_None;
	const FName SecondaryType = Pokemon.bCurrentTypesKnown
		? Pokemon.CurrentSecondaryType : Species ? Species->SecondaryType : NAME_None;
	BattleInfoWidgetPrivate::ApplyTexture(
		*Image_TypeBadge1, TypeBadgeTextures.FindRef(PrimaryType).Get());
	BattleInfoWidgetPrivate::ApplyTexture(
		*Image_TypeBadge2, TypeBadgeTextures.FindRef(SecondaryType).Get());
	ApplyStatStage(Stat_Attack, DisplayState.StatStages.Attack);
	ApplyStatStage(Stat_Defense, DisplayState.StatStages.Defense);
	ApplyStatStage(Stat_SpAttack, DisplayState.StatStages.SpecialAttack);
	ApplyStatStage(Stat_SpDefense, DisplayState.StatStages.SpecialDefense);
	ApplyStatStage(Stat_Speed, DisplayState.StatStages.Speed);
	ApplyStatStage(Stat_Accuracy, DisplayState.StatStages.Accuracy);
	ApplyStatStage(Stat_Evasiveness, DisplayState.StatStages.Evasion);
	OnBattleInfoPresentationUpdated(DisplayState);
	return true;
}

void UBattleInfoWidget::SetNavigationArrowOutline(const int32 PressedArrowIndex)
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
			? BattleInfoWidgetPrivate::ActiveArrowOutline
			: BattleInfoWidgetPrivate::InactiveArrowOutline;
		Arrow->SetFont(Font);
	};

	ApplyOutline(Text_BattleInfoLeftArrow, 0);
	ApplyOutline(Text_BattleInfoRightArrow, 1);
}

bool UBattleInfoWidget::IsStatStageRowStructurallyReady(
	const UHorizontalBox* Row)
{
	if (!IsValid(Row)
		|| Row->GetChildrenCount()
		!= BattleInfoWidgetPrivate::StatStageIndicatorCount + 1)
	{
		return false;
	}

	for (int32 IndicatorIndex = 1;
		IndicatorIndex <= BattleInfoWidgetPrivate::StatStageIndicatorCount;
		++IndicatorIndex)
	{
		const UWidgetSwitcher* Indicator = BattleInfoWidgetPrivate::GetIndicator(
			Row->GetChildAt(IndicatorIndex));
		if (!Indicator || Indicator->GetChildrenCount() != 3
			|| !Cast<UTextBlock>(Indicator->GetChildAt(0))
			|| !Cast<UImage>(Indicator->GetChildAt(1))
			|| !Cast<UImage>(Indicator->GetChildAt(2)))
		{
			return false;
		}
	}
	return true;
}

void UBattleInfoWidget::ApplyStatStage(UHorizontalBox* Row, const int32 Stage)
{
	if (!IsStatStageRowStructurallyReady(Row))
	{
		return;
	}

	const int32 ActiveIndicatorCount = FMath::Abs(Stage);
	const int32 ActiveIndicator = Stage > 0 ? 1 : 2;
	for (int32 IndicatorIndex = 0;
		IndicatorIndex < BattleInfoWidgetPrivate::StatStageIndicatorCount;
		++IndicatorIndex)
	{
		UWidgetSwitcher* Indicator = BattleInfoWidgetPrivate::GetIndicator(
			Row->GetChildAt(IndicatorIndex + 1));
		Indicator->SetActiveWidgetIndex(IndicatorIndex < ActiveIndicatorCount
			? ActiveIndicator
			: 0);
	}
}

#undef LOCTEXT_NAMESPACE
