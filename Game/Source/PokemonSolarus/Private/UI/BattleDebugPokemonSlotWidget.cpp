#include "UI/BattleDebugPokemonSlotWidget.h"

#include "BattlePokemonIconResolver.h"
#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "InputCoreTypes.h"
#include "String/LexFromString.h"
#include "UI/BattleNextBattleDebugSubsystem.h"
#include "UI/BattleDebugSearchOptionWidget.h"

namespace BattleDebugPokemonSlotWidgetPrivate
{
	FString DisplayId(const FName Id)
	{
		FString Name = Id.ToString();
		FString Prefix;
		if (Name.Split(TEXT("."), &Prefix, &Name))
		{
			return Name;
		}
		return Id.ToString();
	}
}

void UBattleDebugPokemonSlotWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (!ensure(SlotTitle && SpeciesSprite && EmptySpriteText && LevelInput
		&& SpeciesSearch && SpeciesArrow && AbilitySearch && AbilityArrow
		&& Move1Search && Move1Arrow && Move2Search && Move2Arrow
		&& Move3Search && Move3Arrow && Move4Search && Move4Arrow
		&& SlotOverlay && SearchPopupSize && SearchResults && SearchOptionTemplate
		&& DeleteButton))
	{
		return;
	}
	SpeciesSearch->OnTextChanged.AddUniqueDynamic(this, &ThisClass::OnSpeciesSearch);
	AbilitySearch->OnTextChanged.AddUniqueDynamic(this, &ThisClass::OnAbilitySearch);
	Move1Search->OnTextChanged.AddUniqueDynamic(this, &ThisClass::OnMove1Search);
	Move2Search->OnTextChanged.AddUniqueDynamic(this, &ThisClass::OnMove2Search);
	Move3Search->OnTextChanged.AddUniqueDynamic(this, &ThisClass::OnMove3Search);
	Move4Search->OnTextChanged.AddUniqueDynamic(this, &ThisClass::OnMove4Search);
	SpeciesArrow->OnClicked.AddUniqueDynamic(this, &ThisClass::OnSpeciesArrow);
	AbilityArrow->OnClicked.AddUniqueDynamic(this, &ThisClass::OnAbilityArrow);
	Move1Arrow->OnClicked.AddUniqueDynamic(this, &ThisClass::OnMove1Arrow);
	Move2Arrow->OnClicked.AddUniqueDynamic(this, &ThisClass::OnMove2Arrow);
	Move3Arrow->OnClicked.AddUniqueDynamic(this, &ThisClass::OnMove3Arrow);
	Move4Arrow->OnClicked.AddUniqueDynamic(this, &ThisClass::OnMove4Arrow);
	SearchOptionClass = SearchOptionTemplate->GetClass();
	if (SearchPopupMaxHeight <= 0.f)
	{
		SearchPopupMaxHeight = SearchPopupSize->GetHeightOverride();
	}
	SearchResults->RemoveChild(SearchOptionTemplate);
	CloseOptions();
	LevelInput->OnTextCommitted.AddUniqueDynamic(this, &ThisClass::OnLevelCommitted);
	DeleteButton->OnClicked.AddUniqueDynamic(this, &ThisClass::OnDelete);
}

void UBattleDebugPokemonSlotWidget::NativeTick(const FGeometry& MyGeometry,
	const float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (OpenField != ESearchField::None
		&& !SearchFor(OpenField)->HasKeyboardFocus()
		&& !SearchPopupSize->IsHovered())
	{
		CloseOptions();
	}
}

FReply UBattleDebugPokemonSlotWidget::NativeOnPreviewKeyDown(
	const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (OpenField != ESearchField::None && SearchFor(OpenField)->HasKeyboardFocus())
	{
		const FKey Key = InKeyEvent.GetKey();
		if (Key == EKeys::Down || Key == EKeys::Up)
		{
			MoveKeyboardHighlight(Key == EKeys::Down ? 1 : -1);
			return FReply::Handled();
		}
		if (Key == EKeys::Enter && KeyboardHighlightedIndex != INDEX_NONE)
		{
			if (const UBattleDebugSearchOptionWidget* Row =
				Cast<UBattleDebugSearchOptionWidget>(
					SearchResults->GetChildAt(KeyboardHighlightedIndex)))
			{
				OnOptionChosen(Row->GetOptionId());
				return FReply::Handled();
			}
		}
	}
	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

void UBattleDebugPokemonSlotWidget::InitializeSlot(const int32 InSlotNumber,
	UBattleNextBattleDebugSubsystem* InCatalog, const TArray<FName>& SpeciesIds)
{
	SlotNumber = InSlotNumber;
	Catalog = InCatalog;
	SpeciesOptions.Reset();
	if (Catalog)
	{
		for (const FName Id : SpeciesIds)
		{
			const FString Label = Catalog->GetSpeciesLabel(Id);
			SpeciesOptions.Add(FString::Printf(TEXT("%s [%s]"), *Label, *Id.ToString()), Id);
		}
	}
	Refresh();
}

void UBattleDebugPokemonSlotWidget::SetChoice(const FBattleDebugPokemonChoice& InChoice)
{
	CloseOptions();
	Choice = InChoice;
	Refresh();
}

FString UBattleDebugPokemonSlotWidget::LabelFor(const TMap<FString, FName>& Options,
	const FName Id)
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

void UBattleDebugPokemonSlotWidget::RefreshSpeciesDependentOptions()
{
	AbilityOptions.Reset();
	MoveOptions.Reset();
	if (!Choice.SpeciesFormId.IsNone() && Catalog)
	{
		TArray<FName> Ids;
		FString Reason;
		if (Catalog->TryGetRegularAbilities(Choice.SpeciesFormId, Ids, Reason))
		{
			for (const FName Id : Ids)
			{
				AbilityOptions.Add(BattleDebugPokemonSlotWidgetPrivate::DisplayId(Id), Id);
			}
		}
		Ids.Reset();
		if (Catalog->TryGetEligibleMoves(Choice.SpeciesFormId, Ids, Reason))
		{
			for (const FName Id : Ids)
			{
				MoveOptions.Add(Catalog->GetMoveLabel(Id), Id);
			}
		}
	}
	const bool bOccupied = !Choice.SpeciesFormId.IsNone();
	AbilitySearch->SetIsEnabled(bOccupied);
	AbilityArrow->SetIsEnabled(bOccupied);
	for (UEditableTextBox* Search : {Move1Search.Get(), Move2Search.Get(),
		Move3Search.Get(), Move4Search.Get()})
	{
		Search->SetIsEnabled(bOccupied);
	}
	for (UButton* Arrow : {Move1Arrow.Get(), Move2Arrow.Get(),
		Move3Arrow.Get(), Move4Arrow.Get()})
	{
		Arrow->SetIsEnabled(bOccupied);
	}
}

void UBattleDebugPokemonSlotWidget::Refresh()
{
	if (!SlotTitle || !SpeciesArrow)
	{
		return;
	}
	bRefreshing = true;
	SlotTitle->SetText(FText::FromString(FString::Printf(TEXT("Pokemon %d"), SlotNumber)));
	SpeciesSearch->SetText(FText::FromString(LabelFor(SpeciesOptions, Choice.SpeciesFormId)));
	LevelInput->SetText(FText::AsNumber(Choice.Level));
	LevelInput->SetIsEnabled(!Choice.SpeciesFormId.IsNone());
	DeleteButton->SetIsEnabled(!Choice.SpeciesFormId.IsNone());
	RefreshSpeciesDependentOptions();
	AbilitySearch->SetText(FText::FromString(LabelFor(AbilityOptions, Choice.AbilityId)));
	const FName Moves[] = {Choice.MoveSlot1, Choice.MoveSlot2, Choice.MoveSlot3, Choice.MoveSlot4};
	UEditableTextBox* MoveSearches[] = {Move1Search, Move2Search, Move3Search, Move4Search};
	for (int32 Index = 0; Index < 4; ++Index)
	{
		MoveSearches[Index]->SetText(FText::FromString(LabelFor(MoveOptions, Moves[Index])));
	}
	UTexture2D* Icon = BattlePokemonIconResolver::ResolvePokemonIcon(Choice.SpeciesFormId);
	SpeciesSprite->SetBrushFromTexture(Icon, true);
	if (Icon)
	{
		const float Width = static_cast<float>(Icon->GetSizeX());
		const float Height = static_cast<float>(Icon->GetSizeY());
		const float Scale = 64.f / FMath::Max(Width, Height);
		SpeciesSprite->SetDesiredSizeOverride(FVector2D(Width * Scale, Height * Scale));
	}
	SpeciesSprite->SetVisibility(Icon ? ESlateVisibility::HitTestInvisible
		: ESlateVisibility::Collapsed);
	EmptySpriteText->SetVisibility(Choice.SpeciesFormId.IsNone()
		? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	bRefreshing = false;
}

bool UBattleDebugPokemonSlotWidget::CommitLevel(FString& OutError)
{
	if (!IsOccupied())
	{
		return true;
	}
	const FString Value = LevelInput->GetText().ToString().TrimStartAndEnd();
	int32 ParsedLevel = 0;
	if (!LexTryParseString(ParsedLevel, *Value) || ParsedLevel < 1 || ParsedLevel > 100)
	{
		OutError = FString::Printf(TEXT("Pokemon %d needs a whole-number level from 1 to 100."),
			SlotNumber);
		return false;
	}
	Choice.Level = ParsedLevel;
	return true;
}

void UBattleDebugPokemonSlotWidget::BroadcastChange()
{
	OnSlotChanged.Broadcast();
}

UEditableTextBox* UBattleDebugPokemonSlotWidget::SearchFor(const ESearchField Field) const
{
	switch (Field)
	{
	case ESearchField::Species: return SpeciesSearch;
	case ESearchField::Ability: return AbilitySearch;
	case ESearchField::Move1: return Move1Search;
	case ESearchField::Move2: return Move2Search;
	case ESearchField::Move3: return Move3Search;
	case ESearchField::Move4: return Move4Search;
	default: return nullptr;
	}
}

const TMap<FString, FName>& UBattleDebugPokemonSlotWidget::OptionsFor(
	const ESearchField Field) const
{
	if (Field == ESearchField::Ability) return AbilityOptions;
	if (Field >= ESearchField::Move1) return MoveOptions;
	return SpeciesOptions;
}

FName UBattleDebugPokemonSlotWidget::SelectedFor(const ESearchField Field) const
{
	switch (Field)
	{
	case ESearchField::Species: return Choice.SpeciesFormId;
	case ESearchField::Ability: return Choice.AbilityId;
	case ESearchField::Move1: return Choice.MoveSlot1;
	case ESearchField::Move2: return Choice.MoveSlot2;
	case ESearchField::Move3: return Choice.MoveSlot3;
	case ESearchField::Move4: return Choice.MoveSlot4;
	default: return NAME_None;
	}
}

void UBattleDebugPokemonSlotWidget::CloseOptions()
{
	OpenField = ESearchField::None;
	KeyboardHighlightedIndex = INDEX_NONE;
	if (SearchPopupSize) SearchPopupSize->SetVisibility(ESlateVisibility::Collapsed);
}

void UBattleDebugPokemonSlotWidget::MoveKeyboardHighlight(const int32 Direction)
{
	const int32 Count = SearchResults->GetChildrenCount();
	if (Count == 0) return;
	KeyboardHighlightedIndex = KeyboardHighlightedIndex == INDEX_NONE
		? (Direction > 0 ? 0 : Count - 1)
		: (KeyboardHighlightedIndex + Direction + Count) % Count;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		if (UBattleDebugSearchOptionWidget* Row =
			Cast<UBattleDebugSearchOptionWidget>(SearchResults->GetChildAt(Index)))
		{
			Row->SetKeyboardHighlighted(Index == KeyboardHighlightedIndex);
		}
	}
	SearchResults->ScrollWidgetIntoView(
		SearchResults->GetChildAt(KeyboardHighlightedIndex), false);
}

void UBattleDebugPokemonSlotWidget::ShowOptions(const ESearchField Field,
	const FString& Prefix)
{
	if (bRefreshing || !SearchOptionClass || !SearchResults || !SearchFor(Field)) return;
	KeyboardHighlightedIndex = INDEX_NONE;
	SearchResults->ClearChildren();
	TArray<FString> Labels;
	OptionsFor(Field).GetKeys(Labels);
	Labels.Sort();
	if (Field >= ESearchField::Move1 && Prefix.IsEmpty())
	{
		Labels.Insert(TEXT("(blank)"), 0);
	}
	for (const FString& Label : Labels)
	{
		if (!Prefix.IsEmpty() && !Label.StartsWith(Prefix, ESearchCase::IgnoreCase))
		{
			continue;
		}
		UBattleDebugSearchOptionWidget* Row = NewObject<UBattleDebugSearchOptionWidget>(
			this, SearchOptionClass);
		if (!Row || !Row->Initialize()) continue;
		Row->SetOption(Label, OptionsFor(Field).FindRef(Label));
		Row->OnChosen.AddUniqueDynamic(this, &ThisClass::OnOptionChosen);
		SearchResults->AddChild(Row);
	}
	if (SearchResults->GetChildrenCount() == 0)
	{
		CloseOptions();
		return;
	}
	const float Height = FMath::Min(SearchPopupMaxHeight,
		SearchRowHeight * SearchResults->GetChildrenCount() + 4.f);
	SearchPopupSize->SetHeightOverride(Height);
	const FGeometry& Root = SlotOverlay->GetCachedGeometry();
	const FGeometry& Search = SearchFor(Field)->GetCachedGeometry();
	const FVector2D TopLeft = Root.AbsoluteToLocal(Search.GetAbsolutePosition());
	const float Below = TopLeft.Y + Search.GetLocalSize().Y;
	const float Y = Below + Height <= Root.GetLocalSize().Y
		? Below : FMath::Max(0.f, TopLeft.Y - Height);
	SearchPopupSize->SetRenderTranslation(FVector2D(TopLeft.X, Y));
	SearchPopupSize->SetVisibility(ESlateVisibility::Visible);
	OpenField = Field;
}

void UBattleDebugPokemonSlotWidget::OpenAllOptions(const ESearchField Field)
{
	UEditableTextBox* Search = SearchFor(Field);
	if (!Search) return;
	ShowOptions(Field, TEXT(""));
	Search->SetKeyboardFocus();
}

void UBattleDebugPokemonSlotWidget::OnSpeciesSearch(const FText& Text)
{ ShowOptions(ESearchField::Species, Text.ToString()); }
void UBattleDebugPokemonSlotWidget::OnAbilitySearch(const FText& Text)
{ ShowOptions(ESearchField::Ability, Text.ToString()); }
void UBattleDebugPokemonSlotWidget::OnMove1Search(const FText& Text)
{ ShowOptions(ESearchField::Move1, Text.ToString()); }
void UBattleDebugPokemonSlotWidget::OnMove2Search(const FText& Text)
{ ShowOptions(ESearchField::Move2, Text.ToString()); }
void UBattleDebugPokemonSlotWidget::OnMove3Search(const FText& Text)
{ ShowOptions(ESearchField::Move3, Text.ToString()); }
void UBattleDebugPokemonSlotWidget::OnMove4Search(const FText& Text)
{ ShowOptions(ESearchField::Move4, Text.ToString()); }

void UBattleDebugPokemonSlotWidget::OnSpeciesArrow()
{ OpenAllOptions(ESearchField::Species); }
void UBattleDebugPokemonSlotWidget::OnAbilityArrow()
{ OpenAllOptions(ESearchField::Ability); }
void UBattleDebugPokemonSlotWidget::OnMove1Arrow()
{ OpenAllOptions(ESearchField::Move1); }
void UBattleDebugPokemonSlotWidget::OnMove2Arrow()
{ OpenAllOptions(ESearchField::Move2); }
void UBattleDebugPokemonSlotWidget::OnMove3Arrow()
{ OpenAllOptions(ESearchField::Move3); }
void UBattleDebugPokemonSlotWidget::OnMove4Arrow()
{ OpenAllOptions(ESearchField::Move4); }

void UBattleDebugPokemonSlotWidget::OnOptionChosen(const FName OptionId)
{
	const ESearchField Field = OpenField;
	if (Field == ESearchField::None) return;
	CloseOptions();
	if (Field == ESearchField::Species)
	{
		const bool bChanged = Choice.SpeciesFormId != OptionId;
		if (bChanged)
		{
			Choice = FBattleDebugPokemonChoice();
			Choice.SpeciesFormId = OptionId;
		}
		Refresh();
		if (bChanged) BroadcastChange();
	}
	else if (Field == ESearchField::Ability)
	{
		Choice.AbilityId = OptionId;
		Refresh();
		BroadcastChange();
	}
	else
	{
		FName* Moves[] = {&Choice.MoveSlot1, &Choice.MoveSlot2,
			&Choice.MoveSlot3, &Choice.MoveSlot4};
		*Moves[static_cast<int32>(Field) - static_cast<int32>(ESearchField::Move1)] = OptionId;
		Refresh();
		BroadcastChange();
	}
	SearchFor(Field)->SetKeyboardFocus();
}

void UBattleDebugPokemonSlotWidget::OnLevelCommitted(const FText&, ETextCommit::Type)
{
	if (bRefreshing) return;
	FString Error;
	if (CommitLevel(Error)) BroadcastChange();
}
void UBattleDebugPokemonSlotWidget::OnDelete()
{
	SetChoice(FBattleDebugPokemonChoice());
	BroadcastChange();
}
