#include "UI/BattleDebugMenuWidget.h"

#include "Components/Button.h"
#include "Components/ComboBoxString.h"
#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "UI/BattleDebugMenuLocalPlayerSubsystem.h"
#include "UI/BattleDebugMenuSettings.h"
#include "UI/BattleDebugPokemonSlotWidget.h"
#include "UI/BattleDebugReturnTravelOption.h"
#include "UI/BattleNextBattleDebugSubsystem.h"

UBattleDebugMenuWidget::UBattleDebugMenuWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
}

void UBattleDebugMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (!ensure(SideBox && Slot1 && Slot2 && Slot3 && Slot4 && Slot5 && Slot6
		&& StartBattleButton && SelfVsSelfButton && ClearButton && CloseButton && StatusText))
	{
		return;
	}
	Debug = GetGameInstance()
		? GetGameInstance()->GetSubsystem<UBattleNextBattleDebugSubsystem>() : nullptr;
	SideBox->OnSelectionChanged.AddUniqueDynamic(this, &ThisClass::OnSideChanged);
	StartBattleButton->OnClicked.AddUniqueDynamic(this, &ThisClass::OnStartBattleClicked);
	SelfVsSelfButton->OnClicked.AddUniqueDynamic(this, &ThisClass::OnSelfVsSelfClicked);
	ClearButton->OnClicked.AddUniqueDynamic(this, &ThisClass::OnClearClicked);
	CloseButton->OnClicked.AddUniqueDynamic(this, &ThisClass::OnCloseClicked);
	bRefreshing = true;
	SideBox->ClearOptions();
	SideBox->AddOption(TEXT("Player"));
	SideBox->AddOption(TEXT("Opponent AI"));
	SideBox->AddOption(TEXT("Opponent Player"));
	SideBox->RefreshOptions();
	SideBox->SetSelectedIndex(0);
	TArray<FName> SpeciesIds;
	FString Error;
	if (Debug && !Debug->TryGetSpeciesIds(SpeciesIds, Error))
	{
		SetStatus(Error);
	}
	for (int32 Index = 0; Index < 6; ++Index)
	{
		UBattleDebugPokemonSlotWidget* Panel = GetSlot(Index);
		Panel->InitializeSlot(Index + 1, Debug, SpeciesIds);
		Panel->OnSlotChanged.AddUniqueDynamic(this, &ThisClass::OnSlotChanged);
	}
	PlayerSheet.SetNum(6);
	OpponentAISheet.SetNum(6);
	OpponentPlayerSheet.SetNum(6);
	if (Debug)
	{
		FBattleDebugNextBattleSelection Armed;
		uint64 Revision = 0;
		if (Debug->Peek(Armed, Revision))
		{
			for (int32 Index = 0; Index < Armed.Player.Members.Num() && Index < 6; ++Index)
			{
				PlayerSheet[Index] = Armed.Player.Members[Index];
			}
			for (int32 Index = 0; Index < Armed.Opponent.Members.Num() && Index < 6; ++Index)
			{
				TArray<FBattleDebugPokemonChoice>& OpponentSheet =
					Armed.OpponentControl == EBattleDebugOpponentControl::Player
						? OpponentPlayerSheet : OpponentAISheet;
				OpponentSheet[Index] = Armed.Opponent.Members[Index];
			}
		}
		if (!Debug->GetLastStartupError().IsEmpty())
		{
			SetStatus(Debug->GetLastStartupError());
		}
	}
	ShowSheet();
	bRefreshing = false;
	if (StatusText->GetText().IsEmpty())
	{
		SetStatus(TEXT("Choose teams, then launch PvE or SvS."));
	}
}

FReply UBattleDebugMenuWidget::NativeOnKeyDown(const FGeometry& InGeometry,
	const FKeyEvent& InKeyEvent)
{
	const UBattleDebugMenuSettings* Settings = GetDefault<UBattleDebugMenuSettings>();
	if (InKeyEvent.GetKey() == EKeys::Escape
		|| (Settings && InKeyEvent.GetKey() == Settings->ToggleKey))
	{
		OnCloseClicked();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

UBattleDebugPokemonSlotWidget* UBattleDebugMenuWidget::GetSlot(const int32 Index) const
{
	switch (Index)
	{
	case 0: return Slot1;
	case 1: return Slot2;
	case 2: return Slot3;
	case 3: return Slot4;
	case 4: return Slot5;
	case 5: return Slot6;
	default: return nullptr;
	}
}

void UBattleDebugMenuWidget::SetStatus(const FString& Message)
{
	if (StatusText) StatusText->SetText(FText::FromString(Message));
}

bool UBattleDebugMenuWidget::SaveVisibleSheet(FString& OutError)
{
	TArray<FBattleDebugPokemonChoice>& Sheet = EditingSheet == 0
		? PlayerSheet : (EditingSheet == 1 ? OpponentAISheet : OpponentPlayerSheet);
	for (int32 Index = 0; Index < 6; ++Index)
	{
		UBattleDebugPokemonSlotWidget* Panel = GetSlot(Index);
		if (!Panel->CommitLevel(OutError)) return false;
		Sheet[Index] = Panel->GetChoice();
	}
	return true;
}

void UBattleDebugMenuWidget::ShowSheet()
{
	const TArray<FBattleDebugPokemonChoice>& Sheet = EditingSheet == 0
		? PlayerSheet : (EditingSheet == 1 ? OpponentAISheet : OpponentPlayerSheet);
	for (int32 Index = 0; Index < 6; ++Index)
	{
		GetSlot(Index)->SetChoice(Sheet[Index]);
	}
}

void UBattleDebugMenuWidget::BuildSelection(const EBattleDebugOpponentControl Control,
	FBattleDebugNextBattleSelection& OutSelection) const
{
	OutSelection.OpponentControl = Control;
	for (const FBattleDebugPokemonChoice& Choice : PlayerSheet)
	{
		if (!Choice.SpeciesFormId.IsNone()) OutSelection.Player.Members.Add(Choice);
	}
	const TArray<FBattleDebugPokemonChoice>& OpponentSheet =
		Control == EBattleDebugOpponentControl::Player ? OpponentPlayerSheet : OpponentAISheet;
	for (const FBattleDebugPokemonChoice& Choice : OpponentSheet)
	{
		if (!Choice.SpeciesFormId.IsNone()) OutSelection.Opponent.Members.Add(Choice);
	}
}

void UBattleDebugMenuWidget::OnSideChanged(FString SelectedItem, ESelectInfo::Type)
{
	if (bRefreshing) return;
	FString Error;
	if (!SaveVisibleSheet(Error))
	{
		bRefreshing = true;
		SideBox->SetSelectedOption(EditingSheet == 0 ? TEXT("Player")
			: (EditingSheet == 1 ? TEXT("Opponent AI") : TEXT("Opponent Player")));
		bRefreshing = false;
		SetStatus(Error);
		return;
	}
	EditingSheet = SelectedItem == TEXT("Opponent AI") ? 1
		: (SelectedItem == TEXT("Opponent Player") ? 2 : 0);
	ShowSheet();
	SetStatus(FString::Printf(TEXT("Editing %s team."), *SelectedItem));
}

void UBattleDebugMenuWidget::OnSlotChanged()
{
	if (bRefreshing) return;
	FString Error;
	if (!SaveVisibleSheet(Error))
	{
		SetStatus(Error);
		return;
	}
	for (int32 Index = 0; Index < 6; ++Index)
	{
		const FName SpeciesId = GetSlot(Index)->GetChoice().SpeciesFormId;
		if (SpeciesId.IsNone() || !Debug) continue;
		FString Summary;
		if (!Debug->TryGetSpeciesExclusionSummary(SpeciesId, Summary, Error))
		{
			SetStatus(Error);
			return;
		}
		if (!Summary.IsEmpty())
		{
			SetStatus(Summary);
			return;
		}
	}
	SetStatus(TEXT("Team sheet updated. PvE or SvS validates the chosen teams."));
}

void UBattleDebugMenuWidget::OnStartBattleClicked()
{
	StartBattle(EBattleDebugOpponentControl::AI);
}

void UBattleDebugMenuWidget::OnSelfVsSelfClicked()
{
	StartBattle(EBattleDebugOpponentControl::Player);
}

void UBattleDebugMenuWidget::StartBattle(const EBattleDebugOpponentControl Control)
{
	FString Error;
	if (!SaveVisibleSheet(Error))
	{
		SetStatus(Error);
		return;
	}
	FBattleDebugNextBattleSelection Selection;
	BuildSelection(Control, Selection);
	if (!Debug || !Debug->TryArm(Selection, Error))
	{
		SetStatus(Error.IsEmpty() ? TEXT("The debug catalog is unavailable.") : Error);
		return;
	}
	const UBattleDebugMenuSettings* Settings = GetDefault<UBattleDebugMenuSettings>();
	if (!Settings || Settings->BattleMap.IsNull()
		|| !Settings->BattleMap.ToSoftObjectPath().IsValid() || !GetWorld())
	{
		SetStatus(TEXT("The Battle map is unavailable in Project Settings."));
		return;
	}
	const TSoftObjectPtr<UWorld> Destination = Settings->BattleMap;
	UWorld* World = GetWorld();
	OnCloseClicked();
	UGameplayStatics::OpenLevelBySoftObjectPtr(
		World, Destination, true, BattleDebugReturnTravelOption::Value);
}

void UBattleDebugMenuWidget::OnClearClicked()
{
	if (Debug) Debug->Clear();
	PlayerSheet.SetNum(6);
	OpponentAISheet.SetNum(6);
	OpponentPlayerSheet.SetNum(6);
	for (FBattleDebugPokemonChoice& Choice : PlayerSheet) Choice = FBattleDebugPokemonChoice();
	for (FBattleDebugPokemonChoice& Choice : OpponentAISheet) Choice = FBattleDebugPokemonChoice();
	for (FBattleDebugPokemonChoice& Choice : OpponentPlayerSheet) Choice = FBattleDebugPokemonChoice();
	ShowSheet();
	SetStatus(TEXT("All team sheets and the pending setup are clear."));
}

void UBattleDebugMenuWidget::OnCloseClicked()
{
	if (ULocalPlayer* LocalPlayer = GetOwningLocalPlayer())
	{
		if (UBattleDebugMenuLocalPlayerSubsystem* Menu =
			LocalPlayer->GetSubsystem<UBattleDebugMenuLocalPlayerSubsystem>())
		{
			Menu->CloseMenu();
		}
	}
}
