#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "BattleMoveLearnsetTableRows.generated.h"

/** One USUM level-up acquisition in authored order. */
USTRUCT(BlueprintType)
struct POKEMONSOLARUS_API FBattleLevelUpMoveTableEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle|Learnset")
	int32 Level = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle|Learnset")
	int32 Order = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle|Learnset")
	FName MoveId = NAME_None;
};

/** One USUM evolution acquisition in authored order. */
USTRUCT(BlueprintType)
struct POKEMONSOLARUS_API FBattleEvolutionMoveTableEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle|Learnset")
	int32 Order = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle|Learnset")
	FName MoveId = NAME_None;
};

/** Cooked, read-only projection of one editable USUM learnset source row. */
USTRUCT(BlueprintType)
struct POKEMONSOLARUS_API FBattleMoveLearnsetTableRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle|Learnset")
	FName SpeciesFormId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle|Learnset")
	FName RulesetId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle|Learnset")
	TArray<FBattleLevelUpMoveTableEntry> LevelUpMoves;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle|Learnset")
	TArray<FBattleEvolutionMoveTableEntry> EvolutionMoves;
};
