#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "BattleDebugMenuLocalPlayerSubsystem.generated.h"

class APlayerController;
class UBattleDebugMenuWidget;

/** Map-independent toggle and widget lifetime for one local player. */
UCLASS()
class POKEMONSOLARUS_API UBattleDebugMenuLocalPlayerSubsystem final : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	void CloseMenu();
	bool IsMenuOpen() const { return MenuWidget != nullptr; }

private:
	bool Tick(float DeltaSeconds);
	void OpenMenu(APlayerController& Controller);

	FTSTicker::FDelegateHandle TickHandle;

	UPROPERTY(Transient)
	TObjectPtr<UBattleDebugMenuWidget> MenuWidget;

	TWeakObjectPtr<APlayerController> OpenController;
	bool bPreviousCursorVisible = false;
};
