#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BattlePokemonExplosionActor.generated.h"

class UPaperFlipbook;
class UPaperFlipbookComponent;
class USceneComponent;

/** Independently authored three-stage Pokemon release explosion. */
UCLASS(Blueprintable)
class POKEMONSOLARUS_API ABattlePokemonExplosionActor : public AActor
{
	GENERATED_BODY()

public:
	ABattlePokemonExplosionActor();
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	void PlayBurst();
	void StopBurst();
	[[nodiscard]] bool IsConfigured(FString& OutError) const;
	[[nodiscard]] UPaperFlipbookComponent* GetReleaseBurstComponent() const { return ReleaseBurst; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|Explosion")
	TObjectPtr<UPaperFlipbook> ReleaseBurstFlipbook = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|Explosion", meta = (ClampMin = "0.0", Units = "s"))
	float ReleaseBurstSeconds = 0.36f;

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Battle|Explosion", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> ExplosionRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Battle|Explosion", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UPaperFlipbookComponent> ReleaseBurst;
};
