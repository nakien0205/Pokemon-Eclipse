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

	/** Builds the separately editable slot-panel Designer asset. */
	UFUNCTION(BlueprintCallable, Category = "Battle|Debug|Editor")
	static bool BuildSlot(UObject* WidgetBlueprint, FString& OutError);

	/** Reuses the known debug-menu controls and lays out six slot-panel instances. */
	UFUNCTION(BlueprintCallable, Category = "Battle|Debug|Editor")
	static bool Redesign(UObject* WidgetBlueprint, UClass* SlotWidgetClass, FString& OutError);

	UFUNCTION(BlueprintCallable, Category = "Battle|Debug|Editor")
	static bool RepairDesignerGuids(UObject* WidgetBlueprint, FString& OutError);

	/** Expands the generated six-panel layout for readable 1080p preview. */
	UFUNCTION(BlueprintCallable, Category = "Battle|Debug|Editor")
	static bool RefineRedesign(UObject* WidgetBlueprint, FString& OutError);

	/** Combines search and scrolling controls and keeps an outlined sprite preview. */
	UFUNCTION(BlueprintCallable, Category = "Battle|Debug|Editor")
	static bool RefineSlotControls(UObject* WidgetBlueprint, FString& OutError);

	/** Keeps the Empty label inside the saved sprite outline. */
	UFUNCTION(BlueprintCallable, Category = "Battle|Debug|Editor")
	static bool FitEmptySpriteLabel(UObject* WidgetBlueprint, FString& OutError);

	/** Keeps Start Battle in the visible action row of the saved menu. */
	UFUNCTION(BlueprintCallable, Category = "Battle|Debug|Editor")
	static bool ShowStartBattleInActionRow(UObject* WidgetBlueprint, FString& OutError);

	/** Labels the existing launch PvE and adds an editable SvS button beside it. */
	UFUNCTION(BlueprintCallable, Category = "Battle|Debug|Editor")
	static bool AddSelfVsSelfLaunchButton(UObject* WidgetBlueprint, FString& OutError);

	/** Makes chosen search values readable on the light combined controls. */
	UFUNCTION(BlueprintCallable, Category = "Battle|Debug|Editor")
	static bool ImproveCombinedSearchContrast(UObject* WidgetBlueprint, FString& OutError);

	/** Authors an independently editable result row for live search. */
	UFUNCTION(BlueprintCallable, Category = "Battle|Debug|Editor")
	static bool BuildSearchOption(UObject* WidgetBlueprint, FString& OutError);

	/** Replaces the saved combo popups with a scrollable list beside each text field. */
	UFUNCTION(BlueprintCallable, Category = "Battle|Debug|Editor")
	static bool UpgradeLiveSearch(UObject* WidgetBlueprint, UClass* OptionClass,
		FString& OutError);

	/** Fits the live search arrows and panel background within the six-slot grid. */
	UFUNCTION(BlueprintCallable, Category = "Battle|Debug|Editor")
	static bool FitLiveSearchLayout(UObject* WidgetBlueprint, FString& OutError);
};
