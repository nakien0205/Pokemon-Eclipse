#include "UI/BattleDebugMenuDesignerBuilder.h"

#if WITH_EDITOR
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ComboBoxString.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "UI/BattleDebugPokemonSlotWidget.h"
#include "WidgetBlueprint.h"

namespace BattleDebugMenuDesignerBuilderRedesignPrivate
{
	void AssignMissingGuids(UWidgetBlueprint& Blueprint)
	{
		TSet<FName> CurrentNames;
		Blueprint.WidgetTree->ForEachWidget([&Blueprint, &CurrentNames](UWidget* Widget)
		{
			CurrentNames.Add(Widget->GetFName());
			if (!Blueprint.WidgetVariableNameToGuidMap.Contains(Widget->GetFName()))
			{
				Blueprint.WidgetVariableNameToGuidMap.Add(Widget->GetFName(), FGuid::NewGuid());
			}
		});
		for (auto It = Blueprint.WidgetVariableNameToGuidMap.CreateIterator(); It; ++It)
		{
			if (!CurrentNames.Contains(It.Key()))
			{
				It.RemoveCurrent();
			}
		}
	}

	UTextBlock* Text(UWidgetTree& Tree, const TCHAR* Label)
	{
		UTextBlock* Result = Tree.ConstructWidget<UTextBlock>();
		Result->SetText(FText::FromString(Label));
		FSlateFontInfo Font = Result->GetFont();
		Font.Size = 16;
		Result->SetFont(Font);
		return Result;
	}

	void WhiteDropdown(UComboBoxString& Box)
	{
		FSlateFontInfo Font = Box.GetFont();
		Font.Size = 16;
		PRAGMA_DISABLE_DEPRECATION_WARNINGS
		Box.Font = Font;
		PRAGMA_ENABLE_DEPRECATION_WARNINGS
		const FSlateBrush White = FSlateColorBrush(FLinearColor::White);
		const FSlateBrush Gray = FSlateColorBrush(FLinearColor(0.86f, 0.86f, 0.86f));
		FComboBoxStyle Style = Box.GetWidgetStyle();
		Style.ComboButtonStyle.SetMenuBorderBrush(White);
		Box.SetWidgetStyle(Style);
		FTableRowStyle Rows = Box.GetItemStyle();
		Rows.SetUseParentRowBrush(false)
			.SetEvenRowBackgroundBrush(White).SetOddRowBackgroundBrush(White)
			.SetEvenRowBackgroundHoveredBrush(Gray).SetOddRowBackgroundHoveredBrush(Gray)
			.SetActiveBrush(Gray).SetInactiveBrush(Gray)
			.SetActiveHoveredBrush(Gray).SetInactiveHoveredBrush(Gray)
			.SetTextColor(FSlateColor(FLinearColor::Black))
			.SetSelectedTextColor(FSlateColor(FLinearColor::Black));
		Box.SetItemStyle(Rows);
	}

	void AddSearchRow(UWidgetTree& Tree, UVerticalBox& Panel, const TCHAR* Label,
		const TCHAR* SearchName, const TCHAR* BoxName)
	{
		UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>();
		USizeBox* LabelWidth = Tree.ConstructWidget<USizeBox>();
		LabelWidth->SetWidthOverride(110.f);
		LabelWidth->AddChild(Text(Tree, Label));
		Row->AddChildToHorizontalBox(LabelWidth);
		UEditableTextBox* Search = Tree.ConstructWidget<UEditableTextBox>(
			UEditableTextBox::StaticClass(), FName(SearchName));
		Search->bIsVariable = true;
		Search->SetHintText(FText::FromString(TEXT("Search")));
		FEditableTextBoxStyle SearchStyle = Search->GetWidgetStyle();
	FSlateFontInfo SearchFont = SearchStyle.TextStyle.Font;
	SearchFont.Size = 16;
	SearchStyle.TextStyle.SetColorAndOpacity(FSlateColor(FLinearColor::Black));
	SearchStyle.SetForegroundColor(FSlateColor(FLinearColor::Black));
	Search->SetWidgetStyle(SearchStyle.SetFont(SearchFont));
		USizeBox* SearchWidth = Tree.ConstructWidget<USizeBox>();
		SearchWidth->SetWidthOverride(130.f);
		SearchWidth->AddChild(Search);
		Row->AddChildToHorizontalBox(SearchWidth)->SetPadding(FMargin(3.f, 0.f));
		UComboBoxString* Box = Tree.ConstructWidget<UComboBoxString>(
			UComboBoxString::StaticClass(), FName(BoxName));
		Box->bIsVariable = true;
		WhiteDropdown(*Box);
		USizeBox* BoxWidth = Tree.ConstructWidget<USizeBox>();
		BoxWidth->SetMinDesiredWidth(280.f);
		BoxWidth->AddChild(Box);
		Row->AddChildToHorizontalBox(BoxWidth);
		Panel.AddChildToVerticalBox(Row)->SetPadding(FMargin(3.f));
	}

	UButton* Button(UWidgetTree& Tree, const TCHAR* Name, const TCHAR* Label)
	{
		UButton* Result = Tree.ConstructWidget<UButton>(UButton::StaticClass(), FName(Name));
		Result->bIsVariable = true;
		Result->AddChild(Text(Tree, Label));
		return Result;
	}
}
#endif

bool UBattleDebugMenuDesignerBuilder::BuildSlot(UObject* WidgetBlueprint, FString& OutError)
{
	OutError.Reset();
#if WITH_EDITOR
	UWidgetBlueprint* Blueprint = Cast<UWidgetBlueprint>(WidgetBlueprint);
	if (!Blueprint || !Blueprint->WidgetTree || Blueprint->WidgetTree->RootWidget)
	{
		OutError = TEXT("The slot Widget Blueprint must exist with an empty Designer tree.");
		return false;
	}
	using namespace BattleDebugMenuDesignerBuilderRedesignPrivate;
	Blueprint->Modify();
	UWidgetTree& Tree = *Blueprint->WidgetTree;
	Tree.Modify();
	UBorder* Background = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(),
		FName(TEXT("SlotBackground")));
	Background->SetBrushColor(FLinearColor(0.06f, 0.06f, 0.06f, 0.96f));
	Background->SetPadding(FMargin(8.f));
	UVerticalBox* Panel = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),
		FName(TEXT("SlotPanel")));
	Background->SetContent(Panel);
	Tree.RootWidget = Background;
	UTextBlock* Title = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),
		FName(TEXT("SlotTitle")));
	Title->bIsVariable = true;
	Title->SetText(FText::FromString(TEXT("Pokemon 1")));
	FSlateFontInfo TitleFont = Title->GetFont();
	TitleFont.Size = 20;
	Title->SetFont(TitleFont);
	Panel->AddChildToVerticalBox(Title)->SetPadding(FMargin(3.f));
	UHorizontalBox* Preview = Tree.ConstructWidget<UHorizontalBox>();
	UImage* Sprite = Tree.ConstructWidget<UImage>(UImage::StaticClass(),
		FName(TEXT("SpeciesSprite")));
	Sprite->bIsVariable = true;
	Sprite->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr,
		TEXT("/Game/Art/PokemonIcon/pikachu.pikachu")), false);
	USizeBox* SpriteSize = Tree.ConstructWidget<USizeBox>();
	SpriteSize->SetWidthOverride(84.f);
	SpriteSize->SetHeightOverride(84.f);
	SpriteSize->AddChild(Sprite);
	Preview->AddChildToHorizontalBox(SpriteSize)->SetPadding(FMargin(3.f));
	Preview->AddChildToHorizontalBox(Text(Tree, TEXT("LvL")))->SetPadding(FMargin(12.f, 3.f, 3.f, 3.f));
	UEditableTextBox* Level = Tree.ConstructWidget<UEditableTextBox>(
		UEditableTextBox::StaticClass(), FName(TEXT("LevelInput")));
	Level->bIsVariable = true;
	Level->SetText(FText::AsNumber(50));
	FEditableTextBoxStyle LevelStyle = Level->GetWidgetStyle();
	FSlateFontInfo LevelFont = LevelStyle.TextStyle.Font;
	LevelFont.Size = 16;
	Level->SetWidgetStyle(LevelStyle.SetFont(LevelFont));
	USizeBox* LevelSize = Tree.ConstructWidget<USizeBox>();
	LevelSize->SetWidthOverride(58.f);
	LevelSize->AddChild(Level);
	Preview->AddChildToHorizontalBox(LevelSize);
	Panel->AddChildToVerticalBox(Preview)->SetPadding(FMargin(3.f));
	AddSearchRow(Tree, *Panel, TEXT("Species"), TEXT("SpeciesSearch"), TEXT("SpeciesBox"));
	UHorizontalBox* HeldRow = Tree.ConstructWidget<UHorizontalBox>();
	HeldRow->AddChildToHorizontalBox(Text(Tree, TEXT("Held item")));
	HeldRow->AddChildToHorizontalBox(Text(Tree, TEXT("  Not available yet")));
	Panel->AddChildToVerticalBox(HeldRow)->SetPadding(FMargin(3.f));
	AddSearchRow(Tree, *Panel, TEXT("Ability"), TEXT("AbilitySearch"), TEXT("AbilityBox"));
	AddSearchRow(Tree, *Panel, TEXT("Move 1"), TEXT("Move1Search"), TEXT("Move1Box"));
	AddSearchRow(Tree, *Panel, TEXT("Move 2"), TEXT("Move2Search"), TEXT("Move2Box"));
	AddSearchRow(Tree, *Panel, TEXT("Move 3"), TEXT("Move3Search"), TEXT("Move3Box"));
	AddSearchRow(Tree, *Panel, TEXT("Move 4"), TEXT("Move4Search"), TEXT("Move4Box"));
	USizeBox* DeleteWidth = Tree.ConstructWidget<USizeBox>();
	DeleteWidth->SetWidthOverride(100.f);
	DeleteWidth->AddChild(Button(Tree, TEXT("DeleteButton"), TEXT("Delete")));
	UVerticalBoxSlot* DeleteSlot = Panel->AddChildToVerticalBox(DeleteWidth);
	DeleteSlot->SetPadding(FMargin(3.f, 8.f, 3.f, 3.f));
	DeleteSlot->SetHorizontalAlignment(HAlign_Left);
	AssignMissingGuids(*Blueprint);
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
	return true;
#else
	OutError = TEXT("Slot Designer authoring is editor-only.");
	return false;
#endif
}

bool UBattleDebugMenuDesignerBuilder::Redesign(UObject* WidgetBlueprint,
	UClass* SlotWidgetClass, FString& OutError)
{
	OutError.Reset();
#if WITH_EDITOR
	UWidgetBlueprint* Blueprint = Cast<UWidgetBlueprint>(WidgetBlueprint);
	if (!Blueprint || !Blueprint->WidgetTree || !SlotWidgetClass
		|| !SlotWidgetClass->IsChildOf(UBattleDebugPokemonSlotWidget::StaticClass()))
	{
		OutError = TEXT("The debug menu or compiled slot widget is unavailable.");
		return false;
	}
	UWidgetTree& Tree = *Blueprint->WidgetTree;
	if (!Tree.RootWidget || Tree.RootWidget->GetFName() != FName(TEXT("PlainBackground"))
		|| !Tree.FindWidget<UVerticalBox>(FName(TEXT("ControlsPanel"))))
	{
		OutError = TEXT("The saved debug menu is not the known plain layout; no changes were made.");
		return false;
	}
	UComboBoxString* Side = Tree.FindWidget<UComboBoxString>(FName(TEXT("SideBox")));
	UButton* Start = Tree.FindWidget<UButton>(FName(TEXT("StartBattleButton")));
	UButton* Clear = Tree.FindWidget<UButton>(FName(TEXT("ClearButton")));
	UButton* Close = Tree.FindWidget<UButton>(FName(TEXT("CloseButton")));
	UTextBlock* Status = Tree.FindWidget<UTextBlock>(FName(TEXT("StatusText")));
	if (!Side || !Start || !Clear || !Close || !Status)
	{
		OutError = TEXT("A required existing menu control is missing; no changes were made.");
		return false;
	}
	using namespace BattleDebugMenuDesignerBuilderRedesignPrivate;
	Blueprint->Modify();
	Tree.Modify();
	for (UWidget* Widget : {static_cast<UWidget*>(Side), static_cast<UWidget*>(Start),
		static_cast<UWidget*>(Clear), static_cast<UWidget*>(Close),
		static_cast<UWidget*>(Status)})
	{
		Widget->RemoveFromParent();
	}
	WhiteDropdown(*Side);
	UBorder* Background = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(),
		FName(TEXT("TeamSheetBackground")));
	Background->SetBrushColor(FLinearColor(0.02f, 0.02f, 0.02f, 0.94f));
	Background->SetPadding(FMargin(10.f));
	UScrollBox* Scroll = Tree.ConstructWidget<UScrollBox>(UScrollBox::StaticClass(),
		FName(TEXT("TeamSheetScroll")));
	Background->SetContent(Scroll);
	UVerticalBox* Panel = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),
		FName(TEXT("TeamSheetPanel")));
	Scroll->AddChild(Panel);
	Panel->AddChildToVerticalBox(Text(Tree, TEXT("Next Battle Debug (F8 / Escape closes)")))
		->SetPadding(FMargin(3.f));
	UHorizontalBox* TeamRow = Tree.ConstructWidget<UHorizontalBox>();
	TeamRow->AddChildToHorizontalBox(Text(Tree, TEXT("Team")))->SetPadding(FMargin(3.f));
	TeamRow->AddChildToHorizontalBox(Side)->SetPadding(FMargin(3.f));
	Panel->AddChildToVerticalBox(TeamRow)->SetPadding(FMargin(3.f));
	for (int32 RowIndex = 0; RowIndex < 2; ++RowIndex)
	{
		UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>();
		for (int32 ColumnIndex = 0; ColumnIndex < 3; ++ColumnIndex)
		{
			const int32 SlotNumber = RowIndex * 3 + ColumnIndex + 1;
			UBattleDebugPokemonSlotWidget* Slot =
				Tree.ConstructWidget<UBattleDebugPokemonSlotWidget>(SlotWidgetClass,
					FName(*FString::Printf(TEXT("Slot%d"), SlotNumber)));
			Slot->bIsVariable = true;
			USizeBox* Size = Tree.ConstructWidget<USizeBox>();
			Size->SetMinDesiredWidth(590.f);
			Size->AddChild(Slot);
			Row->AddChildToHorizontalBox(Size)->SetPadding(FMargin(5.f));
		}
		Panel->AddChildToVerticalBox(Row);
	}
	UHorizontalBox* Actions = Tree.ConstructWidget<UHorizontalBox>();
	Actions->AddChildToHorizontalBox(Clear)->SetPadding(FMargin(3.f));
	Actions->AddChildToHorizontalBox(Close)->SetPadding(FMargin(3.f));
	Actions->AddChildToHorizontalBox(Start)->SetPadding(FMargin(3.f));
	Panel->AddChildToVerticalBox(Actions)->SetPadding(FMargin(3.f));
	Status->SetText(FText::FromString(TEXT("Choose Pokemon for both teams, then Start Battle.")));
	Panel->AddChildToVerticalBox(Status)->SetPadding(FMargin(3.f));
	Tree.RootWidget = Background;
	AssignMissingGuids(*Blueprint);
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
	return true;
#else
	OutError = TEXT("Debug menu Designer authoring is editor-only.");
	return false;
#endif
}

bool UBattleDebugMenuDesignerBuilder::RepairDesignerGuids(UObject* WidgetBlueprint,
	FString& OutError)
{
	OutError.Reset();
#if WITH_EDITOR
	UWidgetBlueprint* Blueprint = Cast<UWidgetBlueprint>(WidgetBlueprint);
	if (!Blueprint || !Blueprint->WidgetTree || !Blueprint->WidgetTree->RootWidget)
	{
		OutError = TEXT("The Widget Blueprint has no saved Designer tree.");
		return false;
	}
	Blueprint->Modify();
	BattleDebugMenuDesignerBuilderRedesignPrivate::AssignMissingGuids(*Blueprint);
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
	return true;
#else
	OutError = TEXT("Designer GUID repair is editor-only.");
	return false;
#endif
}

bool UBattleDebugMenuDesignerBuilder::RefineRedesign(UObject* WidgetBlueprint,
	FString& OutError)
{
	OutError.Reset();
#if WITH_EDITOR
	UWidgetBlueprint* Blueprint = Cast<UWidgetBlueprint>(WidgetBlueprint);
	if (!Blueprint || !Blueprint->WidgetTree || !Blueprint->WidgetTree->RootWidget)
	{
		OutError = TEXT("The redesigned Widget Blueprint is unavailable.");
		return false;
	}
	UWidgetTree& Tree = *Blueprint->WidgetTree;
	const bool bSlot = Tree.FindWidget(FName(TEXT("SlotTitle"))) != nullptr;
	if (bSlot)
	{
		if (!Tree.FindWidget(FName(TEXT("DeleteButton")))
			|| !Tree.FindWidget(FName(TEXT("Move4Box"))))
		{
			OutError = TEXT("The slot Designer is not the known six-field layout.");
			return false;
		}
	}
	else if (!Tree.FindWidget(FName(TEXT("Slot6"))))
	{
		OutError = TEXT("The menu Designer has no six-slot layout.");
		return false;
	}
	Blueprint->Modify();
	Tree.Modify();
	using namespace BattleDebugMenuDesignerBuilderRedesignPrivate;
	if (bSlot)
	{
		Tree.ForEachWidget([](UWidget* Widget)
		{
			if (UTextBlock* Label = Cast<UTextBlock>(Widget))
			{
				FSlateFontInfo Font = Label->GetFont();
				Font.Size = Label->GetFName() == FName(TEXT("SlotTitle")) ? 20 : 16;
				Label->Modify();
				Label->SetFont(Font);
			}
		});
		const TCHAR* SearchNames[] = {TEXT("SpeciesSearch"), TEXT("AbilitySearch"),
			TEXT("Move1Search"), TEXT("Move2Search"), TEXT("Move3Search"), TEXT("Move4Search")};
		for (const TCHAR* Name : SearchNames)
		{
			UEditableTextBox* Search = Tree.FindWidget<UEditableTextBox>(FName(Name));
			UHorizontalBox* Row = Search ? Cast<UHorizontalBox>(Search->GetParent()->GetParent()) : nullptr;
			if (!Row || Row->GetChildrenCount() != 3)
			{
				OutError = FString::Printf(TEXT("Search row %s has changed."), Name);
				return false;
			}
			USizeBox* LabelWidth = Cast<USizeBox>(Row->GetChildAt(0));
			USizeBox* SearchWidth = Cast<USizeBox>(Row->GetChildAt(1));
			USizeBox* BoxWidth = Cast<USizeBox>(Row->GetChildAt(2));
			if (!LabelWidth || !SearchWidth || !BoxWidth)
			{
				OutError = TEXT("A search row width wrapper is missing.");
				return false;
			}
			LabelWidth->Modify();
			SearchWidth->Modify();
			BoxWidth->Modify();
			LabelWidth->SetWidthOverride(110.f);
			SearchWidth->SetWidthOverride(130.f);
			BoxWidth->SetMinDesiredWidth(280.f);
			FEditableTextBoxStyle Style = Search->GetWidgetStyle();
			FSlateFontInfo Font = Style.TextStyle.Font;
			Font.Size = 16;
			Search->Modify();
			Search->SetWidgetStyle(Style.SetFont(Font));
		}
		const TCHAR* ComboNames[] = {TEXT("SpeciesBox"), TEXT("AbilityBox"),
			TEXT("Move1Box"), TEXT("Move2Box"), TEXT("Move3Box"), TEXT("Move4Box")};
		for (const TCHAR* Name : ComboNames)
		{
			UComboBoxString* Combo = Tree.FindWidget<UComboBoxString>(FName(Name));
			Combo->Modify();
			FSlateFontInfo Font = Combo->GetFont();
			Font.Size = 16;
			PRAGMA_DISABLE_DEPRECATION_WARNINGS
			Combo->Font = Font;
			PRAGMA_ENABLE_DEPRECATION_WARNINGS
		}
		UEditableTextBox* Level = Tree.FindWidget<UEditableTextBox>(FName(TEXT("LevelInput")));
		if (Level)
		{
			FEditableTextBoxStyle Style = Level->GetWidgetStyle();
			FSlateFontInfo Font = Style.TextStyle.Font;
			Font.Size = 16;
			Level->Modify();
			Level->SetWidgetStyle(Style.SetFont(Font));
		}
		UButton* Delete = Tree.FindWidget<UButton>(FName(TEXT("DeleteButton")));
		UVerticalBox* Panel = Delete ? Cast<UVerticalBox>(Delete->GetParent()) : nullptr;
		if (Panel)
		{
			const int32 Index = Panel->GetChildIndex(Delete);
			Panel->RemoveChild(Delete);
			USizeBox* Width = Tree.ConstructWidget<USizeBox>();
			Width->SetWidthOverride(100.f);
			Width->AddChild(Delete);
			if (UVerticalBoxSlot* DeleteSlot =
				Cast<UVerticalBoxSlot>(Panel->InsertChildAt(Index, Width)))
			{
				DeleteSlot->SetPadding(FMargin(3.f, 8.f, 3.f, 3.f));
				DeleteSlot->SetHorizontalAlignment(HAlign_Left);
			}
		}
		else if (USizeBox* Width = Cast<USizeBox>(Delete->GetParent()))
		{
			if (UVerticalBoxSlot* DeleteSlot = Cast<UVerticalBoxSlot>(Width->Slot))
			{
				DeleteSlot->Modify();
				DeleteSlot->SetHorizontalAlignment(HAlign_Left);
			}
		}
		if (UImage* Sprite = Tree.FindWidget<UImage>(FName(TEXT("SpeciesSprite"))))
		{
			if (USizeBox* Size = Cast<USizeBox>(Sprite->GetParent()))
			{
				Size->Modify();
				Size->SetWidthOverride(72.f);
				Size->SetHeightOverride(72.f);
			}
		}
	}
	else
	{
		for (int32 Index = 1; Index <= 6; ++Index)
		{
			UWidget* SlotWidget = Tree.FindWidget(FName(*FString::Printf(TEXT("Slot%d"), Index)));
			USizeBox* Size = SlotWidget ? Cast<USizeBox>(SlotWidget->GetParent()) : nullptr;
			if (!Size)
			{
				OutError = TEXT("A slot width wrapper is missing.");
				return false;
			}
			Size->Modify();
			Size->SetMinDesiredWidth(590.f);
		}
		Tree.ForEachWidget([](UWidget* Widget)
		{
			if (UTextBlock* Label = Cast<UTextBlock>(Widget))
			{
				FSlateFontInfo Font = Label->GetFont();
				Font.Size = 18;
				Label->Modify();
				Label->SetFont(Font);
			}
		});
		if (UComboBoxString* Side = Tree.FindWidget<UComboBoxString>(FName(TEXT("SideBox"))))
		{
			FSlateFontInfo Font = Side->GetFont();
			Font.Size = 18;
			Side->Modify();
			PRAGMA_DISABLE_DEPRECATION_WARNINGS
			Side->Font = Font;
			PRAGMA_ENABLE_DEPRECATION_WARNINGS
		}
	}
	AssignMissingGuids(*Blueprint);
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
	return true;
#else
	OutError = TEXT("Designer refinement is editor-only.");
	return false;
#endif
}

bool UBattleDebugMenuDesignerBuilder::RefineSlotControls(UObject* WidgetBlueprint,
	FString& OutError)
{
	OutError.Reset();
#if WITH_EDITOR
	UWidgetBlueprint* Blueprint = Cast<UWidgetBlueprint>(WidgetBlueprint);
	if (!Blueprint || !Blueprint->WidgetTree)
	{
		OutError = TEXT("The slot Widget Blueprint is unavailable.");
		return false;
	}
	UWidgetTree& Tree = *Blueprint->WidgetTree;
	UImage* Sprite = Tree.FindWidget<UImage>(FName(TEXT("SpeciesSprite")));
	if (!Sprite || !Tree.FindWidget(FName(TEXT("SpeciesSearch")))
		|| Tree.FindWidget(FName(TEXT("EmptySpriteText"))))
	{
		OutError = TEXT("The slot Designer is not the expected pre-combination layout.");
		return false;
	}
	const TCHAR* SearchNames[] = {TEXT("SpeciesSearch"), TEXT("AbilitySearch"),
		TEXT("Move1Search"), TEXT("Move2Search"), TEXT("Move3Search"), TEXT("Move4Search")};
	const TCHAR* BoxNames[] = {TEXT("SpeciesBox"), TEXT("AbilityBox"),
		TEXT("Move1Box"), TEXT("Move2Box"), TEXT("Move3Box"), TEXT("Move4Box")};
	for (int32 Index = 0; Index < 6; ++Index)
	{
		UEditableTextBox* Search = Tree.FindWidget<UEditableTextBox>(FName(SearchNames[Index]));
		UComboBoxString* Box = Tree.FindWidget<UComboBoxString>(FName(BoxNames[Index]));
		UHorizontalBox* Row = Search && Search->GetParent()
			? Cast<UHorizontalBox>(Search->GetParent()->GetParent()) : nullptr;
		if (!Search || !Box || !Row || Row->GetChildrenCount() != 3)
		{
			OutError = FString::Printf(TEXT("Search row %s has changed."), SearchNames[Index]);
			return false;
		}
	}
	USizeBox* SpriteSize = Cast<USizeBox>(Sprite->GetParent());
	if (!SpriteSize)
	{
		OutError = TEXT("The sprite preview has no fixed-size frame.");
		return false;
	}
	Blueprint->Modify();
	Tree.Modify();
	SpriteSize->Modify();
	SpriteSize->SetWidthOverride(84.f);
	SpriteSize->SetHeightOverride(84.f);
	SpriteSize->RemoveChild(Sprite);
	UOverlay* SpriteOverlay = Tree.ConstructWidget<UOverlay>(UOverlay::StaticClass(),
		FName(TEXT("SpritePreviewOverlay")));
	SpriteSize->AddChild(SpriteOverlay);
	UOverlaySlot* ImageSlot = SpriteOverlay->AddChildToOverlay(Sprite);
	ImageSlot->SetHorizontalAlignment(HAlign_Center);
	ImageSlot->SetVerticalAlignment(VAlign_Center);
	UTextBlock* Empty = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),
		FName(TEXT("EmptySpriteText")));
	Empty->bIsVariable = true;
	Empty->SetText(FText::FromString(TEXT("Empty")));
	FSlateFontInfo EmptyFont = Empty->GetFont();
	EmptyFont.Size = 12;
	Empty->SetFont(EmptyFont);
	SpriteOverlay->AddChildToOverlay(Empty)->SetHorizontalAlignment(HAlign_Center);
	CastChecked<UOverlaySlot>(Empty->Slot)->SetVerticalAlignment(VAlign_Center);
	UTextBlock* Outline = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),
		FName(TEXT("SpriteOutline")));
	Outline->SetText(FText::FromString(TEXT("┄ ┄ ┄ ┄ ┄ ┄\n┊              ┊\n┊              ┊\n┄ ┄ ┄ ┄ ┄ ┄")));
	FSlateFontInfo OutlineFont = Outline->GetFont();
	OutlineFont.Size = 12;
	Outline->SetFont(OutlineFont);
	Outline->SetColorAndOpacity(FSlateColor(FLinearColor(0.75f, 0.75f, 0.75f)));
	Outline->SetVisibility(ESlateVisibility::HitTestInvisible);
	SpriteOverlay->AddChildToOverlay(Outline)->SetHorizontalAlignment(HAlign_Fill);
	for (int32 Index = 0; Index < 6; ++Index)
	{
		UEditableTextBox* Search = Tree.FindWidget<UEditableTextBox>(FName(SearchNames[Index]));
		UComboBoxString* Box = Tree.FindWidget<UComboBoxString>(FName(BoxNames[Index]));
		UHorizontalBox* Row = CastChecked<UHorizontalBox>(Search->GetParent()->GetParent());
		USizeBox* SearchWidth = CastChecked<USizeBox>(Row->GetChildAt(1));
		USizeBox* BoxWidth = CastChecked<USizeBox>(Row->GetChildAt(2));
		SearchWidth->RemoveChild(Search);
		BoxWidth->RemoveChild(Box);
		Row->RemoveChild(SearchWidth);
		Row->RemoveChild(BoxWidth);
		UBorder* CombinedBorder = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(),
			FName(*FString::Printf(TEXT("CombinedSearch%d"), Index + 1)));
		CombinedBorder->SetBrushColor(FLinearColor(0.8f, 0.8f, 0.8f));
		CombinedBorder->SetPadding(FMargin(1.f));
		UHorizontalBox* Combined = Tree.ConstructWidget<UHorizontalBox>();
		CombinedBorder->SetContent(Combined);
		Search->Modify();
		Search->SetHintText(FText::FromString(TEXT("Choose or search")));
		Search->SetSelectAllTextWhenFocused(true);
		Combined->AddChildToHorizontalBox(Search)
			->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		USizeBox* ArrowWidth = Tree.ConstructWidget<USizeBox>();
		ArrowWidth->SetWidthOverride(44.f);
		ArrowWidth->AddChild(Box);
		Combined->AddChildToHorizontalBox(ArrowWidth);
		Row->AddChildToHorizontalBox(CombinedBorder)
			->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	BattleDebugMenuDesignerBuilderRedesignPrivate::AssignMissingGuids(*Blueprint);
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
	return true;
#else
	OutError = TEXT("Slot Designer refinement is editor-only.");
	return false;
#endif
}

bool UBattleDebugMenuDesignerBuilder::FitEmptySpriteLabel(UObject* WidgetBlueprint,
	FString& OutError)
{
	OutError.Reset();
#if WITH_EDITOR
	UWidgetBlueprint* Blueprint = Cast<UWidgetBlueprint>(WidgetBlueprint);
	UTextBlock* Empty = Blueprint && Blueprint->WidgetTree
		? Blueprint->WidgetTree->FindWidget<UTextBlock>(FName(TEXT("EmptySpriteText")))
		: nullptr;
	if (!Empty || !Blueprint->WidgetTree->FindWidget(FName(TEXT("SpritePreviewOverlay"))))
	{
		OutError = TEXT("The saved slot has no outlined sprite frame.");
		return false;
	}
	Blueprint->Modify();
	Empty->Modify();
	FSlateFontInfo Font = Empty->GetFont();
	Font.Size = 12;
	Empty->SetFont(Font);
	UTextBlock* Outline = Blueprint->WidgetTree->FindWidget<UTextBlock>(
		FName(TEXT("SpriteOutline")));
	if (Outline)
	{
		Outline->Modify();
		Outline->SetText(FText::FromString(
			TEXT("┄ ┄ ┄ ┄ ┄ ┄\n┊              ┊\n┊              ┊\n┄ ┄ ┄ ┄ ┄ ┄")));
	}
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
	return true;
#else
	OutError = TEXT("Sprite Designer refinement is editor-only.");
	return false;
#endif
}

bool UBattleDebugMenuDesignerBuilder::ShowStartBattleInActionRow(
	UObject* WidgetBlueprint, FString& OutError)
{
	OutError.Reset();
#if WITH_EDITOR
	UWidgetBlueprint* Blueprint = Cast<UWidgetBlueprint>(WidgetBlueprint);
	UWidgetTree* Tree = Blueprint ? Blueprint->WidgetTree : nullptr;
	UButton* Start = Tree ? Tree->FindWidget<UButton>(FName(TEXT("StartBattleButton"))) : nullptr;
	UButton* Clear = Tree ? Tree->FindWidget<UButton>(FName(TEXT("ClearButton"))) : nullptr;
	UHorizontalBox* Actions = Clear ? Cast<UHorizontalBox>(Clear->GetParent()) : nullptr;
	if (!Start || !Actions || !Tree->FindWidget(FName(TEXT("Slot6"))))
	{
		OutError = TEXT("The saved six-panel action row is unavailable.");
		return false;
	}
	if (Start->GetParent() == Actions)
	{
		return true;
	}
	Blueprint->Modify();
	Tree->Modify();
	Start->Modify();
	Start->RemoveFromParent();
	Actions->AddChildToHorizontalBox(Start)->SetPadding(FMargin(3.f));
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
	return true;
#else
	OutError = TEXT("Menu Designer refinement is editor-only.");
	return false;
#endif
}

bool UBattleDebugMenuDesignerBuilder::AddSelfVsSelfLaunchButton(
	UObject* WidgetBlueprint, FString& OutError)
{
	OutError.Reset();
#if WITH_EDITOR
	UWidgetBlueprint* Blueprint = Cast<UWidgetBlueprint>(WidgetBlueprint);
	UWidgetTree* Tree = Blueprint ? Blueprint->WidgetTree : nullptr;
	UButton* PvE = Tree ? Tree->FindWidget<UButton>(FName(TEXT("StartBattleButton"))) : nullptr;
	UButton* SvS = Tree ? Tree->FindWidget<UButton>(FName(TEXT("SelfVsSelfButton"))) : nullptr;
	UComboBoxString* Side = Tree ? Tree->FindWidget<UComboBoxString>(FName(TEXT("SideBox"))) : nullptr;
	UHorizontalBox* Actions = PvE ? Cast<UHorizontalBox>(PvE->GetParent()) : nullptr;
	UTextBlock* PvELabel = PvE ? Cast<UTextBlock>(PvE->GetContent()) : nullptr;
	if (!Tree || !Actions || !PvELabel || !Side
		|| !Tree->FindWidget(FName(TEXT("Slot6")))
		|| (SvS && (SvS->GetParent() != Actions
			|| !Cast<UTextBlock>(SvS->GetContent()))))
	{
		OutError = FString::Printf(
			TEXT("The saved launch row changed: tree=%d start=%d parent=%s label=%d slot6=%d svs=%d."),
			Tree != nullptr, PvE != nullptr,
			PvE && PvE->GetParent() ? *PvE->GetParent()->GetClass()->GetName() : TEXT("none"),
			PvELabel != nullptr, Tree && Tree->FindWidget(FName(TEXT("Slot6"))) != nullptr,
			SvS != nullptr);
		return false;
	}
	Blueprint->Modify();
	Tree->Modify();
	PvELabel->Modify();
	PvELabel->SetText(FText::FromString(TEXT("PvE")));
	Side->Modify();
	PRAGMA_DISABLE_DEPRECATION_WARNINGS
	Side->ForegroundColor = FSlateColor(FLinearColor::Black);
	PRAGMA_ENABLE_DEPRECATION_WARNINGS
	UOverlay* TeamOverlay = Cast<UOverlay>(Side->GetParent());
	USizeBox* SideWidth = TeamOverlay
		? Cast<USizeBox>(TeamOverlay->GetParent())
		: Cast<USizeBox>(Side->GetParent());
	if (!SideWidth)
	{
		UHorizontalBox* TeamRow = Cast<UHorizontalBox>(Side->GetParent());
		if (!TeamRow)
		{
			OutError = TEXT("The Team selector is outside its known row.");
			return false;
		}
		Side->RemoveFromParent();
		SideWidth = Tree->ConstructWidget<USizeBox>(
			USizeBox::StaticClass(), FName(TEXT("TeamModeWidth")));
		SideWidth->AddChild(Side);
		TeamRow->AddChildToHorizontalBox(SideWidth)->SetPadding(FMargin(3.f));
	}
	SideWidth->Modify();
	SideWidth->SetMinDesiredWidth(240.f);
	if (TeamOverlay)
	{
		if (UTextBlock* CurrentTeam = Tree->FindWidget<UTextBlock>(
			FName(TEXT("CurrentTeamText"))))
		{
			CurrentTeam->Modify();
			CurrentTeam->SetText(FText::GetEmpty());
			CurrentTeam->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	if (!SvS)
	{
		SvS = BattleDebugMenuDesignerBuilderRedesignPrivate::Button(
			*Tree, TEXT("SelfVsSelfButton"), TEXT("SvS"));
		SvS->SetStyle(PvE->GetStyle());
		UTextBlock* SvSLabel = CastChecked<UTextBlock>(SvS->GetContent());
		SvSLabel->SetFont(PvELabel->GetFont());
		SvSLabel->SetColorAndOpacity(PvELabel->GetColorAndOpacity());
		Actions->AddChildToHorizontalBox(SvS)->SetPadding(FMargin(3.f));
	}
	BattleDebugMenuDesignerBuilderRedesignPrivate::AssignMissingGuids(*Blueprint);
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
	return true;
#else
	OutError = TEXT("Debug menu Designer authoring is editor-only.");
	return false;
#endif
}

bool UBattleDebugMenuDesignerBuilder::ImproveCombinedSearchContrast(
	UObject* WidgetBlueprint, FString& OutError)
{
	OutError.Reset();
#if WITH_EDITOR
	UWidgetBlueprint* Blueprint = Cast<UWidgetBlueprint>(WidgetBlueprint);
	UWidgetTree* Tree = Blueprint ? Blueprint->WidgetTree : nullptr;
	if (!Tree || !Tree->FindWidget(FName(TEXT("CombinedSearch1"))))
	{
		OutError = TEXT("The saved combined search controls are unavailable.");
		return false;
	}
	const TCHAR* Names[] = {TEXT("SpeciesSearch"), TEXT("AbilitySearch"),
		TEXT("Move1Search"), TEXT("Move2Search"), TEXT("Move3Search"),
		TEXT("Move4Search")};
	for (const TCHAR* Name : Names)
	{
		if (!Tree->FindWidget<UEditableTextBox>(FName(Name)))
		{
			OutError = FString::Printf(TEXT("Missing combined search %s."), Name);
			return false;
		}
	}
	Blueprint->Modify();
	for (const TCHAR* Name : Names)
	{
		UEditableTextBox* Search = Tree->FindWidget<UEditableTextBox>(FName(Name));
		Search->Modify();
		FEditableTextBoxStyle Style = Search->GetWidgetStyle();
		Style.TextStyle.SetColorAndOpacity(FSlateColor(FLinearColor::Black));
		Style.SetForegroundColor(FSlateColor(FLinearColor::Black));
		Search->SetWidgetStyle(Style);
	}
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
	return true;
#else
	OutError = TEXT("Search Designer refinement is editor-only.");
	return false;
#endif
}
