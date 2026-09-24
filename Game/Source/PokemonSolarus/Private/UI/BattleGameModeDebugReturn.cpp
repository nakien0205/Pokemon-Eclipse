#include "UI/BattleGameMode.h"

#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "UI/BattleDebugMenuSettings.h"
#include "UI/BattleHUDWidget.h"
#include "UI/BattlePlayerController.h"

DEFINE_LOG_CATEGORY_STATIC(LogBattleGameModeDebugReturn, Log, All);

bool ABattleGameMode::TryReturnToStartTownAfterDebugBattle()
{
	if (!bDebugBattleReturnReady || bBattleRuntimeFailed)
	{
		return false;
	}
	ABattlePlayerController* Controller = BattlePlayerController.Get();
	UWorld* World = GetWorld();
	if (!IsValid(Controller) || !IsValid(World)
		|| !Controller->IsBattleHUDAvailable()
		|| BoundBattleHUD.Get() != Controller->GetBattleHUDWidget()
		|| !IsValid(BoundBattleHUD.Get())
		|| !BoundBattleHUD->IsPresentationVisible())
	{
		return false;
	}
	const UBattleDebugMenuSettings* Settings = GetDefault<UBattleDebugMenuSettings>();
	if (!Settings || Settings->ReturnMap.IsNull()
		|| !Settings->ReturnMap.ToSoftObjectPath().IsValid())
	{
		UE_LOG(LogBattleGameModeDebugReturn, Error,
			TEXT("The debug Battle return map is unavailable in Project Settings."));
		return true;
	}
	bDebugBattleReturnReady = false;
	UGameplayStatics::OpenLevelBySoftObjectPtr(World, Settings->ReturnMap);
	return true;
}
