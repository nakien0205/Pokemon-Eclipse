#pragma once

#include "Battle/BattleIdentifiers.h"
#include "CoreMinimal.h"
#include "BattlePokemonTransitionAudioSettings.generated.h"

class USoundBase;

/** Owner-editable, presentation-only audio assigned to semantic Pokemon transition cues. */
USTRUCT(BlueprintType)
struct POKEMONSOLARUS_API FBattlePokemonTransitionAudioSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transition SFX")
	TObjectPtr<USoundBase> BallThrowSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transition SFX")
	TObjectPtr<USoundBase> BallOpenSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transition SFX")
	TObjectPtr<USoundBase> MaterializationSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transition SFX")
	TObjectPtr<USoundBase> PokemonRevealSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pokemon Cries")
	TMap<FName, TObjectPtr<USoundBase>> PokemonCries;

	[[nodiscard]] USoundBase* FindPokemonCry(FSpeciesFormId SpeciesFormId) const;
};
