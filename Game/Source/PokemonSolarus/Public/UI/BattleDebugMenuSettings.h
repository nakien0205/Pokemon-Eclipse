#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "InputCoreTypes.h"
#include "BattleDebugMenuSettings.generated.h"

class UBattleDebugMenuWidget;
class UWorld;

/** Project Settings -> Pokemon Solarus -> Next Battle Debug. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Next Battle Debug"))
class POKEMONSOLARUS_API UBattleDebugMenuSettings final : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UBattleDebugMenuSettings();
	virtual FName GetContainerName() const override;
	virtual FName GetCategoryName() const override;
	virtual FName GetSectionName() const override;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Input")
	FKey ToggleKey;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Widget")
	TSoftClassPtr<UBattleDebugMenuWidget> MenuWidgetClass;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Battle")
	TSoftObjectPtr<UWorld> BattleMap;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Battle")
	TSoftObjectPtr<UWorld> ReturnMap;
};
