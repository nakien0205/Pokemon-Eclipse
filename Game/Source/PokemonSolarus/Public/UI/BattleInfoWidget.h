#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/BattleHUDDisplayState.h"
#include "BattleInfoWidget.generated.h"

#if WITH_DEV_AUTOMATION_TESTS
class FBattleRuntimePresentationTestFixture;
#endif

class UHorizontalBox;
class UTextBlock;
class UBattlePokemonHealthPanel;
class UImage;
class UDataTable;
class UTexture2D;

/** Renders one selected active Pokemon's Battle Info projection. */
UCLASS(BlueprintType, Blueprintable)
class POKEMONSOLARUS_API UBattleInfoWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	[[nodiscard]] bool IsStructurallyReady() const;
	[[nodiscard]] bool ApplyDisplayState(const FBattleInfoDisplayState& DisplayState);
	void SetNavigationArrowOutline(int32 PressedArrowIndex);

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBattlePokemonHealthPanel> HealthPanel_SelectedPokemon = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_SelectedPokemon = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_TypeBadge1 = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_TypeBadge2 = nullptr;

	/** Authored species definitions supply the selected species' public typing. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|UI|Info")
	TObjectPtr<UDataTable> SpeciesDefinitions = nullptr;

	/** Owner-editable mapping to the supplied badge textures. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|UI|Info")
	TMap<FName, TObjectPtr<UTexture2D>> TypeBadgeTextures;

	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic, Category = "Battle|UI|Info")
	void OnBattleInfoPresentationUpdated(const FBattleInfoDisplayState& DisplayState);

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_BattleInfoLeftArrow = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_BattleInfoRightArrow = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UHorizontalBox> Stat_Attack = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UHorizontalBox> Stat_Defense = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UHorizontalBox> Stat_SpAttack = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UHorizontalBox> Stat_SpDefense = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UHorizontalBox> Stat_Speed = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UHorizontalBox> Stat_Accuracy = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UHorizontalBox> Stat_Evasiveness = nullptr;

private:
#if WITH_DEV_AUTOMATION_TESTS
	friend class FBattleRuntimePresentationTestFixture;
#endif

	[[nodiscard]] static bool IsStatStageRowStructurallyReady(
		const UHorizontalBox* Row);
	static void ApplyStatStage(UHorizontalBox* Row, int32 Stage);
};
