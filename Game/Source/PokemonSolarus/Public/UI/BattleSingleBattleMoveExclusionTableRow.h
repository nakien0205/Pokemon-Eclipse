#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "BattleSingleBattleMoveExclusionTableRow.generated.h"

/** A source-owned reason why a learned move cannot be selected in Single Battle. */
USTRUCT(BlueprintType)
struct POKEMONSOLARUS_API FBattleSingleBattleMoveExclusionTableRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle|Debug")
	FString Reason;
};
