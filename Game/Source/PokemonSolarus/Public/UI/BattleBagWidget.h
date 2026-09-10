#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/BattleBagFlowState.h"
#include "BattleBagWidget.generated.h"

#if WITH_DEV_AUTOMATION_TESTS
class FBattleBagFlowWidgetTestFixture;
#endif

DECLARE_MULTICAST_DELEGATE_OneParam(
	FBattleBagItemSelectedNative,
	const FBattleBagItemSelectionIntent&);

/** Functional state owner for the approved Battle Bag visual. */
UCLASS(BlueprintType, Blueprintable)
class POKEMONSOLARUS_API UBattleBagWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	[[nodiscard]] bool ApplyProjection(const FBattleBagProjection& Projection);
	[[nodiscard]] bool Navigate(const FVector2D& CardinalDirection);
	[[nodiscard]] bool ConfirmFocusedItem();
	void DeactivateBag();
	[[nodiscard]] bool IsBagInputActive() const { return bInputEnabled; }

	FBattleBagItemSelectedNative& GetItemSelectedNativeDelegate()
	{
		return ItemSelectedNative;
	}

private:
#if WITH_DEV_AUTOMATION_TESTS
	friend class FBattleBagFlowWidgetTestFixture;
#endif

	void RefreshVisuals();
	[[nodiscard]] const FBattleBagItemDisplayState* FindFocusedItem() const;
	static void SetButtonText(UUserWidget& Owner, FName ButtonName, const FText& Text);

	FBattleBagProjection CurrentProjection;
	int32 FocusedCategoryIndex = 0;
	int32 FocusedItemIndex = 0;
	bool bInputEnabled = false;
	FBattleBagItemSelectedNative ItemSelectedNative;
};
