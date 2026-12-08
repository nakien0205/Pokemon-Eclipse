#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleEngine.h"
#include "Battle/BattleIdentifiers.h"
#include "Battle/BattleRuntimeSource.h"
#include "GameFramework/GameModeBase.h"
#include "UI/BattleCommandWidget.h"
#include "UI/BattlePokemonSwitchFlowTypes.h"
#include "BattleGameMode.generated.h"

#if WITH_DEV_AUTOMATION_TESTS
class FBattleFourMoveRuntimeFlowTestFixture;
class FBattleRuntimePresentationTestFixture;
class FBattleFirstItemRuntimeFlowTestFixture;
class FBattleActionFeedbackTestFixture;
class FBattlePokemonSwitchRuntimeFlowTestFixture;
class FBattlePokemonTransitionRuntimeTestFixture;
class FBattleSpecialEffectFeedbackTestFixture;
#endif
class ABattlePlayerController;
class FBattleEndTurnFeedbackQueue;
class FBattleFightActionFeedbackQueue;
class FBattlePokemonFieldPresentation;
class FBattlePokemonTransitionCoordinator;
struct FBattlePokemonTransitionCoordinatorDeleter
{
	void operator()(FBattlePokemonTransitionCoordinator* Coordinator) const;
};
class FBattleDecision;
class FBattleDecisionRequest;
class FBattleSnapshot;
class FBattleEvent;
struct FBattleLockedAction;
struct FBattleFightActionFeedbackStep;
struct FBattleFightActionHPAnimation;
struct FBattleFightActionMoveEffectCue;
class ABattleMoveEffectPresenterActor;
class IBattleItemDisplayResolver;
class UDataTable;
class UBattleHUDWidget;
class UBattleNextBattleDebugSubsystem;
class UBattlePokemonFieldSpriteCatalog;
class UBattlePokemonTransitionPresenter;
struct FBattleHUDDisplayState;
struct FBattleMoveSelectionIntent;
struct FBattleBagUseIntent;
struct FBattleSelectionError;
struct FBattlePokemonTransitionRequest;

/** Minimal GameMode for isolated battle levels. */
UCLASS()
class POKEMONSOLARUS_API ABattleGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	/** Configures the isolated Battle level composition root. */
	ABattleGameMode();
	/** Releases plain Battle runtime dependencies outside generated code. */
	virtual ~ABattleGameMode() override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;

private:
	friend class ABattlePlayerController;
#if WITH_DEV_AUTOMATION_TESTS
	friend class FBattleDebugNextBattleGameModeTestFixture;
	friend class FBattleFourMoveRuntimeFlowTestFixture;
	friend class FBattleRuntimePresentationTestFixture;
	friend class FBattleFirstItemRuntimeFlowTestFixture;
	friend class FBattleActionFeedbackTestFixture;
	friend class FBattlePokemonSwitchRuntimeFlowTestFixture;
	friend class FBattlePokemonTransitionRuntimeTestFixture;
	friend class FBattleSpecialEffectFeedbackTestFixture;
#endif

	[[nodiscard]] bool InitializeBattleRuntime();
	void ResetBattleRuntime();
	void EnsureBattleRuntimeSource();
	void TryConsumeReadyDebugSelection();
	void ReportPendingDebugStartupFailure(const FString& Error);
	[[nodiscard]] FTrainerId GetCurrentInputTrainerId() const;
	[[nodiscard]] bool TryPresentNextSelfVsSelfDecision(FString& OutError);
	[[nodiscard]] bool TryCreateStartedRuntimeBundle(
		FBattleRuntimeBundle& OutBundle,
		FString& OutError) const;
	void AttachToBattlePlayerController(ABattlePlayerController& PlayerController);
	void DetachFromBattlePlayerController();
	void HandleBattleHUDAvailable(ABattlePlayerController& PlayerController);
	void BindBattleHUDCommandRequest(ABattlePlayerController& PlayerController);
	void UnbindBattleHUDCommandRequest();

	UFUNCTION()
	void HandleBattleCommandRequested(EBattleUICommand RequestedCommand);
	void HandleBattleMoveSelectionRequested(
		const FBattleMoveSelectionIntent& Intent);
	void HandleBattleMoveSelectionCanceled();
	void HandleBattleMoveSelectionError(const FBattleSelectionError& Error);
	void HandleBattleBagUseRequested(const FBattleBagUseIntent& Intent);
	void HandleBattlePokemonSwitchRequested(
		const FBattlePokemonSwitchIntent& Intent);
	void HandleBattleFeedbackAcknowledged();
	[[nodiscard]] bool TryOpenBattleBag(FString& OutError);
	[[nodiscard]] bool TryResolveBagUse(
		const FBattleBagUseIntent& Intent,
		FString& OutError);
	[[nodiscard]] bool TryPresentCurrentBagAction(FString& OutError);
	[[nodiscard]] bool TryResolveRequestedTurn(
		const FBattleMoveSelectionIntent& Intent,
		FBattleSelectionError& OutSelectionError,
		FString& OutError);
	[[nodiscard]] bool TrySubmitPlayerAndOpponentDecisions(
		const FBattleMoveSelectionIntent& Intent,
		const FBattleDecisionRequest& CurrentRequest,
		FBattleSelectionError& OutSelectionError,
		FString& OutError);
	[[nodiscard]] bool TryAdvanceLockedFightTurn(FString& OutError);
	[[nodiscard]] bool TryInitializePlayerBattleDisplayOrder(FString& OutError);
	[[nodiscard]] bool TryOpenPokemonSwitch(
		EBattlePokemonMenuMode Mode,
		const FBattleDecisionRequest& Request,
		FString& OutError);
	[[nodiscard]] bool TryResolvePokemonSwitchIntent(
		const FBattlePokemonSwitchIntent& Intent,
		FString& OutError);
	[[nodiscard]] bool TryExecuteCurrentVoluntarySwitch(FString& OutError);
	[[nodiscard]] bool TryHandleMandatoryReplacement(FString& OutError);
	[[nodiscard]] bool TryApplyPlayerBattleDisplaySwap(
		FBattlerId OutgoingBattlerId,
		FBattlerId IncomingBattlerId,
		FString& OutError);
	[[nodiscard]] bool TryPresentPokemonSwitchFeedback(
		const FBattleSnapshot& BeforeSnapshot,
		const FBattleSnapshot& AfterSnapshot,
		TConstArrayView<FBattleEvent> Events,
		FBattlerId OutgoingBattlerId,
		FBattlerId IncomingBattlerId,
		bool bIncludeRecall,
		FString& OutError);
	[[nodiscard]] bool TryBuildPokemonTransitionRequest(
		const FBattleSnapshot& BeforeSnapshot,
		const FBattleSnapshot& AfterSnapshot,
		TConstArrayView<FBattleEvent> Events,
		FBattlerId OutgoingBattlerId,
		FBattlerId IncomingBattlerId,
		bool bIncludeRecall,
		FBattlePokemonTransitionRequest& OutRequest,
		FString& OutError) const;
	[[nodiscard]] bool TryStartInitialPokemonDeployment(
		const FBattleSnapshot& Snapshot,
		FBattlerId PlayerBattlerId,
		FBattlerId OpponentBattlerId,
		FString& OutError);
	[[nodiscard]] bool TryBuildInitialPokemonDeploymentRequest(
		const FBattleSnapshot& Snapshot,
		FBattlerId PlayerBattlerId,
		FBattlerId OpponentBattlerId,
		FBattlePokemonTransitionRequest& OutRequest,
		FString& OutError) const;
	[[nodiscard]] bool TryEnsurePokemonTransitionCoordinator(FString& OutError);
	[[nodiscard]] bool TryStartPokemonTransition(
		const FBattlePokemonTransitionRequest& Request,
		bool bInitialDeployment,
		FString& OutError);
	void HandlePokemonTransitionCompleted(bool bInitialDeployment);
	void CancelPokemonTransition();
	[[nodiscard]] bool TryPresentFightActionFeedback(
		const FBattleLockedAction& Action,
		const FBattleSnapshot& BeforeSnapshot,
		const FBattleSnapshot& AfterSnapshot,
		TConstArrayView<FBattleEvent> Events,
		FString& OutError);
	[[nodiscard]] bool TryBuildFightActionFeedback(
		const FBattleLockedAction& Action,
		const FBattleSnapshot& BeforeSnapshot,
		const FBattleSnapshot& AfterSnapshot,
		TConstArrayView<FBattleEvent> Events,
		TArray<FText>& OutMessages,
		FString& OutError) const;
	[[nodiscard]] bool TryBuildFightActionFeedbackSteps(
		const FBattleLockedAction& Action,
		const FBattleSnapshot& BeforeSnapshot,
		const FBattleSnapshot& AfterSnapshot,
		TConstArrayView<FBattleEvent> Events,
		TArray<FBattleFightActionFeedbackStep>& OutSteps,
		FString& OutError) const;
	[[nodiscard]] bool TryPresentNextFightActionFeedback(FString& OutError);
	[[nodiscard]] bool TryApplyFightActionHPAnimations(
		UBattleHUDWidget& HUD,
		TConstArrayView<FBattleFightActionHPAnimation> Animations,
		FString& OutError);
	void PlayFightActionHitReaction(bool bPlayerTarget) const;
	[[nodiscard]] ABattleMoveEffectPresenterActor* FindFightMoveEffectPresenter(
		const FBattleFightActionMoveEffectCue& Cue) const;
	[[nodiscard]] bool TryBeginFightMoveEffect(
		const FBattleFightActionMoveEffectCue& Cue);
	void HandleFightMoveEffectFinished();
	void CancelFightMoveEffect();
	[[nodiscard]] bool TryAppendAppliedSpecialEffectFeedback(
		const FBattleLockedAction& Action,
		const FBattleSnapshot& BeforeSnapshot,
		const FBattleSnapshot& AfterSnapshot,
		TConstArrayView<FBattleEvent> Events,
		TArray<FText>& InOutMessages,
		FString& OutError) const;
	[[nodiscard]] bool TryBuildMajorStatusActionPreventionFeedback(
		const FBattleLockedAction& Action,
		const FBattleSnapshot& BeforeSnapshot,
		TConstArrayView<FBattleEvent> Events,
		bool& bOutHandled,
		FText& OutMessage,
		FString& OutError) const;
	[[nodiscard]] bool TryPresentEndTurnSpecialEffectFeedback(
		const FBattleSnapshot& BeforeSnapshot,
		const FBattleSnapshot& AfterSnapshot,
		TConstArrayView<FBattleEvent> Events,
		bool& bOutPresented,
		FString& OutError);
	[[nodiscard]] bool TryPresentNextEndTurnSpecialEffectFeedback(
		FString& OutError);
	[[nodiscard]] bool TryAdvanceEndTurnSpecialEffectFeedback(
		FString& OutError);
	[[nodiscard]] bool TryContinueAfterEndTurnSpecialEffectFeedback(
		FString& OutError);
	[[nodiscard]] bool TryContinueFightTurnAfterFeedback(FString& OutError);
	[[nodiscard]] bool IsPostTurnPresentationDeferred() const;
	[[nodiscard]] bool TryPresentPostTurnState(FString& OutError);
	[[nodiscard]] bool TryPresentTerminalState(
		const FBattleSnapshot& Snapshot,
		FString& OutError);
	[[nodiscard]] bool TryReturnToStartTownAfterDebugBattle();
	void FailBattleRuntime(const FString& Error);
	void FailBattleRuntime(const FBattleSelectionError& Error);
	bool RefreshBattleHUDPresentation();
	bool RefreshBattleHUDPresentation(bool bRequireMoveSelector);
	/** Compatibility seam retained for focused native presentation tests. */
	bool RefreshCommandSelectionPresentation();
	[[nodiscard]] bool TryGetCurrentPresentationContext(
		FBattleSnapshot& OutSnapshot,
		FBattleDecisionRequest& OutRequest,
		FString& OutError) const;
	[[nodiscard]] bool TryFindCurrentInputActionRequest(
		const FBattleSnapshot& Snapshot,
		const FBattleDecisionRequest*& OutRequest,
		FString& OutError) const;
	[[nodiscard]] bool TryApplyHUDDisplayState(
		ABattlePlayerController& PlayerController,
		const FBattleSnapshot& Snapshot,
		const FBattleDecisionRequest& Request,
		bool bActivateMoveSelector,
		FBattleSelectionError& OutSelectionError,
		FString& OutError);
	[[nodiscard]] bool TryResolveDisplayedBattlers(
		const FBattleSnapshot& Snapshot,
		const FBattleDecisionRequest& Request,
		FBattlerId& OutPlayerBattlerId,
		FBattlerId& OutOpponentBattlerId,
		FString& OutError) const;
	void DisableInvalidPresentation(ABattlePlayerController& PlayerController);
	[[nodiscard]] bool RejectPresentationUpdate(
		ABattlePlayerController& PlayerController,
		const FString& Error);
	[[nodiscard]] bool RejectPresentationUpdate(
		ABattlePlayerController& PlayerController,
		const FBattleSelectionError& Error);
	[[nodiscard]] bool IsSamePresentedRequest(
		const FBattleDecisionRequest& Request,
		uint64 HUDGeneration) const;
	void RememberPresentedRequest(
		const FBattleDecisionRequest& Request,
		uint64 HUDGeneration);
	void ResetPresentedRequest();
	void SetBattleRuntimeSourceForTesting(
		TUniquePtr<IBattleRuntimeSource>&& RuntimeSource);

	/** Soft composition-root reference for the authored initial Battle scenario. */
	UPROPERTY(EditDefaultsOnly, Category = "Battle|Runtime")
	TSoftObjectPtr<UDataTable> BattleRuntimeScenarioTable;

	/** Owner-editable species/form to front/back animation mapping. */
	UPROPERTY(EditDefaultsOnly, Category = "Battle|Field")
	TSoftObjectPtr<UBattlePokemonFieldSpriteCatalog> BattleFieldSpriteCatalog;

	TUniquePtr<IBattleRuntimeSource> BattleRuntimeSource;
	TWeakObjectPtr<UBattleNextBattleDebugSubsystem> PendingDebugSelectionOwner;
	TOptional<uint64> PendingDebugSelectionRevision;
	bool bSelfVsSelfDebugBattle = false;
	TUniquePtr<FBattleEngine> BattleEngine;
	FTrainerId LocalTrainerId;
	TSharedPtr<const IBattleDisplayNameResolver> BattleDisplayNames;
	TSharedPtr<const IBattleItemDisplayResolver> BattleItemDisplays;
	TSharedPtr<const IBattleMoveDisplayResolver> BattleMoveDisplays;
	TSharedPtr<FBattlePokemonFieldPresentation> PokemonFieldPresentation;
	UPROPERTY(Transient)
	TObjectPtr<UBattlePokemonTransitionPresenter> PokemonTransitionPresenter = nullptr;
	TUniquePtr<
		FBattlePokemonTransitionCoordinator,
		FBattlePokemonTransitionCoordinatorDeleter> PokemonTransitionCoordinator;
	TWeakObjectPtr<ABattlePlayerController> BattlePlayerController;
	TWeakObjectPtr<UBattleHUDWidget> BoundBattleHUD;
	FDelegateHandle BattleHUDAvailableHandle;

	FBattlerId DisplayedPlayerBattlerId;
	FBattlerId DisplayedOpponentBattlerId;
	bool bBattleTurnInProgress = false;
	bool bAwaitingBagUseFeedback = false;
	bool bAwaitingFightActionFeedback = false;
	bool bAwaitingFightMoveEffect = false;
	TWeakObjectPtr<ABattleMoveEffectPresenterActor> ActiveFightMoveEffectPresenter;
	bool bAwaitingPokemonSwitchFeedback = false;
	bool bAwaitingInitialPokemonDeployment = false;
	bool bInitialPokemonDeploymentComplete = false;
	bool bAwaitingEndTurnSpecialEffectFeedback = false;
	bool bAwaitingMandatoryReplacementSelection = false;
	TSharedPtr<FBattleFightActionFeedbackQueue> PendingFightActionFeedback;
	TSharedPtr<FBattleEndTurnFeedbackQueue> PendingEndTurnSpecialEffectFeedback;
	TArray<FBattlerId> PlayerBattleDisplayOrder;
	bool bBattleRuntimeFailed = false;
	bool bDebugBattleReturnReady = false;
	bool bHasPresentedRequest = false;
	uint64 PresentedHUDGeneration = 0;
	uint64 PresentedStateVersion = 0;
	FTrainerId PresentedTrainerId;
	FBattlerId PresentedBattlerId;
	FActiveSlotId PresentedActiveSlotId;
};
