#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "BattleDebugMenuDesignerBuilder.generated.h"

/** Editor-only construction of the reproducible, Designer-authored debug controls. */
UCLASS()
class POKEMONSOLARUS_API UBattleDebugMenuDesignerBuilder final : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Battle|Debug|Editor")
	static bool Build(UObject* WidgetBlueprint, FString& OutError);

	UFUNCTION(BlueprintCallable, Category = "Battle|Debug|Editor")
	static bool Verify(UObject* WidgetBlueprint, FString& OutError);

	/** Applies the plain readable panel to the known generated tree once. */
	UFUNCTION(BlueprintCallable, Category = "Battle|Debug|Editor")
	static bool RefinePlainLayout(UObject* WidgetBlueprint, FString& OutError);

	/** Adds the travel control and authors white popup styles in the saved Designer tree. */
	UFUNCTION(BlueprintCallable, Category = "Battle|Debug|Editor")
	static bool AddStartBattleAndWhiteDropdowns(UObject* WidgetBlueprint, FString& OutError);
};
