#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "BattlePokemonTransitionSettings.generated.h"

/** Owner-editable timing copied into each Battle Pokemon transition coordinator. */
USTRUCT(BlueprintType)
struct POKEMONSOLARUS_API FBattlePokemonTransitionTimingPolicy
{
	GENERATED_BODY()

	/** Maximum normal-animation wait before the active line is forced fully readable. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Timing",
		meta = (ClampMin = "0.01", UIMin = "0.01", Units = "s"))
	float MessageReadableFallbackSeconds = 0.75f;

	/** Hold after a normal-animation line is readable before its next safe checkpoint. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Timing",
		meta = (ClampMin = "0.01", UIMin = "0.01", Units = "s"))
	float NormalCheckpointHoldSeconds = 0.35f;

	/** Absolute safety timeout for one normal transition line and checkpoint. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Timing",
		meta = (ClampMin = "0.01", UIMin = "0.01", Units = "s"))
	float NormalPhaseTimeoutSeconds = 3.0f;

	/** Animations-Off wait before the active line is forced fully readable. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Timing",
		meta = (ClampMin = "0.01", UIMin = "0.01", Units = "s"))
	float AnimationsOffReadableHoldSeconds = 0.20f;

	/** Animations-Off hold after readability before applying the next stable state. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Timing",
		meta = (ClampMin = "0.01", UIMin = "0.01", Units = "s"))
	float AnimationsOffCheckpointHoldSeconds = 0.15f;

	[[nodiscard]] bool IsValid(FString& OutError) const;
};

/** Project Settings -> Pokemon Solarus -> Battle Transition. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Battle Transition"))
class POKEMONSOLARUS_API UBattlePokemonTransitionSettings final
	: public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetContainerName() const override;
	virtual FName GetCategoryName() const override;
	virtual FName GetSectionName() const override;

	[[nodiscard]] bool TryGetValidatedTimingPolicy(
		FBattlePokemonTransitionTimingPolicy& OutPolicy,
		FString& OutError) const;
	[[nodiscard]] bool AreBattleAnimationsEnabled() const
	{
		return bBattleAnimationsEnabled;
	}

	/** Prototype owner switch for the normal and Animations-Off timing policies. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Behavior")
	bool bBattleAnimationsEnabled = true;

	UPROPERTY(Config, EditAnywhere, Category = "Timing", meta = (ShowOnlyInnerProperties))
	FBattlePokemonTransitionTimingPolicy Timing;
};
