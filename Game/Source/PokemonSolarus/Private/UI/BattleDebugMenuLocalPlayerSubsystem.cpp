#include "UI/BattleDebugMenuLocalPlayerSubsystem.h"

#include "Blueprint/UserWidget.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "UI/BattleDebugMenuSettings.h"
#include "UI/BattleDebugMenuWidget.h"

DEFINE_LOG_CATEGORY_STATIC(LogBattleDebugMenuLocalPlayer, Log, All);

void UBattleDebugMenuLocalPlayerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	TickHandle = FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateUObject(this, &UBattleDebugMenuLocalPlayerSubsystem::Tick));
}

void UBattleDebugMenuLocalPlayerSubsystem::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
	CloseMenu();
	Super::Deinitialize();
}

bool UBattleDebugMenuLocalPlayerSubsystem::Tick(float)
{
	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	APlayerController* Controller = LocalPlayer
		? LocalPlayer->GetPlayerController(GetWorld()) : nullptr;
	if (MenuWidget)
	{
		if (!IsValid(OpenController.Get()) || OpenController.Get() != Controller
			|| !MenuWidget->IsInViewport())
		{
			CloseMenu();
		}
		return true;
	}
	const UBattleDebugMenuSettings* Settings = GetDefault<UBattleDebugMenuSettings>();
	if (IsValid(Controller) && Settings && Settings->ToggleKey.IsValid()
		&& Controller->WasInputKeyJustPressed(Settings->ToggleKey))
	{
		OpenMenu(*Controller);
	}
	return true;
}

void UBattleDebugMenuLocalPlayerSubsystem::OpenMenu(APlayerController& Controller)
{
	if (MenuWidget)
	{
		return;
	}
	const UBattleDebugMenuSettings* Settings = GetDefault<UBattleDebugMenuSettings>();
	UClass* WidgetClass = Settings ? Settings->MenuWidgetClass.LoadSynchronous() : nullptr;
	if (!WidgetClass || !WidgetClass->IsChildOf(UBattleDebugMenuWidget::StaticClass()))
	{
		UE_LOG(LogBattleDebugMenuLocalPlayer, Error,
			TEXT("The editable next-battle debug Widget Blueprint is unavailable."));
		return;
	}
	UBattleDebugMenuWidget* Widget = CreateWidget<UBattleDebugMenuWidget>(&Controller, WidgetClass);
	if (!Widget)
	{
		UE_LOG(LogBattleDebugMenuLocalPlayer, Error,
			TEXT("Could not create the next-battle debug widget."));
		return;
	}
	MenuWidget = Widget;
	OpenController = &Controller;
	bPreviousCursorVisible = Controller.bShowMouseCursor;
	Widget->AddToViewport(1000);
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(Widget->TakeWidget());
	Controller.SetInputMode(InputMode);
	Controller.bShowMouseCursor = true;
	Widget->SetKeyboardFocus();
}

void UBattleDebugMenuLocalPlayerSubsystem::CloseMenu()
{
	if (MenuWidget)
	{
		MenuWidget->RemoveFromParent();
		MenuWidget = nullptr;
	}
	if (APlayerController* Controller = OpenController.Get())
	{
		Controller->SetInputMode(FInputModeGameOnly());
		Controller->bShowMouseCursor = bPreviousCursorVisible;
	}
	OpenController.Reset();
}
