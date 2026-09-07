#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleEngine.h"
#include "Battle/BattleIdentifiers.h"
#include "Battle/BattleRuntimeSource.h"
#include "GameFramework/GameModeBase.h"
#include "UI/BattleCommandWidget.h"
#include "BattleGameMode.generated.h"

#if WITH_DEV_AUTOMATION_TESTS
class FBattleFourMoveRuntimeFlowTestFixture;
class FBattleRuntimePresentationTestFixture;
#endif
class ABattlePlayerController;
class FBattleDecision;
class FBattleDecisionRequest;
class FBattleSnapshot;
class UDataTable;
class UBattleHUDWidget;
struct FBattleHUDDisplayState;
struct FBattleMoveSelectionIntent;
struct FBattleSelectionError;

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
#if WITH_DEV_AUTOMATION_TESTS
	friend class FBattleFourMoveRuntimeFlowTestFixture;
	friend class FBattleRuntimePresentationTestFixture;
#endif

	[[nodiscard]] bool InitializeBattleRuntime();
	void ResetBattleRuntime();
	void EnsureBattleRuntimeSource();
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
	[[nodiscard]] bool TryPresentPostTurnState(FString& OutError);
	[[nodiscard]] bool TryPresentTerminalState(
		const FBattleSnapshot& Snapshot,
		FString& OutError);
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
	[[nodiscard]] bool TryFindLocalActionRequest(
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

	TUniquePtr<IBattleRuntimeSource> BattleRuntimeSource;
	TUniquePtr<FBattleEngine> BattleEngine;
	FTrainerId LocalTrainerId;
	TSharedPtr<const IBattleDisplayNameResolver> BattleDisplayNames;
	TSharedPtr<const IBattleMoveDisplayResolver> BattleMoveDisplays;
	TWeakObjectPtr<ABattlePlayerController> BattlePlayerController;
	TWeakObjectPtr<UBattleHUDWidget> BoundBattleHUD;
	FDelegateHandle BattleHUDAvailableHandle;

	FBattlerId DisplayedPlayerBattlerId;
	FBattlerId DisplayedOpponentBattlerId;
	bool bBattleTurnInProgress = false;
	bool bBattleRuntimeFailed = false;
	bool bHasPresentedRequest = false;
	uint64 PresentedHUDGeneration = 0;
	uint64 PresentedStateVersion = 0;
	FTrainerId PresentedTrainerId;
	FBattlerId PresentedBattlerId;
	FActiveSlotId PresentedActiveSlotId;
};
