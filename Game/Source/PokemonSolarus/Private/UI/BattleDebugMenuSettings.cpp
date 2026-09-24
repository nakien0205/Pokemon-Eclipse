#include "UI/BattleDebugMenuSettings.h"

#include "InputCoreTypes.h"

UBattleDebugMenuSettings::UBattleDebugMenuSettings()
{
	ToggleKey = EKeys::F8;
	MenuWidgetClass = TSoftClassPtr<UBattleDebugMenuWidget>(
		FSoftObjectPath(TEXT("/Game/UI/Debug/WBP_BattleDebugMenu.WBP_BattleDebugMenu_C")));
	BattleMap = TSoftObjectPtr<UWorld>(
		FSoftObjectPath(TEXT("/Game/Maps/FoundationMap.FoundationMap")));
	ReturnMap = TSoftObjectPtr<UWorld>(
		FSoftObjectPath(TEXT("/Game/Maps/Overworld/StartTown.StartTown")));
}

FName UBattleDebugMenuSettings::GetContainerName() const
{
	return FName(TEXT("Project"));
}

FName UBattleDebugMenuSettings::GetCategoryName() const
{
	return FName(TEXT("Pokemon Solarus"));
}

FName UBattleDebugMenuSettings::GetSectionName() const
{
	return FName(TEXT("Next Battle Debug"));
}
