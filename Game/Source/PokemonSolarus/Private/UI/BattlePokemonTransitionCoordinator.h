#pragma once

#include "Battle/BattleIdentifiers.h"
#include "CoreMinimal.h"
#include "Templates/Function.h"
#include "TimerManager.h"
#include "UI/BattlePokemonTransitionSettings.h"

#if WITH_DEV_AUTOMATION_TESTS
class FBattlePokemonTransitionCoordinatorTestFixture;
#endif
class UBattleHUDWidget;
class UBattlePokemonTransitionPresenter;
class UWorld;

enum class EBattlePokemonTransitionPhase : uint8
{
	Idle,
	RecallText,
	SendOutText,
	SettleAndReturn
};

struct FBattlePokemonTransitionLeg
{
	EBattleSide Side = EBattleSide::Player;
	FSpeciesFormId IncomingSpeciesFormId;
	FText RecallText;
	FText SendOutText;
	bool bIncludeRecall = false;
	bool bRevealHealthPanelAtPokemonReveal = true;

	[[nodiscard]] bool IsValid() const;
};

struct FBattlePokemonTransitionRequest
{
	TArray<FBattlePokemonTransitionLeg> Legs;
	bool bInitialDeployment = false;
	bool bAnimationsEnabled = true;

	[[nodiscard]] bool IsValid(FString& OutError) const;
};

/** Sequences transition text and stable field checkpoints without owning Battle facts. */
class FBattlePokemonTransitionCoordinator
{
public:
	FBattlePokemonTransitionCoordinator(
		UWorld& InWorld,
		UBattleHUDWidget* InHUD,
		UBattlePokemonTransitionPresenter* InPresenter,
		const FBattlePokemonTransitionTimingPolicy& InTimingPolicy);
	~FBattlePokemonTransitionCoordinator();

	FBattlePokemonTransitionCoordinator(const FBattlePokemonTransitionCoordinator&) = delete;
	FBattlePokemonTransitionCoordinator& operator=(
		const FBattlePokemonTransitionCoordinator&) = delete;

	[[nodiscard]] bool Start(
		const FBattlePokemonTransitionRequest& InRequest,
		TUniqueFunction<void()>&& InCompletion,
		FString& OutError);
	[[nodiscard]] bool IsActive() const { return bActive; }
	void RebindHUD(UBattleHUDWidget* InHUD);
	void SetPresenter(UBattlePokemonTransitionPresenter* InPresenter);
	void CompleteImmediately();
	void Teardown();

private:
#if WITH_DEV_AUTOMATION_TESTS
	friend class FBattlePokemonTransitionCoordinatorTestFixture;
#endif

	struct FRuntimeLeg
	{
		FBattlePokemonTransitionLeg Leg;
		bool bIncomingPrepared = false;
	};

	void BindHUDDelegates();
	void UnbindHUDDelegates();
	void ClearTimers();
	void ClearActiveLine();
	void StartCurrentLeg();
	void BeginLine(EBattlePokemonTransitionPhase NewPhase, const FText& Text);
	void HandleLineReadable(uint64 LineSerial);
	void HandleSkipRequested(uint64 LineSerial);
	void HandleReadableFallback(uint64 SequenceToken, uint64 PhaseSerial);
	void HandleCheckpointHold(uint64 SequenceToken, uint64 PhaseSerial);
	void HandlePhaseTimeout(uint64 SequenceToken, uint64 PhaseSerial);
	void HandleSettleComplete(uint64 SequenceToken, uint64 PhaseSerial);
	void AdvanceToNextCheckpoint(uint64 SequenceToken, uint64 PhaseSerial);
	void ApplyRecallCapture(FRuntimeLeg& RuntimeLeg);
	void ApplyPokemonReveal(FRuntimeLeg& RuntimeLeg);
	void BeginSettleAndReturn(FRuntimeLeg& RuntimeLeg);
	void FinishCurrentLeg();
	void PrepareRuntimeLeg(FRuntimeLeg& RuntimeLeg, bool bApplyHidden);
	void CompleteActiveSequence();
	[[nodiscard]] bool MatchesActiveCallback(
		uint64 SequenceToken,
		uint64 PhaseSerial) const;
	[[nodiscard]] float GetReadableFallbackSeconds() const;
	[[nodiscard]] float GetCheckpointHoldSeconds() const;

	TWeakObjectPtr<UWorld> World;
	TWeakObjectPtr<UBattleHUDWidget> HUD;
	TWeakObjectPtr<UBattlePokemonTransitionPresenter> Presenter;
	const FBattlePokemonTransitionTimingPolicy TimingPolicy;
	TArray<FRuntimeLeg> RuntimeLegs;
	TUniqueFunction<void()> Completion;
	int32 CurrentLegIndex = INDEX_NONE;
	EBattlePokemonTransitionPhase Phase = EBattlePokemonTransitionPhase::Idle;
	uint64 SequenceToken = 0;
	uint64 PhaseSerial = 0;
	uint64 ActiveHUDLineSerial = 0;
	bool bActive = false;
	bool bActiveLineReadable = false;
	bool bAnimationsEnabled = true;
	FDelegateHandle LineReadableHandle;
	FDelegateHandle SkipRequestedHandle;
	FTimerHandle ReadableFallbackTimer;
	FTimerHandle CheckpointHoldTimer;
	FTimerHandle PhaseTimeoutTimer;
	FTimerHandle SettleTimer;
};
