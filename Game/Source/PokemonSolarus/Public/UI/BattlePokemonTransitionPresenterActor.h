#pragma once

#include "Battle/BattleIdentifiers.h"
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UI/BattlePokemonTransitionAudioSettings.h"
#include "UI/BattlePokemonTrainerActor.h"
#include "BattlePokemonTransitionPresenterActor.generated.h"

class ACameraActor;
class APlayerController;
class ABattlePokemonBallActor;
class ABattlePokemonExplosionActor;
class FBattlePokemonTransitionAudioPlayback;
class UPaperFlipbook;
class UPaperFlipbookComponent;
class USceneComponent;

UENUM(BlueprintType)
enum class EBattlePokemonTransitionPresentationSide : uint8
{
	Player,
	Opponent
};

UENUM(BlueprintType)
enum class EBattlePokemonTransitionAuthoredCue : uint8
{
	TrainerIdle,
	TrainerHandBallAttach,
	RecallCharge,
	RecallConversion,
	RecallTransfer,
	RecallCapture,
	BallThrow,
	BallOpen,
	MaterializationTendrils,
	EnergyMass,
	PokemonSilhouette,
	TrainerFraming,
	BeltStorageFallback,
	PokemonReveal,
	Cry,
	CameraRestored
};

/** Shared camera, timing, ball-motion, and cue controller for authored Battle actors. */
UCLASS(Blueprintable)
class POKEMONSOLARUS_API ABattlePokemonTransitionPresenterActor : public AActor
{
	GENERATED_BODY()

public:
	ABattlePokemonTransitionPresenterActor();
	virtual ~ABattlePokemonTransitionPresenterActor() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;

	static const FName PresenterActorTag;

	[[nodiscard]] bool IsConfigured(FString& OutError) const;
	void BeginTransitionLeg(EBattleSide Side, bool bIncludeRecall, bool bAnimationsEnabled);
	void BeginSendOut(
		EBattleSide Side,
		bool bAnimationsEnabled,
		UPaperFlipbookComponent* IncomingSprite = nullptr);
	void NotifyRecallCapture(EBattleSide Side);
	void NotifyPokemonReveal(EBattleSide Side, FSpeciesFormId IncomingSpeciesFormId);
	[[nodiscard]] float BeginSettleAndReturn(EBattleSide Side, bool bAnimationsEnabled);
	void CompleteSettleAndReturn(EBattleSide Side);
	void CompletePresentation();
	void ResetPresentation();

	[[nodiscard]] ACameraActor* GetBattleCamera() const { return BattleCamera; }
	[[nodiscard]] ACameraActor* GetBattleSwitchCamera() const { return BattleSwitchCamera; }
	[[nodiscard]] ABattlePokemonTrainerActor* GetSideActor(EBattleSide Side) const;
	[[nodiscard]] const FBattlePokemonTransitionSidePresentation& GetSidePresentation(EBattleSide Side) const;
	[[nodiscard]] UPaperFlipbookComponent* GetTrainerIdleComponent(EBattleSide Side) const;
	[[nodiscard]] USceneComponent* GetTrainerRoot(EBattleSide Side) const;
	[[nodiscard]] USceneComponent* GetTrainerHandBallAttachAnchor(EBattleSide Side) const;
	[[nodiscard]] USceneComponent* GetBallReleaseAnchor(EBattleSide Side) const;
	[[nodiscard]] USceneComponent* GetBallOpenAnchor(EBattleSide Side) const;
	[[nodiscard]] USceneComponent* GetTrainerFramingAnchor(EBattleSide Side) const;
	[[nodiscard]] USceneComponent* GetBeltStorageFallbackAnchor(EBattleSide Side) const;
	[[nodiscard]] USceneComponent* GetBallVisualRoot(EBattleSide Side) const;
	[[nodiscard]] bool HasWorldBallVisual(EBattleSide Side) const;
	[[nodiscard]] ABattlePokemonBallActor* GetBallActor(EBattleSide Side) const;
	[[nodiscard]] ABattlePokemonExplosionActor* GetExplosionActor(EBattleSide Side) const;
	[[nodiscard]] UPaperFlipbookComponent* GetReleaseBurstComponent(EBattleSide Side) const;
	[[nodiscard]] float GetReleaseBurstSeconds(EBattleSide Side) const;
	[[nodiscard]] const FBattlePokemonTransitionAudioSettings& GetAudioSettings() const
	{
		return AudioSettings;
	}

#if WITH_DEV_AUTOMATION_TESTS
	[[nodiscard]] const TArray<EBattlePokemonTransitionAuthoredCue>& GetCueHistoryForTesting() const
	{
		return CueHistoryForTesting;
	}
#endif

	UFUNCTION(BlueprintImplementableEvent, Category = "Battle|Pokemon Transition|Cues")
	void OnTransitionCue(EBattlePokemonTransitionPresentationSide Side,
		EBattlePokemonTransitionAuthoredCue Cue, FTransform WorldTransform);

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Battle|Pokemon Transition|Camera", meta = (DisplayName = "Battle Main Camera"))
	TObjectPtr<ACameraActor> BattleCamera = nullptr;

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Battle|Pokemon Transition|Camera")
	TObjectPtr<ACameraActor> BattleSwitchCamera = nullptr;

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Battle|Pokemon Transition|Actors")
	TObjectPtr<ABattlePokemonTrainerActor> BattlePokemonPlayer = nullptr;

	/** Optional for wild battles; FoundationMap's current trainer battle binds it. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Battle|Pokemon Transition|Actors")
	TObjectPtr<ABattlePokemonTrainerActor> BattlePokemonTrainer = nullptr;

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Battle|Pokemon Transition|Actors")
	TObjectPtr<ABattlePokemonBallActor> PlayerBall = nullptr;

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Battle|Pokemon Transition|Actors")
	TObjectPtr<ABattlePokemonBallActor> OpponentBall = nullptr;

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Battle|Pokemon Transition|Actors")
	TObjectPtr<ABattlePokemonExplosionActor> PlayerExplosion = nullptr;

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Battle|Pokemon Transition|Actors")
	TObjectPtr<ABattlePokemonExplosionActor> OpponentExplosion = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Battle|Pokemon Transition|Audio", meta = (ShowOnlyInnerProperties))
	FBattlePokemonTransitionAudioSettings AudioSettings;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Battle|Pokemon Transition|VFX", meta = (ClampMin = "0.0", UIMin = "0.0", Units = "s"))
	float PokemonFormationSeconds = 0.8f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Battle|Pokemon Transition|VFX", meta = (ClampMin = "0.01", UIMin = "0.01"))
	float FormationStartScale = 0.18f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Battle|Pokemon Transition|VFX")
	FLinearColor FormationStartTint = FLinearColor(2.5f, 4.0f, 8.0f, 0.55f);

private:
	void EmitCue(EBattleSide Side, EBattlePokemonTransitionAuthoredCue Cue,
		const USceneComponent* Anchor);
	void RestoreMainCamera();
	void FinishBallMove();
	void CancelBallFlights();
	void StartReleaseSequence();
	void StartPokemonFormation();
	void UpdateReleaseSequence(float DeltaSeconds);
	void FinishReleaseSequence();
	void RefreshTickEnabled();
	void SetTrainerVisible(EBattleSide Side, bool bVisible);
	void SetBallVisible(EBattleSide Side, bool bVisible);
	void PlayAudioCue(EBattlePokemonTransitionAuthoredCue Cue);
	void PlayCryCue(FSpeciesFormId SpeciesFormId);
	void StopTemporaryAudio();
	void StopAllAudio();
	[[nodiscard]] bool IsSupportedSide(EBattleSide Side) const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Battle|Pokemon Transition", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> ControllerRoot;

	TWeakObjectPtr<APlayerController> TransitionViewController;
	bool bHasCameraViewOverride = false;
	EBattleSide BallMoveSide = EBattleSide::Player;
	TWeakObjectPtr<UPaperFlipbookComponent> FormationSprite;
	FVector FormationBaseScale = FVector::OneVector;
	FLinearColor FormationBaseColor = FLinearColor::White;
	float ReleaseSequenceElapsed = 0.0f;
	bool bReleaseSequenceActive = false;
	bool bPokemonFormationStarted = false;
	bool bActiveAnimationsEnabled = true;
	EBattleSide ActiveSide = EBattleSide::Player;
	bool bHasActiveSide = false;
	TSharedPtr<FBattlePokemonTransitionAudioPlayback> AudioPlayback;
#if WITH_DEV_AUTOMATION_TESTS
	TArray<EBattlePokemonTransitionAuthoredCue> CueHistoryForTesting;
#endif
};
