#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BattlePokemonBallActor.generated.h"

class UPaperFlipbook;
class UPaperFlipbookComponent;
class USceneComponent;

/** Independently authored closed ball, throw path, and flight playback. */
UCLASS(Blueprintable)
class POKEMONSOLARUS_API ABattlePokemonBallActor : public AActor
{
	GENERATED_BODY()

public:
	ABattlePokemonBallActor();
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	DECLARE_MULTICAST_DELEGATE(FOnFlightFinished);
	FOnFlightFinished OnFlightFinished;

	void SetBallVisible(bool bVisible);
	void SetBallLocation(const FVector& WorldLocation);
	void StartFlight(bool bAnimationsEnabled);
	void FinishFlight();
	void CancelFlight();
	[[nodiscard]] bool IsConfigured(FString& OutError) const;
	[[nodiscard]] bool HasWorldBallVisual() const;
	[[nodiscard]] bool IsFlightActive() const { return bFlightActive; }
	[[nodiscard]] USceneComponent* GetBallVisualRoot() const { return BallVisualRoot; }
	[[nodiscard]] UPaperFlipbookComponent* GetBallFlightComponent() const { return BallFlight; }
	[[nodiscard]] USceneComponent* GetBallReleaseAnchor() const { return BallReleaseAnchor; }
	[[nodiscard]] USceneComponent* GetBallOpenAnchor() const { return BallOpenAnchor; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|Ball")
	TObjectPtr<UPaperFlipbook> BallFlightFlipbook = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|Ball|Timing", meta = (ClampMin = "0.0", Units = "s"))
	float BallFlightSeconds = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|Ball|Motion", meta = (ClampMin = "0.0", Units = "cm"))
	float BallArcHeight = 55.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|Ball|Motion", meta = (ClampMin = "1.0"))
	float EaseExponent = 2.0f;

	/** Path positions relative to this ball's stationary authoring root. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|Ball|Anchors", meta = (MakeEditWidget = "true"))
	FVector BallReleaseLocation = FVector(90.0, 15.0, 30.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|Ball|Anchors", meta = (MakeEditWidget = "true"))
	FVector BallOpenLocation = FVector(430.0, 340.0, 95.0);

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Battle|Ball", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> BallRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Battle|Ball", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> BallVisualRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Battle|Ball", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UPaperFlipbookComponent> BallFlight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Battle|Ball|Anchors", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> BallReleaseAnchor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Battle|Ball|Anchors", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> BallOpenAnchor;

	FVector FlightStart = FVector::ZeroVector;
	FVector FlightTarget = FVector::ZeroVector;
	float FlightElapsed = 0.0f;
	float FlightDuration = 0.0f;
	bool bFlightActive = false;
};
