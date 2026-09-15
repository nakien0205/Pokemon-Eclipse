#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "BattlePokemonFieldSpriteCatalog.generated.h"

class UPaperFlipbook;

/** Editor-authored default views for one species/form. */
USTRUCT(BlueprintType)
struct POKEMONSOLARUS_API FBattlePokemonFieldSpriteViews
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|Field")
	TObjectPtr<UPaperFlipbook> Front;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|Field")
	TObjectPtr<UPaperFlipbook> Back;
};

/** Maps authoritative species/form names to owner-editable field animations. */
UCLASS(BlueprintType)
class POKEMONSOLARUS_API UBattlePokemonFieldSpriteCatalog : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|Field")
	TMap<FName, FBattlePokemonFieldSpriteViews> DefaultSprites;
};
