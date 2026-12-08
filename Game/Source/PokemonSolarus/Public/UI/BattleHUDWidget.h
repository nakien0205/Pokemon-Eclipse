#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/BattleCommandWidget.h"
#include "UI/BattleHUDDisplayState.h"
#include "UI/BattleBagFlowState.h"
#include "UI/BattlePokemonSwitchFlowTypes.h"
#include "UI/BattleMoveSelectorWidget.h"
#include "BattleHUDWidget.generated.h"

#if WITH_DEV_AUTOMATION_TESTS
class FBattleHUDProductionLifecycleTestFixture;
class FBattlePresentationAdapterTestFixture;
class FBattleRuntimePresentationTestFixture;
class FBattleCommandChildFlowTestFixture;
class FBattleBagFlowWidgetTestFixture;
class FBattlePokemonSwitchWidgetTestFixture;
class FBattlePokemonSwitchRuntimeFlowTestFixture;
class FBattleHUDMoveEffectTextBoxTestFixture;
#endif
class UBattleHUDWidget;
class UBattleBagWidget;
class UBattleInfoWidget;
class UBattlePokemonTargetPickerWidget;
class UBattlePokemonHealthPanel;
class UWidget;
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnBattleHUDConstructedNative,
	UBattleHUDWidget&);
DECLARE_MULTICAST_DELEGATE_OneParam(
	FBattleBagUseRequestedFromHUDNative,
	const FBattleBagUseIntent&);
DECLARE_MULTICAST_DELEGATE(FBattleFeedbackAcknowledgedNative);
DECLARE_MULTICAST_DELEGATE_OneParam(
	FBattlePokemonTransitionLineReadableNative,
	uint64);
DECLARE_MULTICAST_DELEGATE_OneParam(
	FBattlePokemonTransitionSkipRequestedNative,
	uint64);
DECLARE_MULTICAST_DELEGATE_OneParam(
	FBattlePokemonSwitchRequestedFromHUDNative,
	const FBattlePokemonSwitchIntent&);

/** Native presentation seam for the reusable battle HUD. */
UCLASS(BlueprintType, Blueprintable)
class POKEMONSOLARUS_API UBattleHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Applies one fully validated Battle presentation and reveals the root HUD. */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI")
	bool ApplyHUDDisplayState(const FBattleHUDDisplayState& DisplayState);

	/** Returns whether NativeConstruct and every required child binding are ready. */
	UFUNCTION(BlueprintPure, BlueprintCosmetic, Category = "Battle|UI")
	bool IsStructurallyReady() const;

	/** Returns whether a validated full presentation is currently visible. */
	UFUNCTION(BlueprintPure, BlueprintCosmetic, Category = "Battle|UI")
	bool IsPresentationVisible() const;

	/** Returns whether local command navigation, confirmation, and requests are enabled. */
	UFUNCTION(BlueprintPure, BlueprintCosmetic, Category = "Battle|UI|Command")
	bool IsCommandInputEnabled() const;

	/** Copies the most recent complete validated state without exposing child widgets. */
	UFUNCTION(BlueprintPure, BlueprintCosmetic, Category = "Battle|UI")
	bool TryGetLastValidatedDisplayState(FBattleHUDDisplayState& OutDisplayState) const;

	/** Identifies the most recent completed native construction pass. */
	[[nodiscard]] uint64 GetNativeConstructionSerial() const
	{
		return NativeConstructionSerial;
	}

	/** Native lifecycle signal emitted after each completed NativeConstruct pass. */
	FOnBattleHUDConstructedNative& GetConstructedNativeDelegate()
	{
		return ConstructedNativeDelegate;
	}

	/** Gates command input and facade requests without changing the current visuals. */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Command")
	void DisableCommandInputPreservingPresentation();

	/** Gates every Battle input surface and cancels an in-flight Confirm gesture. */
	void DisableBattleInputPreservingPresentation();

	/** Applies the complete base HUD and four-slot projection after validating both. */
	[[nodiscard]] bool ApplyStep1HUDDisplayState(
		const FBattleHUDDisplayState& DisplayState,
		const FBattleMoveSelectorProjection& MoveProjection,
		bool bActivateMoveSelector,
		FBattleSelectionError& OutError);

	/** Atomically forwards validated display-ready state to the optional command widget. */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Command")
	bool ApplyCommandDisplayState(const FBattleCommandDisplayState& DisplayState);

	/** Hides and deactivates the top-level command menu. */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Command")
	void HideCommandMenu();

	/** Forwards one exact cardinal navigation input to the command widget. */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Command")
	bool NavigateCommandMenu(const FVector2D& CardinalDirection);

	/** Forwards Confirm without submitting any Battle-core decision. */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Command")
	bool ConfirmCommandMenu();

	/** Forwards the intentionally empty top-level Cancel behavior. */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Command")
	void CancelCommandMenu();

	/** Opens the already validated move selector and deactivates command input. */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Move")
	bool OpenMoveSelector();

	/** Applies a complete selector refresh while preserving all prior visuals on rejection. */
	[[nodiscard]] bool ApplyMoveSelectorProjection(
		const FBattleMoveSelectorProjection& MoveProjection,
		bool bActivateInput,
		FBattleSelectionError& OutError);

	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Move")
	bool NavigateMoveSelector(const FVector2D& CardinalDirection);

	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Move")
	bool StartMoveSelectorConfirm();

	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Move")
	bool CompleteMoveSelectorConfirm();

	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Move")
	void CancelMoveSelectorConfirm();

	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Move")
	bool CancelMoveSelector();

	/** Opens read-only Battle Info only while the top-level command menu is active. */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Info")
	bool OpenBattleInfo();

	/** Closes Battle Info and resumes the exact frozen top-level command focus. */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Info")
	bool CloseBattleInfo();

	/** Switches the single reusable panel between the player and sole opponent. */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Info")
	bool NavigateBattleInfo(const FVector2D& CardinalDirection);

	UFUNCTION(BlueprintPure, BlueprintCosmetic, Category = "Battle|UI|Info")
	bool IsBattleInfoOpen() const;

	UFUNCTION(BlueprintPure, BlueprintCosmetic, Category = "Battle|UI|Move")
	bool IsMoveSelectorActive() const;

	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Command")
	bool OpenCommandChildFlow(EBattleUICommand RequestedCommand);
	bool OpenBattleBag(const FBattleBagProjection& Projection);
	bool OpenPokemonSwitch(const FBattlePokemonSwitchProjection& Projection);
	bool NavigateCommandChildFlow(const FVector2D& CardinalDirection);
	bool ConfirmCommandChildFlow();
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Command")
	bool CloseCommandChildFlow();
	UFUNCTION(BlueprintPure, BlueprintCosmetic, Category = "Battle|UI|Command")
	bool IsCommandChildFlowOpen() const;
	bool TryGetOpenCommandChildFlow(EBattleUICommand& OutCommand) const;
	bool PresentBagTargetRejection();
	bool PresentPokemonSwitchRejection();
	/** Shows one blocking, C/X-acknowledged Battle message. */
	bool BeginBattleFeedback(const FText& FeedbackText);
	/** Compatibility name retained for the Step 3 item-use caller and tests. */
	bool BeginBagUseFeedback(const FText& FeedbackText)
	{
		return BeginBattleFeedback(FeedbackText);
	}
	bool AcknowledgeBattleFeedback();
	/** While locked, C/X cannot acknowledge the visible Battle message. */
	void SetBattleFeedbackAcknowledgementLocked(bool bLocked)
	{
		bBattleFeedbackAcknowledgementLocked = bLocked;
	}
	bool IsBattleFeedbackAcknowledgementLocked() const
	{
		return bBattleFeedbackAcknowledgementLocked;
	}
	bool IsBattleFeedbackAcknowledgementPending() const
	{
		return bBattleFeedbackAcknowledgementPending;
	}
	/**
	 * Hides the Battle text box (Border_BattleTextBox) while a move effect plays, keeping
	 * its layout space, and restores its previous visibility afterwards. Runtime only:
	 * the WBP Designer view is unchanged.
	 */
	void SetBattleTextBoxHiddenForMoveEffect(bool bHidden);
	[[nodiscard]] bool IsBattleTextBoxHiddenForMoveEffect() const
	{
		return bBattleTextBoxHiddenForMoveEffect;
	}
	FBattleBagUseRequestedFromHUDNative& GetBagUseRequestedNativeDelegate()
	{
		return BagUseRequestedNative;
	}
	FBattleFeedbackAcknowledgedNative& GetFeedbackAcknowledgedNativeDelegate()
	{
		return FeedbackAcknowledgedNative;
	}
	/** Shows one automatically advanced Pokemon-transition line and returns its serial. */
	uint64 BeginPokemonTransitionLine(const FText& TransitionText);
	/** Blueprint text reveal may report that the current full line is readable. */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Transition")
	bool NotifyPokemonTransitionLineReadable();
	/** Ensures the complete active line is emitted before reporting readability. */
	bool ForceCompletePokemonTransitionLine(uint64 LineSerial);
	/** Clears only the matching active transition line gate. */
	void EndPokemonTransitionLine(uint64 LineSerial);
	/** C/X requests the next safe checkpoint only after the current line is readable. */
	bool RequestPokemonTransitionSkip();
	[[nodiscard]] bool IsPokemonTransitionLineActive() const
	{
		return bPokemonTransitionLineActive;
	}
	[[nodiscard]] bool IsPokemonTransitionLineReadable() const
	{
		return bPokemonTransitionLineActive && bPokemonTransitionLineReadable;
	}
	void SetPokemonTransitionHealthPanelVisible(EBattleSide Side, bool bVisible);
	FBattlePokemonTransitionLineReadableNative&
	GetPokemonTransitionLineReadableNativeDelegate()
	{
		return PokemonTransitionLineReadableNative;
	}
	FBattlePokemonTransitionSkipRequestedNative&
	GetPokemonTransitionSkipRequestedNativeDelegate()
	{
		return PokemonTransitionSkipRequestedNative;
	}
	FBattlePokemonSwitchRequestedFromHUDNative& GetPokemonSwitchRequestedNativeDelegate()
	{
		return PokemonSwitchRequestedNative;
	}

	/** Preserves the last valid visuals, disables input, and exposes exact typed text. */
	bool PresentSelectionError(const FBattleSelectionError& Error);

	FBattleMoveSelectionRequestedNative& GetMoveSelectionRequestedNativeDelegate()
	{
		return MoveSelectionRequestedNative;
	}

	FBattleMoveSelectionCanceledNative& GetMoveSelectionCanceledNativeDelegate()
	{
		return MoveSelectionCanceledNative;
	}

	FBattleMoveSelectionErrorNative& GetMoveSelectionErrorNativeDelegate()
	{
		return MoveSelectionErrorNative;
	}

	/** Returns whether the optional command widget currently accepts input. */
	UFUNCTION(BlueprintPure, BlueprintCosmetic, Category = "Battle|UI|Command")
	bool IsCommandMenuActive() const;

	/** Returns the command widget's current focus without inventing a missing value. */
	UFUNCTION(BlueprintPure, BlueprintCosmetic, Category = "Battle|UI|Command")
	bool TryGetFocusedCommand(EBattleUICommand& OutFocusedCommand) const;

	/** Returns terminal/failure text, or the command widget's current prompt/reason. */
	UFUNCTION(BlueprintPure, BlueprintCosmetic, Category = "Battle|UI|Command")
	bool TryGetCurrentBattleText(FText& OutBattleText) const;

	/** Keeps the current health presentation, disables commands, and emits status text. */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI")
	bool PresentBattleStatusText(const FText& BattleText);

	/** Initializes both health panels from authoritative battle presentation data. */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Health")
	bool InitializeHealthPanels(
		const FText& PlayerPokemonName,
		int32 PlayerCurrentHP,
		int32 PlayerMaxHP,
		const FText& OpponentPokemonName,
		int32 OpponentCurrentHP,
		int32 OpponentMaxHP,
		int32 PlayerLevel = 0,
		int32 OpponentLevel = 0);

	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Health")
	bool AnimatePlayerHPTo(int32 CurrentHP, int32 MaxHP, float DurationSeconds);

	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Health")
	bool AnimateOpponentHPTo(int32 CurrentHP, int32 MaxHP, float DurationSeconds);

	/** Completes either active visual HP animation without changing battle state. */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Battle|UI|Health")
	void CompleteHPAnimations();

	UFUNCTION(BlueprintPure, BlueprintCosmetic, Category = "Battle|UI|Health")
	bool IsAnyHPAnimating() const;

	/** Facade signal for a real local command-focus change. */
	UPROPERTY(BlueprintAssignable, Category = "Battle|UI|Command")
	FBattleCommandFocusChanged OnCommandFocusChanged;

	/** Facade signal for the prompt or unavailable reason to display. */
	UPROPERTY(BlueprintAssignable, Category = "Battle|UI|Command")
	FBattleCommandTextChanged OnCommandBattleTextChanged;

	/** Facade visual-feedback signal emitted only for an available Confirm. */
	UPROPERTY(BlueprintAssignable, Category = "Battle|UI|Command")
	FBattleCommandPressed OnCommandPressed;

	/** Facade local request; no Battle-core decision is submitted here. */
	UPROPERTY(BlueprintAssignable, Category = "Battle|UI|Command")
	FBattleCommandRequested OnCommandRequested;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBattleCommandWidget> CommandUI = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBattleMoveSelectorWidget> MoveSelector = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBattlePokemonHealthPanel> HealthPanel_Player = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBattlePokemonHealthPanel> HealthPanel_Opponent = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBattleInfoWidget> BattleInfo = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Canvas_BagOverlay = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Canvas_PokemonOverlay = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBattleBagWidget> BagBattleSkeleton = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBattlePokemonTargetPickerWidget> PokemonTargetPicker = nullptr;

	/** The Battle text box plate; hidden only while a move effect plays. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Border_BattleTextBox = nullptr;

private:
#if WITH_DEV_AUTOMATION_TESTS
	friend class FBattleHUDMoveEffectTextBoxTestFixture;
	friend class FBattleHUDProductionLifecycleTestFixture;
	friend class FBattlePresentationAdapterTestFixture;
	friend class FBattleRuntimePresentationTestFixture;
	friend class FBattleCommandChildFlowTestFixture;
	friend class FBattleBagFlowWidgetTestFixture;
	friend class FBattlePokemonSwitchWidgetTestFixture;
	friend class FBattlePokemonSwitchRuntimeFlowTestFixture;
#endif

	UFUNCTION()
	void HandleCommandFocusChanged(EBattleUICommand FocusedCommand);

	UFUNCTION()
	void HandleCommandBattleTextChanged(FText BattleText);

	UFUNCTION()
	void HandleCommandPressed(EBattleUICommand PressedCommand);

	UFUNCTION()
	void HandleCommandRequested(EBattleUICommand RequestedCommand);

	UFUNCTION()
	void HandleMoveUnavailableAttempted(FText UnavailableReason);

	void HandleMoveSelectionRequested(const FBattleMoveSelectionIntent& Intent);
	void HandleMoveSelectionCanceled();
	void HandleMoveSelectionError(const FBattleSelectionError& Error);
	[[nodiscard]] bool RejectDisplayState(
		const TCHAR* ErrorMessage,
		bool bMustCollapsePresentation);
	[[nodiscard]] bool ApplyValidatedHUDChildren(
		const FBattleHUDDisplayState& DisplayState);
	[[nodiscard]] bool ApplyHealthPanelStates(
		const FBattleHUDHealthDisplayState& PlayerState,
		const FBattleHUDHealthDisplayState& OpponentState);
	void HideRootPresentation();
	void CollapsePresentation();
	void BindCommandDelegates();
	void UnbindCommandDelegates();
	void BindMoveSelectorDelegates();
	void UnbindMoveSelectorDelegates();
	void RefreshCommandFacade();
	void InitializeHealthPanelVisibility();
	void SetBattleInfoModalVisible(bool bVisible);
	void RefreshBattleInfoProjection();
	void SetBattleInfoArrowOutline(int32 PressedArrowIndex);
	void ClearBattleInfoSession();
	void CollapseCommandChildFlows();
	void BindBagFlowDelegates();
	void UnbindBagFlowDelegates();
	void HandleBagUseRequested(const FBattleBagUseIntent& Intent);
	void HandlePokemonSwitchRequested(const FBattlePokemonSwitchIntent& Intent);
	bool MarkPokemonTransitionLineReadable(uint64 LineSerial);
	[[nodiscard]] int32 GetBattleInfoVisibleTargetCount() const;
	[[nodiscard]] bool TryAdvanceNativeConstructionSerial();

	FBattleHUDDisplayState LastValidatedDisplayState;
	FText PresentedBattleStatusText;
	uint64 NativeConstructionSerial = 0;
	bool bNativeConstructed = false;
	bool bHasValidatedDisplayState = false;
	bool bPresentationVisible = false;
	bool bCommandInputEnabled = false;
	bool bBattleInfoOpen = false;
	int32 BattleInfoVisibleTargetIndex = 0;
	EBattleUICommand BattleInfoRestoreFocus = EBattleUICommand::Fight;
	TOptional<EBattleUICommand> OpenChildFlowCommand;
	bool bBattleFeedbackAcknowledgementPending = false;
	bool bBattleFeedbackAcknowledgementLocked = false;
	bool bBattleTextBoxHiddenForMoveEffect = false;
	ESlateVisibility BattleTextBoxVisibilityBeforeMoveEffect = ESlateVisibility::Visible;
	bool bPokemonTransitionLineActive = false;
	bool bPokemonTransitionLineReadable = false;
	uint64 PokemonTransitionLineSerial = 0;
	FOnBattleHUDConstructedNative ConstructedNativeDelegate;
	FBattleMoveSelectionRequestedNative MoveSelectionRequestedNative;
	FBattleMoveSelectionCanceledNative MoveSelectionCanceledNative;
	FBattleMoveSelectionErrorNative MoveSelectionErrorNative;
	FBattleBagUseRequestedFromHUDNative BagUseRequestedNative;
	FBattleFeedbackAcknowledgedNative FeedbackAcknowledgedNative;
	FBattlePokemonTransitionLineReadableNative PokemonTransitionLineReadableNative;
	FBattlePokemonTransitionSkipRequestedNative PokemonTransitionSkipRequestedNative;
	FBattlePokemonSwitchRequestedFromHUDNative PokemonSwitchRequestedNative;
};
