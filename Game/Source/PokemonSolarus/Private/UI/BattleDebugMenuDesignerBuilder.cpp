#include "UI/BattleDebugMenuDesignerBuilder.h"

#if WITH_EDITOR
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/Border.h"
#include "Components/ComboBoxString.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/SpinBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Brushes/SlateColorBrush.h"
#include "WidgetBlueprint.h"
#include "UI/BattleDebugPokemonSlotWidget.h"

namespace BattleDebugMenuDesignerBuilderPrivate
{
	void StyleWhiteDropdown(UComboBoxString& Combo)
	{
		const FSlateBrush White = FSlateColorBrush(FLinearColor::White);
		const FSlateBrush LightGray = FSlateColorBrush(FLinearColor(0.86f, 0.86f, 0.86f));
		FComboBoxStyle ComboStyle = Combo.GetWidgetStyle();
		ComboStyle.ComboButtonStyle.SetMenuBorderBrush(White);
		Combo.SetWidgetStyle(ComboStyle);
		FTableRowStyle Rows = Combo.GetItemStyle();
		Rows.SetUseParentRowBrush(false)
			.SetEvenRowBackgroundBrush(White)
			.SetOddRowBackgroundBrush(White)
			.SetEvenRowBackgroundHoveredBrush(LightGray)
			.SetOddRowBackgroundHoveredBrush(LightGray)
			.SetActiveBrush(LightGray)
			.SetInactiveBrush(LightGray)
			.SetActiveHoveredBrush(LightGray)
			.SetInactiveHoveredBrush(LightGray)
			.SetTextColor(FSlateColor(FLinearColor::Black))
			.SetSelectedTextColor(FSlateColor(FLinearColor::Black));
		Combo.SetItemStyle(Rows);
	}

	UTextBlock* MakeText(UWidgetTree& Tree, const TCHAR* Name, const TCHAR* Value)
	{
		UTextBlock* Text = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(Name));
		Text->SetText(FText::FromString(Value));
		return Text;
	}

	void AddRow(UWidgetTree& Tree, UVerticalBox& Panel,
		const TCHAR* Label, UWidget* Control)
	{
		UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>();
		Row->AddChildToHorizontalBox(MakeText(Tree, TEXT(""), Label));
		Row->AddChildToHorizontalBox(Control);
		Panel.AddChildToVerticalBox(Row)->SetPadding(FMargin(3.f));
	}

	UComboBoxString* MakeCombo(UWidgetTree& Tree, const TCHAR* Name,
		const TCHAR* Preview)
	{
		UComboBoxString* Combo = Tree.ConstructWidget<UComboBoxString>(
			UComboBoxString::StaticClass(), FName(Name));
		Combo->bIsVariable = true;
		StyleWhiteDropdown(*Combo);
		Combo->AddOption(Preview);
		Combo->SetSelectedOption(Preview);
		return Combo;
	}

	void AddButton(UWidgetTree& Tree, UHorizontalBox& Row,
		const TCHAR* Name, const TCHAR* Label)
	{
		UButton* Button = Tree.ConstructWidget<UButton>(UButton::StaticClass(), FName(Name));
		Button->bIsVariable = true;
		Button->AddChild(MakeText(Tree, TEXT(""), Label));
		Row.AddChildToHorizontalBox(Button);
	}
}
#endif

bool UBattleDebugMenuDesignerBuilder::Build(UObject* WidgetBlueprint, FString& OutError)
{
	OutError.Reset();
#if WITH_EDITOR
	UWidgetBlueprint* Blueprint = Cast<UWidgetBlueprint>(WidgetBlueprint);
	if (!Blueprint)
	{
		OutError = TEXT("The asset is not a Widget Blueprint.");
		return false;
	}
	if (!Blueprint->WidgetTree)
	{
		Blueprint->WidgetTree = NewObject<UWidgetTree>(Blueprint,
			FName(TEXT("WidgetTree")), RF_Transactional);
	}
	UWidgetTree& Tree = *Blueprint->WidgetTree;
	if (Tree.RootWidget)
	{
		OutError = TEXT("The Widget Blueprint already has Designer controls; existing work was preserved.");
		return false;
	}
	using namespace BattleDebugMenuDesignerBuilderPrivate;
	UScrollBox* Root = Tree.ConstructWidget<UScrollBox>(UScrollBox::StaticClass(),
		FName(TEXT("RootScroll")));
	Tree.RootWidget = Root;
	UVerticalBox* Panel = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),
		FName(TEXT("ControlsPanel")));
	Root->AddChild(Panel);
	Panel->AddChildToVerticalBox(MakeText(Tree, TEXT("TitleText"),
		TEXT("Next Battle Debug (F8 / Escape closes)")))->SetPadding(FMargin(3.f));
	AddRow(Tree, *Panel, TEXT("Team"), MakeCombo(Tree, TEXT("SideBox"), TEXT("Player")));
	AddRow(Tree, *Panel, TEXT("Pokemon slot"), MakeCombo(Tree, TEXT("MemberBox"), TEXT("1")));
	AddRow(Tree, *Panel, TEXT("Species"), MakeCombo(Tree, TEXT("SpeciesBox"), TEXT("(choose species)")));
	USpinBox* Level = Tree.ConstructWidget<USpinBox>(USpinBox::StaticClass(), FName(TEXT("LevelBox")));
	Level->bIsVariable = true;
	Level->SetMinValue(1.f);
	Level->SetMaxValue(100.f);
	Level->SetMinSliderValue(1.f);
	Level->SetMaxSliderValue(100.f);
	Level->SetDelta(1.f);
	Level->SetValue(50.f);
	AddRow(Tree, *Panel, TEXT("Level (1-100)"), Level);
	AddRow(Tree, *Panel, TEXT("Regular ability"),
		MakeCombo(Tree, TEXT("AbilityBox"), TEXT("(choose ability)")));
	AddRow(Tree, *Panel, TEXT("Move 1"), MakeCombo(Tree, TEXT("Move1Box"), TEXT("(blank)")));
	AddRow(Tree, *Panel, TEXT("Move 2"), MakeCombo(Tree, TEXT("Move2Box"), TEXT("(blank)")));
	AddRow(Tree, *Panel, TEXT("Move 3"), MakeCombo(Tree, TEXT("Move3Box"), TEXT("(blank)")));
	AddRow(Tree, *Panel, TEXT("Move 4"), MakeCombo(Tree, TEXT("Move4Box"), TEXT("(blank)")));
	UHorizontalBox* Buttons = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),
		FName(TEXT("ActionsRow")));
	AddButton(Tree, *Buttons, TEXT("AddButton"), TEXT("Add Pokemon"));
	AddButton(Tree, *Buttons, TEXT("RemoveButton"), TEXT("Remove Pokemon"));
	AddButton(Tree, *Buttons, TEXT("ArmButton"), TEXT("Arm next Battle"));
	AddButton(Tree, *Buttons, TEXT("ClearButton"), TEXT("Clear"));
	AddButton(Tree, *Buttons, TEXT("CloseButton"), TEXT("Close"));
	Panel->AddChildToVerticalBox(Buttons)->SetPadding(FMargin(3.f));
	UButton* StartBattle = Tree.ConstructWidget<UButton>(
		UButton::StaticClass(), FName(TEXT("StartBattleButton")));
	StartBattle->bIsVariable = true;
	StartBattle->AddChild(MakeText(Tree, TEXT(""), TEXT("Start Battle")));
	Panel->AddChildToVerticalBox(StartBattle)->SetPadding(FMargin(3.f));
	UTextBlock* Status = MakeText(Tree, TEXT("StatusText"),
		TEXT("Add one Pokemon to each team, Arm, then press Start Battle."));
	Status->bIsVariable = true;
	Panel->AddChildToVerticalBox(Status)->SetPadding(FMargin(3.f));
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
	return true;
#else
	OutError = TEXT("The debug menu Designer builder is editor-only.");
	return false;
#endif
}

bool UBattleDebugMenuDesignerBuilder::Verify(UObject* WidgetBlueprint, FString& OutError)
{
	OutError.Reset();
#if WITH_EDITOR
	UWidgetBlueprint* Blueprint = Cast<UWidgetBlueprint>(WidgetBlueprint);
	if (!Blueprint || !Blueprint->WidgetTree || !Blueprint->WidgetTree->RootWidget)
	{
		OutError = TEXT("The Widget Blueprint has no saved Designer tree.");
		return false;
	}
	struct FRequiredWidget
	{
		const TCHAR* Name;
		UClass* Class;
	};
	const FRequiredWidget Required[] = {
		{TEXT("SideBox"), UComboBoxString::StaticClass()},
		{TEXT("MemberBox"), UComboBoxString::StaticClass()},
		{TEXT("SpeciesBox"), UComboBoxString::StaticClass()},
		{TEXT("LevelBox"), USpinBox::StaticClass()},
		{TEXT("AbilityBox"), UComboBoxString::StaticClass()},
		{TEXT("Move1Box"), UComboBoxString::StaticClass()},
		{TEXT("Move2Box"), UComboBoxString::StaticClass()},
		{TEXT("Move3Box"), UComboBoxString::StaticClass()},
		{TEXT("Move4Box"), UComboBoxString::StaticClass()},
		{TEXT("AddButton"), UButton::StaticClass()},
		{TEXT("RemoveButton"), UButton::StaticClass()},
		{TEXT("ArmButton"), UButton::StaticClass()},
		{TEXT("StartBattleButton"), UButton::StaticClass()},
		{TEXT("ClearButton"), UButton::StaticClass()},
		{TEXT("CloseButton"), UButton::StaticClass()},
		{TEXT("StatusText"), UTextBlock::StaticClass()}
	};
	for (const FRequiredWidget& Entry : Required)
	{
		UWidget* Widget = Blueprint->WidgetTree->FindWidget(FName(Entry.Name));
		if (!Widget || !Widget->IsA(Entry.Class) || !Widget->bIsVariable)
		{
			OutError = FString::Printf(TEXT("Designer binding %s is missing or has the wrong type."), Entry.Name);
			return false;
		}
	}
	return true;
#else
	OutError = TEXT("Widget Blueprint verification is editor-only.");
	return false;
#endif
}

bool UBattleDebugMenuDesignerBuilder::AddStartBattleAndWhiteDropdowns(
	UObject* WidgetBlueprint, FString& OutError)
{
	OutError.Reset();
#if WITH_EDITOR
	UWidgetBlueprint* Blueprint = Cast<UWidgetBlueprint>(WidgetBlueprint);
	if (!Blueprint || !Blueprint->WidgetTree)
	{
		OutError = TEXT("The saved debug Widget Blueprint is unavailable.");
		return false;
	}
	UWidgetTree& Tree = *Blueprint->WidgetTree;
	UVerticalBox* Panel = Tree.FindWidget<UVerticalBox>(FName(TEXT("ControlsPanel")));
	UHorizontalBox* Actions = Tree.FindWidget<UHorizontalBox>(FName(TEXT("ActionsRow")));
	UTextBlock* Status = Tree.FindWidget<UTextBlock>(FName(TEXT("StatusText")));
	if (!Panel || !Actions || !Status || Actions->GetParent() != Panel
		|| Status->GetParent() != Panel)
	{
		OutError = TEXT("The known debug Designer layout has changed; no asset was modified.");
		return false;
	}
	const TCHAR* ComboNames[] = {TEXT("SideBox"), TEXT("MemberBox"),
		TEXT("SpeciesBox"), TEXT("AbilityBox"), TEXT("Move1Box"),
		TEXT("Move2Box"), TEXT("Move3Box"), TEXT("Move4Box")};
	TArray<UComboBoxString*> Combos;
	for (const TCHAR* Name : ComboNames)
	{
		UComboBoxString* Combo = Tree.FindWidget<UComboBoxString>(FName(Name));
		if (!Combo || !Combo->bIsVariable)
		{
			OutError = FString::Printf(TEXT("Required dropdown %s is missing."), Name);
			return false;
		}
		Combos.Add(Combo);
	}
	UButton* Start = Tree.FindWidget<UButton>(FName(TEXT("StartBattleButton")));
	if (Start && Start->GetParent() != Panel)
	{
		OutError = TEXT("Start Battle already exists outside the known panel; no asset was modified.");
		return false;
	}
	Blueprint->Modify();
	Tree.Modify();
	for (UComboBoxString* Combo : Combos)
	{
		Combo->Modify();
		BattleDebugMenuDesignerBuilderPrivate::StyleWhiteDropdown(*Combo);
	}
	if (Status->GetText().ToString() == TEXT("Add a Pokemon to each team, then Arm."))
	{
		Status->Modify();
		Status->SetText(FText::FromString(
			TEXT("Add a Pokemon to each team, then Arm and press Start Battle.")));
	}
	if (!Start)
	{
		const int32 StatusIndex = Panel->GetChildIndex(Status);
		if (StatusIndex == INDEX_NONE)
		{
			OutError = TEXT("The status control is not in the known panel.");
			return false;
		}
		Start = Tree.ConstructWidget<UButton>(UButton::StaticClass(),
			FName(TEXT("StartBattleButton")));
		Start->bIsVariable = true;
		UTextBlock* StartLabel = BattleDebugMenuDesignerBuilderPrivate::MakeText(
			Tree, TEXT(""), TEXT("Start Battle"));
		Blueprint->WidgetVariableNameToGuidMap.Add(
			StartLabel->GetFName(), FGuid::NewGuid());
		Start->AddChild(StartLabel);
		Blueprint->WidgetVariableNameToGuidMap.Add(Start->GetFName(), FGuid::NewGuid());
		CastChecked<UVerticalBoxSlot>(Panel->InsertChildAt(StatusIndex, Start))
			->SetPadding(FMargin(3.f));
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
	}
	else
	{
		FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);
	}
	return Verify(WidgetBlueprint, OutError);
#else
	OutError = TEXT("Widget Blueprint authoring is editor-only.");
	return false;
#endif
}

bool UBattleDebugMenuDesignerBuilder::RefinePlainLayout(
	UObject* WidgetBlueprint, FString& OutError)
{
	if (!Verify(WidgetBlueprint, OutError))
	{
		return false;
	}
#if WITH_EDITOR
	UWidgetBlueprint* Blueprint = CastChecked<UWidgetBlueprint>(WidgetBlueprint);
	UWidgetTree& Tree = *Blueprint->WidgetTree;
	if (UBorder* ExistingBackground = Cast<UBorder>(Tree.RootWidget))
	{
		if (ExistingBackground->GetFName() == FName(TEXT("PlainBackground")))
		{
			const TCHAR* ControlNames[] = {
				TEXT("SideBox"), TEXT("MemberBox"), TEXT("SpeciesBox"),
				TEXT("LevelBox"), TEXT("AbilityBox"), TEXT("Move1Box"),
				TEXT("Move2Box"), TEXT("Move3Box"), TEXT("Move4Box")};
			for (const TCHAR* Name : ControlNames)
			{
				UWidget* Control = Tree.FindWidget(FName(Name));
				if (!Control || !Cast<USizeBox>(Control->GetParent()))
				{
					OutError = TEXT("The refined Designer layout is incomplete.");
					return false;
				}
			}
			return true;
		}
	}
	UScrollBox* Root = Cast<UScrollBox>(Tree.RootWidget);
	UVerticalBox* Panel = Tree.FindWidget<UVerticalBox>(FName(TEXT("ControlsPanel")));
	if (!Root || Root->GetFName() != FName(TEXT("RootScroll")) || !Panel
		|| Root->GetChildAt(0) != Panel)
	{
		OutError = TEXT("The known generated layout has changed; no Designer work was overwritten.");
		return false;
	}
	TArray<UHorizontalBox*> EditableRows;
	for (int32 Index = 0; Index < Panel->GetChildrenCount(); ++Index)
	{
		UHorizontalBox* Row = Cast<UHorizontalBox>(Panel->GetChildAt(Index));
		if (Row && Row->GetChildrenCount() == 2
			&& (Row->GetChildAt(1)->IsA<UComboBoxString>()
				|| Row->GetChildAt(1)->IsA<USpinBox>()))
		{
			EditableRows.Add(Row);
		}
	}
	if (EditableRows.Num() != 9)
	{
		OutError = TEXT("Expected nine unmodified debug input rows; no layout was changed.");
		return false;
	}
	for (UHorizontalBox* Row : EditableRows)
	{
		UWidget* Control = Row->GetChildAt(1);
		const bool bLevel = Control->IsA<USpinBox>();
		Row->RemoveChild(Control);
		USizeBox* Width = Tree.ConstructWidget<USizeBox>();
		Blueprint->WidgetVariableNameToGuidMap.Add(Width->GetFName(), FGuid::NewGuid());
		Width->SetMinDesiredWidth(bLevel ? 130.f : 420.f);
		Width->AddChild(Control);
		Row->AddChildToHorizontalBox(Width);
	}
	UBorder* Background = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(),
		FName(TEXT("PlainBackground")));
	Blueprint->WidgetVariableNameToGuidMap.Add(Background->GetFName(), FGuid::NewGuid());
	Background->SetBrushColor(FLinearColor(0.02f, 0.02f, 0.02f, 0.94f));
	Background->SetPadding(FMargin(10.f));
	Background->SetContent(Root);
	Tree.RootWidget = Background;
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
	return true;
#else
	OutError = TEXT("Widget Blueprint layout authoring is editor-only.");
	return false;
#endif
}
