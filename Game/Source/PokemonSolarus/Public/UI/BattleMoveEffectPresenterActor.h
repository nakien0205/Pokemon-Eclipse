#pragma once

#include "Battle/BattleIdentifiers.h"
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BattleMoveEffectPresenterActor.generated.h"

class ACameraActor;
class APlayerController;

/** The side whose Pokemon uses the move that an authored effect belongs to. */
UENUM(BlueprintType)
enum class EBattleMoveEffectAttackerSide : uint8
{
	Player,
	Opponent
};

/** One later camera cut inside a move effect, shown after the effect camera. */
USTRUCT(BlueprintType)
struct POKEMONSOLARUS_API FBattleMoveEffectShot
{
	GENERATED_BODY()

	/** Camera viewed from StartSeconds until the next shot or the end of the effect. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle|Move Effect")
	TObjectPtr<ACameraActor> Camera = nullptr;

	/** Seconds after the effect starts; shots outside the effect duration are skipped. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle|Move Effect", meta = (ClampMin = "0.0", UIMin = "0.0", Units = "s"))
	float StartSeconds = 0.5f;

	/** Seconds used to blend from the previous shot; zero cuts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle|Move Effect", meta = (ClampMin = "0.0", UIMin = "0.0", Units = "s"))
	float BlendSeconds = 0.0f;
};

/** One authored move effect: which move plays it, its cameras, its actors, and its length. */
USTRUCT(BlueprintType)
struct POKEMONSOLARUS_API FBattleMoveEffectBinding
{
	GENERATED_BODY()

	/** Move definition name, for example Move.Flamethrower. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle|Move Effect")
	FName MoveName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle|Move Effect")
	EBattleMoveEffectAttackerSide AttackerSide = EBattleMoveEffectAttackerSide::Player;

	/** Optional camera viewed while the effect plays; the previous view returns afterwards. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle|Move Effect")
	TObjectPtr<ACameraActor> EffectCamera = nullptr;

	/** Placed actors shown and restarted for the effect, and hidden in game otherwise. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle|Move Effect")
	TArray<TObjectPtr<AActor>> EffectActors;

	/** Seconds the effect plays before the previous view returns. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle|Move Effect", meta = (ClampMin = "0.05", UIMin = "0.05", Units = "s"))
	float DurationSeconds = 1.0f;

	/** Seconds used to blend into the effect camera; zero cuts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle|Move Effect", meta = (ClampMin = "0.0", UIMin = "0.0", Units = "s"))
	float CameraBlendSeconds = 0.0f;

	/** Later camera cuts, each from its own start time; the effect camera is the first shot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle|Move Effect")
	TArray<FBattleMoveEffectShot> FollowUpShots;
};

/** Plays one authored move effect at a time from the bindings edited on the placed instance. */
UCLASS(Blueprintable)
class POKEMONSOLARUS_API ABattleMoveEffectPresenterActor : public AActor
{
	GENERATED_BODY()

public:
	ABattleMoveEffectPresenterActor();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	static const FName PresenterActorTag;

	/** Returns whether a complete binding exists for this move used by this side. */
	[[nodiscard]] bool HasEffect(FName MoveName, EBattleSide AttackerSide) const;

	/**
	 * Starts the bound effect and calls OnFinished exactly once when it ends naturally.
	 * Returns false, changing nothing, when no binding matches or another effect is active.
	 */
	[[nodiscard]] bool TryBeginEffect(
		FName MoveName,
		EBattleSide AttackerSide,
		APlayerController* ViewController,
		FSimpleDelegate OnFinished);

	/** Stops the active effect and restores the view without calling the finish delegate. */
	void CancelEffect();

	/** Ends the active effect now, as if its duration had elapsed. */
	void FinishEffect();

	[[nodiscard]] bool IsEffectActive() const { return ActiveBindingIndex != INDEX_NONE; }

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Battle|Move Effect")
	TArray<FBattleMoveEffectBinding> Effects;

	/** Float parameter set to the world time at which each effect component starts. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Move Effect|Parameters")
	FName StartTimeParameterName = TEXT("StartTime");

	/** Float parameter set to the binding duration on each effect component. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Move Effect|Parameters")
	FName DurationParameterName = TEXT("LoopDuration");

private:
	[[nodiscard]] int32 FindBindingIndex(FName MoveName, EBattleSide AttackerSide) const;
	void SetBindingActive(const FBattleMoveEffectBinding& Binding, bool bActive) const;
	void ScheduleFollowUpShots(const FBattleMoveEffectBinding& Binding);
	void ShowFollowUpShot(int32 ShotIndex);
	void StopActiveEffect();

	int32 ActiveBindingIndex = INDEX_NONE;
	TWeakObjectPtr<APlayerController> EffectViewController;
	TWeakObjectPtr<AActor> PreviousViewTarget;
	FSimpleDelegate FinishedDelegate;
	FTimerHandle FinishTimerHandle;
	TArray<FTimerHandle> ShotTimerHandles;
};
