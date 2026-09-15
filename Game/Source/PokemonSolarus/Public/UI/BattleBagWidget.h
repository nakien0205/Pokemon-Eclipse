#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/BattleBagFlowState.h"
#include "BattleBagWidget.generated.h"

#if WITH_DEV_AUTOMATION_TESTS
class FBattleBagFlowWidgetTestFixture;
#endif

class UImage;
class UTexture2D;

DECLARE_MULTICAST_DELEGATE_OneParam(
	FBattleBagUseRequestedNative,
	const FBattleBagUseIntent&);

/** Functional state owner for the approved Battle Bag visual. */
UCLASS(BlueprintType, Blueprintable)
class POKEMONSOLARUS_API UBattleBagWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	[[nodiscard]] bool ApplyProjection(const FBattleBagProjection& Projection);
	[[nodiscard]] bool Navigate(const FVector2D& CardinalDirection);
	[[nodiscard]] bool ConfirmFocusedSelection();
	[[nodiscard]] bool HandleCancel();
	[[nodiscard]] bool ShowTargetRejection();
	void DeactivateBag();
	[[nodiscard]] bool IsBagInputActive() const { return bInputEnabled; }
	[[nodiscard]] bool IsTargetSelectionActive() const
	{
		return bTargetSelectionActive;
	}

	FBattleBagUseRequestedNative& GetUseRequestedNativeDelegate()
	{
		return UseRequestedNative;
	}

protected:
	/** Graph customization runs after native data binding so owner styling is not overwritten. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Bag|Presentation")
	void OnBagPresentationUpdated(FName SelectedItemId, bool bSelectingTarget,
		int32 FocusedPartyCardIndex);

	/** Presentation assets keyed by the projected ItemDefinitionId. Authored in WBP Class Defaults. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bag|Presentation")
	TMap<FName, TObjectPtr<UTexture2D>> ItemIcons;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bag|Presentation")
	FVector2D FocusedTargetScale = FVector2D(1.14f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bag|Presentation")
	FVector2D NormalTargetScale = FVector2D(1.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bag|Presentation",
		meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FaintedCardOpacity = 0.55f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bag|Presentation",
		meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float NormalCardOpacity = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bag|Presentation")
	FText TargetRejectionText = NSLOCTEXT("BattleBagWidget", "CannotUseItem",
		"You cannot use that item right now");

private:
#if WITH_DEV_AUTOMATION_TESTS
	friend class FBattleBagFlowWidgetTestFixture;
#endif

	void RefreshVisuals();
	void RefreshItemRows();
	void RefreshItemSelectionArrow();
	void RefreshPartyCards();
	[[nodiscard]] TArray<const FBattleBagItemDisplayState*>
		GetFocusedCategoryItems() const;
	[[nodiscard]] const FBattleBagItemDisplayState* FindFocusedItem() const;
	[[nodiscard]] static FName GetItemRowWidgetName(int32 VisualRowIndex);
	[[nodiscard]] static FName GetPartyCardWidgetName(int32 VisualSlotIndex);
	static void SetButtonText(UUserWidget& Owner, FName ButtonName, const FText& Text);

	FBattleBagProjection CurrentProjection;
	FBattleBagItemSelectionIntent CurrentItemIntent;
	int32 FocusedCategoryIndex = 0;
	int32 FocusedItemIndex = 0;
	int32 FocusedTargetIndex = 0;
	bool bInputEnabled = false;
	bool bTargetSelectionActive = false;
	bool bShowingTargetRejection = false;

	UPROPERTY(Transient)
	TObjectPtr<UImage> ItemSelectionArrow = nullptr;

	FBattleBagUseRequestedNative UseRequestedNative;
};
