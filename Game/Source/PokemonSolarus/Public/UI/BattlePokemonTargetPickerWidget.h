#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/BattleBagFlowState.h"
#include "UI/BattlePokemonSwitchFlowTypes.h"
#include "BattlePokemonTargetPickerWidget.generated.h"

#if WITH_DEV_AUTOMATION_TESTS
class FBattleBagFlowWidgetTestFixture;
class FBattlePokemonSwitchWidgetTestFixture;
#endif

DECLARE_MULTICAST_DELEGATE_OneParam(
	FBattleBagUseRequestedNative,
	const FBattleBagUseIntent&);
DECLARE_MULTICAST_DELEGATE_OneParam(
	FBattlePokemonSwitchRequestedNative,
	const FBattlePokemonSwitchIntent&);

/** Functional state owner for the approved battle-only Pokemon target picker. */
UCLASS(BlueprintType, Blueprintable)
class POKEMONSOLARUS_API UBattlePokemonTargetPickerWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	[[nodiscard]] bool ApplyTargetProjection(
		const FBattleBagProjection& Projection,
		const FBattleBagItemSelectionIntent& ItemIntent);
	[[nodiscard]] bool ApplySwitchProjection(
		const FBattlePokemonSwitchProjection& Projection);
	[[nodiscard]] bool Navigate(const FVector2D& CardinalDirection);
	[[nodiscard]] bool ConfirmFocusedTarget();
	void ShowRejection();
	void DeactivateTargetPicker();
	[[nodiscard]] bool IsTargetInputActive() const { return bInputEnabled; }
	[[nodiscard]] bool IsMandatoryReplacement() const
	{
		return MenuMode == EBattlePokemonMenuMode::MandatoryReplacement;
	}

	FBattleBagUseRequestedNative& GetUseRequestedNativeDelegate()
	{
		return UseRequestedNative;
	}
	FBattlePokemonSwitchRequestedNative& GetSwitchRequestedNativeDelegate()
	{
		return SwitchRequestedNative;
	}

private:
#if WITH_DEV_AUTOMATION_TESTS
	friend class FBattleBagFlowWidgetTestFixture;
	friend class FBattlePokemonSwitchWidgetTestFixture;
#endif

	[[nodiscard]] static FName GetCardWidgetNameForVisualSlot(
		int32 VisualSlotIndex);
	void RefreshBattleFocusOverlay();
	void RefreshVisuals();

	FBattleBagProjection CurrentProjection;
	FBattleBagItemSelectionIntent CurrentItemIntent;
	FBattlePokemonSwitchProjection CurrentSwitchProjection;
	EBattlePokemonMenuMode MenuMode = EBattlePokemonMenuMode::Inactive;
	int32 FocusedTargetIndex = 0;
	bool bInputEnabled = false;
	bool bShowingRejection = false;
	FBattleBagUseRequestedNative UseRequestedNative;
	FBattlePokemonSwitchRequestedNative SwitchRequestedNative;
};
