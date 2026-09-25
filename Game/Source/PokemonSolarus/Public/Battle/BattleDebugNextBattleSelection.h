#pragma once

#include "CoreMinimal.h"
#include "BattleDebugNextBattleSelection.generated.h"

struct FBattleRuntimeScenarioTableRow;

UENUM(BlueprintType)
enum class EBattleDebugOpponentControl : uint8
{
	AI,
	Player
};

/** One editable Pokemon in the next local Battle only. */
USTRUCT(BlueprintType)
struct POKEMONSOLARUS_API FBattleDebugPokemonChoice
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|Debug")
	FName SpeciesFormId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|Debug", meta = (ClampMin = "1", ClampMax = "100"))
	int32 Level = 50;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|Debug")
	FName AbilityId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|Debug")
	FName MoveSlot1 = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|Debug")
	FName MoveSlot2 = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|Debug")
	FName MoveSlot3 = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|Debug")
	FName MoveSlot4 = NAME_None;
};

/** One side's ordered party for the next local Battle. */
USTRUCT(BlueprintType)
struct POKEMONSOLARUS_API FBattleDebugTeamChoice
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|Debug")
	TArray<FBattleDebugPokemonChoice> Members;
};

/** Debug-only inputs; no authoritative Battle state or presentation values. */
USTRUCT(BlueprintType)
struct POKEMONSOLARUS_API FBattleDebugNextBattleSelection
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|Debug")
	FBattleDebugTeamChoice Player;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|Debug")
	FBattleDebugTeamChoice Opponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|Debug")
	EBattleDebugOpponentControl OpponentControl = EBattleDebugOpponentControl::AI;
};

/** Pure shape validation and deterministic conversion to existing scenario arrays. */
namespace BattleDebugNextBattleSelection
{
	POKEMONSOLARUS_API bool TryValidateShape(
		const FBattleDebugNextBattleSelection& Selection,
		FString& OutError);

	POKEMONSOLARUS_API bool TryApplyToScenario(
		const FBattleDebugNextBattleSelection& Selection,
		FBattleRuntimeScenarioTableRow& InOutScenario,
		FString& OutError);
}
