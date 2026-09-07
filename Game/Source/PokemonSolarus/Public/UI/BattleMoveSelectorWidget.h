#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/BattleMoveSelectorState.h"

#include "BattleMoveSelectorWidget.generated.h"

#if WITH_DEV_AUTOMATION_TESTS
class FBattleMoveSelectorWidgetTestFixture;
#endif

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FBattleMoveSelectorStateChanged,
	const FBattleMoveSelectorDisplayState&,
	DisplayState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FBattleMoveSelectorUnavailableAttempted,
	FText,
	UnavailableReason);

DECLARE_MULTICAST_DELEGATE_OneParam(
	FBattleMoveSelectionRequestedNative,
	const FBattleMoveSelectionIntent&);
DECLARE_MULTICAST_DELEGATE(FBattleMoveSelectionCanceledNative);
DECLARE_MULTICAST_DELEGATE_OneParam(
	FBattleMoveSelectionErrorNative,
	const FBattleSelectionError&);

/**
 * Style-free functional state machine for the four-position move selector.
 * It owns only local input state and never reads or mutates BattleEngine.
 */
UCLASS(BlueprintType, Blueprintable)
class POKEMONSOLARUS_API UBattleMoveSelectorWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UBattleMoveSelectorWidget(const FObjectInitializer& ObjectInitializer);

	/** Validates and atomically replaces all four slots for one exact request. */
	[[nodiscard]] bool ApplyProjection(
		const FBattleMoveSelectorProjection& InProjection,
		bool bActivateInput,
		FBattleSelectionError& OutError);

	/** Performs the same complete validation without changing widget state. */
	[[nodiscard]] bool CanApplyProjection(
		const FBattleMoveSelectorProjection& InProjection,
		FBattleSelectionError& OutError) const
	{
		return ValidateProjection(InProjection, OutError);
	}

	/** Enables selection for the last fully validated projection. */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Move")
	bool ActivateSelector();

	/** Cancels any gesture and disables selector input without discarding visuals. */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Move")
	void DeactivateSelector();

	/** Rejects a refresh, preserves the last valid slots, and reports its typed error. */
	void RejectProjection(const FBattleSelectionError& Error);

	/** Moves within non-blank positions using Up/Down only and never wraps. */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Move")
	bool Navigate(const FVector2D& CardinalDirection);

	/** Captures the exact request, focused move, mode, and decision for one press. */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Move")
	bool HandleConfirmStarted();

	/** Completes one tap or consumes the release following a completed hold. */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Move")
	bool HandleConfirmCompleted();

	/** Discards the captured press and resets hold progress. */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Move")
	void HandleConfirmCanceled();

	/** Handles Details close, Battle Info close, or return to command selection. */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Move")
	bool HandleCancel();

	/** Opens or closes Battle Info while retaining the exact selector context. */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Move")
	bool ToggleBattleInfo();

	/** Explicit cancellation used for application deactivation and controller detach. */
	void CancelActiveConfirmGesture();

	/** Deterministic hold progression seam also used by NativeTick. */
	void AdvanceConfirmHold(float DeltaSeconds);

	UFUNCTION(BlueprintPure, BlueprintCosmetic, Category = "Battle|UI|Move")
	bool IsSelectorInputEnabled() const { return DisplayState.bInputEnabled; }

	UFUNCTION(BlueprintPure, BlueprintCosmetic, Category = "Battle|UI|Move")
	bool IsSelectorActive() const
	{
		return bHasValidatedProjection && DisplayState.bInputEnabled;
	}

	UFUNCTION(BlueprintPure, BlueprintCosmetic, Category = "Battle|UI|Move")
	bool TryGetDisplayState(FBattleMoveSelectorDisplayState& OutDisplayState) const;

	UFUNCTION(BlueprintPure, BlueprintCosmetic, Category = "Battle|UI|Move")
	bool TryGetFocusedSlot(FBattleMoveSelectorSlotState& OutSlot) const;

	UFUNCTION(BlueprintPure, BlueprintCosmetic, Category = "Battle|UI|Move")
	bool TryGetCurrentUnavailableText(FText& OutText) const;

	/** Functional state signal for owner-authored visual bindings. */
	UPROPERTY(BlueprintAssignable, Category = "Battle|UI|Move")
	FBattleMoveSelectorStateChanged OnSelectorStateChanged;

	/** Exact localized reason reaffirmed by an unavailable tap. */
	UPROPERTY(BlueprintAssignable, Category = "Battle|UI|Move")
	FBattleMoveSelectorUnavailableAttempted OnUnavailableMoveAttempted;

	FBattleMoveSelectionRequestedNative& GetSelectionRequestedNativeDelegate()
	{
		return SelectionRequestedNative;
	}

	FBattleMoveSelectionCanceledNative& GetSelectionCanceledNativeDelegate()
	{
		return SelectionCanceledNative;
	}

	FBattleMoveSelectionErrorNative& GetSelectionErrorNativeDelegate()
	{
		return SelectionErrorNative;
	}

protected:
	virtual void NativeTick(
		const FGeometry& MyGeometry,
		float InDeltaTime) override;
	virtual void NativeDestruct() override;

	/** User-approved functional threshold; visuals consume only normalized progress. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|UI|Move")
	float ConfirmHoldThresholdSeconds = 1.5f;

private:
#if WITH_DEV_AUTOMATION_TESTS
	friend class FBattleMoveSelectorWidgetTestFixture;
#endif

	[[nodiscard]] bool ValidateProjection(
		const FBattleMoveSelectorProjection& InProjection,
		FBattleSelectionError& OutError) const;
	[[nodiscard]] int32 FindFocusedSlotArrayIndex() const;
	[[nodiscard]] int32 FindSlotArrayIndexByMoveId(FMoveId MoveId) const;
	[[nodiscard]] int32 FindInitialFocusArrayIndex() const;
	void SetMode(EBattleMoveSelectorMode NewMode);
	void SetFocusedSlotArrayIndex(int32 NewArrayIndex);
	void ResetGestureState(bool bBroadcastState);
	void BroadcastState();

	FBattleMoveSelectorProjection Projection;
	FBattleMoveSelectorDisplayState DisplayState;
	FBattleDecisionRequest CapturedRequest;
	FBattleDecision CapturedDecision;
	FMoveId CapturedMoveId;
	EBattleMoveSelectorMode CapturedMode = EBattleMoveSelectorMode::Selection;
	FBattleDecisionRequest BattleInfoRequest;
	FMoveId BattleInfoMoveId;
	EBattleMoveSelectorMode BattleInfoRestoreMode = EBattleMoveSelectorMode::Selection;
	float ConfirmHeldSeconds = 0.0f;
	bool bHasValidatedProjection = false;
	bool bConfirmGestureActive = false;
	bool bConfirmHoldCompleted = false;

	FBattleMoveSelectionRequestedNative SelectionRequestedNative;
	FBattleMoveSelectionCanceledNative SelectionCanceledNative;
	FBattleMoveSelectionErrorNative SelectionErrorNative;
};
