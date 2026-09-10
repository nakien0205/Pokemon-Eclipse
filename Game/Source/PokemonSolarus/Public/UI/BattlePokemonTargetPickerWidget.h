#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/BattleBagFlowState.h"
#include "BattlePokemonTargetPickerWidget.generated.h"

#if WITH_DEV_AUTOMATION_TESTS
class FBattleBagFlowWidgetTestFixture;
#endif

DECLARE_MULTICAST_DELEGATE_OneParam(
	FBattleBagUseRequestedNative,
	const FBattleBagUseIntent&);

/** Functional state owner for the approved battle-only Pokemon target picker. */
UCLASS(BlueprintType, Blueprintable)
class POKEMONSOLARUS_API UBattlePokemonTargetPickerWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	[[nodiscard]] bool ApplyTargetProjection(
		const FBattleBagProjection& Projection,
		const FBattleBagItemSelectionIntent& ItemIntent);
	[[nodiscard]] bool Navigate(const FVector2D& CardinalDirection);
	[[nodiscard]] bool ConfirmFocusedTarget();
	void ShowRejection();
	void DeactivateTargetPicker();
	[[nodiscard]] bool IsTargetInputActive() const { return bInputEnabled; }

	FBattleBagUseRequestedNative& GetUseRequestedNativeDelegate()
	{
		return UseRequestedNative;
	}

private:
#if WITH_DEV_AUTOMATION_TESTS
	friend class FBattleBagFlowWidgetTestFixture;
#endif

	void RefreshVisuals();

	FBattleBagProjection CurrentProjection;
	FBattleBagItemSelectionIntent CurrentItemIntent;
	int32 FocusedTargetIndex = 0;
	bool bInputEnabled = false;
	bool bShowingRejection = false;
	FBattleBagUseRequestedNative UseRequestedNative;
};
