#pragma once

#include "Battle/BattleIdentifiers.h"
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BattlePokemonHitReactionActor.generated.h"

class UPaperFlipbookComponent;

/** Flashes a damaged field Pokemon with a tint and shakes it, then restores it exactly. */
UCLASS(Blueprintable)
class POKEMONSOLARUS_API ABattlePokemonHitReactionActor : public AActor
{
	GENERATED_BODY()

public:
	ABattlePokemonHitReactionActor();
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	static const FName PresenterActorTag;

	/** Starts the reaction on the tagged field Pokemon of this side; false if it has no sprite. */
	bool PlayHitReaction(EBattleSide TargetSide);

	/** Starts the reaction on an explicit sprite, restarting any reaction already on that side. */
	bool PlayHitReactionOn(EBattleSide TargetSide, UPaperFlipbookComponent* Sprite);

	/** Ends every reaction now and restores each sprite's original colour and location. */
	void CancelHitReactions();

	[[nodiscard]] bool IsHitReactionActive(EBattleSide TargetSide) const;

	/** Total seconds of one reaction. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle|Hit Reaction", meta = (ClampMin = "0.05", UIMin = "0.05", Units = "s"))
	float DurationSeconds = 0.45f;

	/** Sprite colour while a flash is on; the sprite's own colour shows between flashes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle|Hit Reaction|Flash")
	FLinearColor FlashColor = FLinearColor(1.0f, 0.12f, 0.12f, 1.0f);

	/** Number of flashes spread evenly over the duration. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle|Hit Reaction|Flash", meta = (ClampMin = "0", UIMin = "0"))
	int32 FlashCount = 3;

	/** Largest sideways offset of the shake, in world units, along the sprite's width. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle|Hit Reaction|Shake", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float ShakeDistance = 18.0f;

	/** Number of full left-right swings over the duration; the swing fades out to rest. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle|Hit Reaction|Shake", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float ShakeSwings = 5.0f;

private:
	struct FActiveReaction
	{
		TWeakObjectPtr<UPaperFlipbookComponent> Sprite;
		FLinearColor BaseColor = FLinearColor::White;
		FVector BaseLocation = FVector::ZeroVector;
		float ElapsedSeconds = 0.0f;
		bool bActive = false;
	};

	[[nodiscard]] UPaperFlipbookComponent* FindFieldSprite(EBattleSide TargetSide) const;
	void ApplyReaction(const FActiveReaction& Reaction) const;
	void EndReaction(FActiveReaction& Reaction) const;
	[[nodiscard]] FActiveReaction& GetReaction(EBattleSide TargetSide);
	[[nodiscard]] const FActiveReaction& GetReaction(EBattleSide TargetSide) const;

	FActiveReaction Reactions[2];
};
