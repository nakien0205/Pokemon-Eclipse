#include "UI/BattleDebugMenuWidget.h"

#include "Components/Button.h"
#include "Components/ComboBoxString.h"
#include "Components/SpinBox.h"
#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "UI/BattleDebugReturnTravelOption.h"
#include "UI/BattleDebugMenuLocalPlayerSubsystem.h"
#include "UI/BattleDebugMenuSettings.h"
#include "UI/BattleNextBattleDebugSubsystem.h"

UBattleDebugMenuWidget::UBattleDebugMenuWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
}

void UBattleDebugMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (!ensure(SideBox && MemberBox && SpeciesBox && LevelBox && AbilityBox
		&& Move1Box && Move2Box && Move3Box && Move4Box && AddButton
		&& RemoveButton && ArmButton && StartBattleButton && ClearButton
		&& CloseButton && StatusText))
	{
		return;
	}
	Debug = GetGameInstance() ? GetGameInstance()->GetSubsystem<UBattleNextBattleDebugSubsystem>() : nullptr;
	SideBox->OnSelectionChanged.AddUniqueDynamic(this, &UBattleDebugMenuWidget::OnSideChanged);
	MemberBox->OnSelectionChanged.AddUniqueDynamic(this, &UBattleDebugMenuWidget::OnMemberChanged);
	SpeciesBox->OnSelectionChanged.AddUniqueDynamic(this, &UBattleDebugMenuWidget::OnSpeciesChanged);
	LevelBox->OnValueChanged.AddUniqueDynamic(this, &UBattleDebugMenuWidget::OnLevelChanged);
	AbilityBox->OnSelectionChanged.AddUniqueDynamic(this, &UBattleDebugMenuWidget::OnAbilityChanged);
	Move1Box->OnSelectionChanged.AddUniqueDynamic(this, &UBattleDebugMenuWidget::OnMove1Changed);
	Move2Box->OnSelectionChanged.AddUniqueDynamic(this, &UBattleDebugMenuWidget::OnMove2Changed);
	Move3Box->OnSelectionChanged.AddUniqueDynamic(this, &UBattleDebugMenuWidget::OnMove3Changed);
	Move4Box->OnSelectionChanged.AddUniqueDynamic(this, &UBattleDebugMenuWidget::OnMove4Changed);
	AddButton->OnClicked.AddUniqueDynamic(this, &UBattleDebugMenuWidget::OnAddClicked);
	RemoveButton->OnClicked.AddUniqueDynamic(this, &UBattleDebugMenuWidget::OnRemoveClicked);
	ArmButton->OnClicked.AddUniqueDynamic(this, &UBattleDebugMenuWidget::OnArmClicked);
	StartBattleButton->OnClicked.AddUniqueDynamic(this, &UBattleDebugMenuWidget::OnStartBattleClicked);
	ClearButton->OnClicked.AddUniqueDynamic(this, &UBattleDebugMenuWidget::OnClearClicked);
	CloseButton->OnClicked.AddUniqueDynamic(this, &UBattleDebugMenuWidget::OnCloseClicked);

	bRefreshing = true;
	SideBox->ClearOptions();
	SideBox->AddOption(TEXT("Player"));
	SideBox->AddOption(TEXT("Opponent"));
	SideBox->SetSelectedOption(TEXT("Player"));
	SpeciesBox->ClearOptions();
	SpeciesBox->AddOption(TEXT("(choose species)"));
	if (UBattleNextBattleDebugSubsystem* Catalog = Debug.Get())
	{
		TArray<FName> SpeciesIds;
		FString Error;
		if (Catalog->TryGetSpeciesIds(SpeciesIds, Error))
		{
			for (const FName Id : SpeciesIds)
			{
				const FString Option = LabeledId(Catalog->GetSpeciesLabel(Id), Id);
				SpeciesOptions.Add(Option, Id);
				SpeciesBox->AddOption(Option);
			}
		}
		else
		{
			SetStatus(Error);
		}
		uint64 Revision = 0;
		Catalog->Peek(Draft, Revision);
		if (!Catalog->GetLastStartupError().IsEmpty())
		{
			SetStatus(Catalog->GetLastStartupError());
		}
	}
	bRefreshing = false;
	RefreshMemberControls();
	if (StatusText->GetText().IsEmpty())
	{
		SetStatus(TEXT("Add one Pokemon to each team, Arm, then press Start Battle."));
	}
}

FReply UBattleDebugMenuWidget::NativeOnKeyDown(
	const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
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

FBattleDebugTeamChoice& UBattleDebugMenuWidget::CurrentTeam()
{
	return bEditingOpponent ? Draft.Opponent : Draft.Player;
}

FBattleDebugPokemonChoice* UBattleDebugMenuWidget::CurrentMember()
{
	TArray<FBattleDebugPokemonChoice>& Members = CurrentTeam().Members;
	return Members.IsValidIndex(CurrentMemberIndex) ? &Members[CurrentMemberIndex] : nullptr;
}

FString UBattleDebugMenuWidget::LabeledId(const FString& Label, const FName Id)
{
	return FString::Printf(TEXT("%s [%s]"), *Label, *Id.ToString());
}

FString UBattleDebugMenuWidget::FindOptionForId(
	const TMap<FString, FName>& Options, const FName Id)
{
	for (const TPair<FString, FName>& Option : Options)
	{
		if (Option.Value == Id)
		{
			return Option.Key;
		}
	}
	return FString();
}

void UBattleDebugMenuWidget::RefreshMemberControls()
{
	bRefreshing = true;
	MemberBox->ClearOptions();
	for (int32 Index = 0; Index < CurrentTeam().Members.Num(); ++Index)
	{
		MemberBox->AddOption(FString::FromInt(Index + 1));
	}
	CurrentMemberIndex = FMath::Clamp(CurrentMemberIndex, 0,
		FMath::Max(0, CurrentTeam().Members.Num() - 1));
	if (!CurrentTeam().Members.IsEmpty())
	{
		MemberBox->SetSelectedOption(FString::FromInt(CurrentMemberIndex + 1));
	}
	if (FBattleDebugPokemonChoice* Choice = CurrentMember())
	{
		SpeciesBox->SetSelectedOption(FindOptionForId(SpeciesOptions, Choice->SpeciesFormId));
		LevelBox->SetValue(Choice->Level);
	}
	else
	{
		SpeciesBox->SetSelectedOption(TEXT("(choose species)"));
		LevelBox->SetValue(50.f);
	}
	RefreshSpeciesDependentControls();
	bRefreshing = false;
}

void UBattleDebugMenuWidget::RefreshSpeciesDependentControls()
{
	AbilityOptions.Reset();
	MoveOptions.Reset();
	AbilityBox->ClearOptions();
	AbilityBox->AddOption(TEXT("(choose ability)"));
	UComboBoxString* MoveBoxes[] = {Move1Box, Move2Box, Move3Box, Move4Box};
	for (UComboBoxString* Box : MoveBoxes)
	{
		Box->ClearOptions();
		Box->AddOption(TEXT("(blank)"));
	}
	FBattleDebugPokemonChoice* Choice = CurrentMember();
	UBattleNextBattleDebugSubsystem* Catalog = Debug.Get();
	if (!Choice || !Catalog)
	{
		AbilityBox->SetSelectedOption(TEXT("(choose ability)"));
		for (UComboBoxString* Box : MoveBoxes)
		{
			Box->SetSelectedOption(TEXT("(blank)"));
		}
		return;
	}
	TArray<FName> Ids;
	FString Reason;
	if (Catalog->TryGetRegularAbilities(Choice->SpeciesFormId, Ids, Reason))
	{
		for (const FName Id : Ids)
		{
			const FString Option = LabeledId(Id.ToString(), Id);
			AbilityOptions.Add(Option, Id);
			AbilityBox->AddOption(Option);
		}
	}
	const FString AbilityOption = FindOptionForId(AbilityOptions, Choice->AbilityId);
	AbilityBox->SetSelectedOption(AbilityOption.IsEmpty()
		? TEXT("(choose ability)") : AbilityOption);
	Ids.Reset();
	if (Catalog->TryGetEligibleMoves(Choice->SpeciesFormId, Ids, Reason))
	{
		for (const FName Id : Ids)
		{
			const FString Option = LabeledId(Catalog->GetMoveLabel(Id), Id);
			MoveOptions.Add(Option, Id);
			for (UComboBoxString* Box : MoveBoxes)
			{
				Box->AddOption(Option);
			}
		}
	}
	else
	{
		SetStatus(Reason);
	}
	const FName Moves[] = {
		Choice->MoveSlot1, Choice->MoveSlot2, Choice->MoveSlot3, Choice->MoveSlot4};
	for (int32 MoveSlotIndex = 0; MoveSlotIndex < 4; ++MoveSlotIndex)
	{
		const FString Option = FindOptionForId(MoveOptions, Moves[MoveSlotIndex]);
		MoveBoxes[MoveSlotIndex]->SetSelectedOption(Option.IsEmpty() ? TEXT("(blank)") : Option);
	}
}

void UBattleDebugMenuWidget::SetStatus(const FString& Message)
{
	if (StatusText)
	{
		StatusText->SetText(FText::FromString(Message));
	}
}

void UBattleDebugMenuWidget::OnSideChanged(FString SelectedItem, ESelectInfo::Type)
{
	if (bRefreshing) return;
	bEditingOpponent = SelectedItem == TEXT("Opponent");
	CurrentMemberIndex = 0;
	RefreshMemberControls();
}

void UBattleDebugMenuWidget::OnMemberChanged(FString SelectedItem, ESelectInfo::Type)
{
	if (bRefreshing) return;
	CurrentMemberIndex = FCString::Atoi(*SelectedItem) - 1;
	RefreshMemberControls();
}

void UBattleDebugMenuWidget::OnSpeciesChanged(FString SelectedItem, ESelectInfo::Type)
{
	if (bRefreshing) return;
	if (FBattleDebugPokemonChoice* Choice = CurrentMember())
	{
		Choice->SpeciesFormId = SpeciesOptions.FindRef(SelectedItem);
		Choice->AbilityId = NAME_None;
		Choice->MoveSlot1 = NAME_None;
		Choice->MoveSlot2 = NAME_None;
		Choice->MoveSlot3 = NAME_None;
		Choice->MoveSlot4 = NAME_None;
		bRefreshing = true;
		RefreshSpeciesDependentControls();
		bRefreshing = false;
		SetStatus(TEXT("Species changed. Choose a regular ability and at least one supported USUM move."));
	}
}

void UBattleDebugMenuWidget::OnLevelChanged(float NewValue)
{
	if (!bRefreshing)
	{
		if (FBattleDebugPokemonChoice* Choice = CurrentMember())
		{
			Choice->Level = FMath::Clamp(FMath::RoundToInt(NewValue), 1, 100);
		}
	}
}

void UBattleDebugMenuWidget::OnAbilityChanged(FString SelectedItem, ESelectInfo::Type)
{
	if (!bRefreshing)
	{
		if (FBattleDebugPokemonChoice* Choice = CurrentMember())
		{
			Choice->AbilityId = AbilityOptions.FindRef(SelectedItem);
		}
	}
}

void UBattleDebugMenuWidget::SetMoveSlot(const int32 MoveSlotIndex, const FString& SelectedItem)
{
	if (bRefreshing) return;
	if (FBattleDebugPokemonChoice* Choice = CurrentMember())
	{
		const FName Id = MoveOptions.FindRef(SelectedItem);
		switch (MoveSlotIndex)
		{
		case 0: Choice->MoveSlot1 = Id; break;
		case 1: Choice->MoveSlot2 = Id; break;
		case 2: Choice->MoveSlot3 = Id; break;
		case 3: Choice->MoveSlot4 = Id; break;
		default: break;
		}
	}
}

void UBattleDebugMenuWidget::OnMove1Changed(FString Item, ESelectInfo::Type) { SetMoveSlot(0, Item); }
void UBattleDebugMenuWidget::OnMove2Changed(FString Item, ESelectInfo::Type) { SetMoveSlot(1, Item); }
void UBattleDebugMenuWidget::OnMove3Changed(FString Item, ESelectInfo::Type) { SetMoveSlot(2, Item); }
void UBattleDebugMenuWidget::OnMove4Changed(FString Item, ESelectInfo::Type) { SetMoveSlot(3, Item); }

void UBattleDebugMenuWidget::OnAddClicked()
{
	UBattleNextBattleDebugSubsystem* Catalog = Debug.Get();
	if (!Catalog || CurrentTeam().Members.Num() >= 6)
	{
		SetStatus(TEXT("A team can contain at most six Pokemon."));
		return;
	}
	TArray<FName> SpeciesIds;
	FString Error;
	if (!Catalog->TryGetSpeciesIds(SpeciesIds, Error))
	{
		SetStatus(Error);
		return;
	}
	FBattleDebugPokemonChoice Choice;
	for (const FName Id : SpeciesIds)
	{
		TArray<FName> Moves;
		TArray<FName> Abilities;
		if (Catalog->TryGetEligibleMoves(Id, Moves, Error)
			&& Catalog->TryGetRegularAbilities(Id, Abilities, Error))
		{
			Choice.SpeciesFormId = Id;
			Choice.AbilityId = Abilities[0];
			Choice.MoveSlot1 = Moves[0];
			break;
		}
	}
	if (Choice.SpeciesFormId.IsNone())
	{
		SetStatus(TEXT("No species currently has a supported USUM move."));
		return;
	}
	CurrentMemberIndex = CurrentTeam().Members.Add(Choice);
	RefreshMemberControls();
	SetStatus(TEXT("Pokemon added. Edit its fields, then Arm when both teams are ready."));
}

void UBattleDebugMenuWidget::OnRemoveClicked()
{
	if (!CurrentTeam().Members.IsValidIndex(CurrentMemberIndex))
	{
		SetStatus(TEXT("Choose a Pokemon to remove."));
		return;
	}
	CurrentTeam().Members.RemoveAt(CurrentMemberIndex);
	RefreshMemberControls();
	SetStatus(TEXT("Pokemon removed from this draft. Arm to use the updated teams."));
}

void UBattleDebugMenuWidget::OnArmClicked()
{
	UBattleNextBattleDebugSubsystem* Catalog = Debug.Get();
	FString Error;
	if (Catalog && Catalog->TryArm(Draft, Error))
	{
		SetStatus(TEXT("Setup armed. Press Start Battle to enter the Battle map."));
	}
	else
	{
		SetStatus(Error.IsEmpty() ? TEXT("The debug catalog is unavailable.") : Error);
	}
}

void UBattleDebugMenuWidget::OnStartBattleClicked()
{
	UBattleNextBattleDebugSubsystem* Catalog = Debug.Get();
	if (!Catalog || !Catalog->HasArmedSelection())
	{
		SetStatus(TEXT("Add a valid Pokemon to each team and press Arm next Battle first."));
		return;
	}
	const UBattleDebugMenuSettings* Settings = GetDefault<UBattleDebugMenuSettings>();
	if (!Settings || Settings->BattleMap.IsNull()
		|| !Settings->BattleMap.ToSoftObjectPath().IsValid()
		|| !GetWorld())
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
	if (UBattleNextBattleDebugSubsystem* Catalog = Debug.Get())
	{
		Catalog->Clear();
	}
	Draft = FBattleDebugNextBattleSelection();
	CurrentMemberIndex = 0;
	RefreshMemberControls();
	SetStatus(TEXT("The next-Battle selection is clear."));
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
