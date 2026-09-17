#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BattlePokemonTrainerActor.generated.h"

class UPaperFlipbook;
class UPaperFlipbookComponent;
class USceneComponent;

/** Owner-editable presentation values for one visible Battle trainer or player. */
USTRUCT(BlueprintType)
struct POKEMONSOLARUS_API FBattlePokemonTransitionSidePresentation
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trainer")
	TObjectPtr<UPaperFlipbook> TrainerIdleFlipbook = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Timing", meta = (ClampMin = "0.0", UIMin = "0.0", Units = "s"))
	float CameraRevealSeconds = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Timing", meta = (ClampMin = "0.0", UIMin = "0.0", Units = "s"))
	float CameraReturnSeconds = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion", meta = (ClampMin = "1.0", UIMin = "1.0"))
	float EaseExponent = 2.0f;

	[[nodiscard]] bool IsValid() const;
};

/** One reusable, editor-visible Battle trainer/player and its authored anchors. */
UCLASS(Blueprintable)
class POKEMONSOLARUS_API ABattlePokemonTrainerActor : public AActor
{
	GENERATED_BODY()

public:
	ABattlePokemonTrainerActor();
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	[[nodiscard]] bool IsConfigured(FString& OutError) const;
	void SetTrainerVisible(bool bVisible);

	[[nodiscard]] const FBattlePokemonTransitionSidePresentation& GetPresentation() const { return Presentation; }
	[[nodiscard]] UPaperFlipbookComponent* GetTrainerIdleComponent() const { return TrainerIdle; }
	[[nodiscard]] USceneComponent* GetTrainerRoot() const { return TrainerRoot; }
	[[nodiscard]] USceneComponent* GetTrainerHandBallAttachAnchor() const { return TrainerHandBallAttachAnchor; }
	[[nodiscard]] USceneComponent* GetTrainerFramingAnchor() const { return TrainerFramingAnchor; }
	[[nodiscard]] USceneComponent* GetBeltStorageFallbackAnchor() const { return BeltStorageFallbackAnchor; }

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Battle|Pokemon Transition", meta = (ShowOnlyInnerProperties))
	FBattlePokemonTransitionSidePresentation Presentation;

	/** Instance-editable positions measured from the feet/root. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|Pokemon Transition|Anchors", meta = (MakeEditWidget = "true"))
	FVector TrainerHandBallAttachLocation = FVector(0.0, 0.0, 155.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|Pokemon Transition|Anchors", meta = (MakeEditWidget = "true"))
	FVector TrainerFramingLocation = FVector(0.0, 0.0, 130.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|Pokemon Transition|Anchors", meta = (MakeEditWidget = "true"))
	FVector BeltStorageFallbackLocation = FVector(0.0, 0.0, 85.0);

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Battle|Pokemon Transition", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> TrainerRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Battle|Pokemon Transition", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UPaperFlipbookComponent> TrainerIdle;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Battle|Pokemon Transition|Anchors", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> TrainerHandBallAttachAnchor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Battle|Pokemon Transition|Anchors", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> TrainerFramingAnchor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Battle|Pokemon Transition|Anchors", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> BeltStorageFallbackAnchor;

};
