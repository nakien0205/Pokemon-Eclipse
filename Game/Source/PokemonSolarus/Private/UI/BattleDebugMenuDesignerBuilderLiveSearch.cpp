#include "UI/BattleDebugMenuDesignerBuilder.h"

#if WITH_EDITOR
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ComboBoxString.h"
#include "Components/HorizontalBox.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "UI/BattleDebugSearchOptionWidget.h"
#include "WidgetBlueprint.h"
#endif

bool UBattleDebugMenuDesignerBuilder::BuildSearchOption(UObject* WidgetBlueprint,
	FString& OutError)
{
	OutError.Reset();
#if WITH_EDITOR
	UWidgetBlueprint* Blueprint = Cast<UWidgetBlueprint>(WidgetBlueprint);
	if (!Blueprint || !Blueprint->WidgetTree || Blueprint->WidgetTree->RootWidget)
	{
		OutError = TEXT("The search option needs an empty Widget Blueprint.");
		return false;
	}
	Blueprint->Modify();
	UWidgetTree& Tree = *Blueprint->WidgetTree;
	Tree.Modify();
	UButton* Button = Tree.ConstructWidget<UButton>(UButton::StaticClass(),
		FName(TEXT("OptionButton")));
	Button->bIsVariable = true;
	UTextBlock* Label = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),
		FName(TEXT("OptionLabel")));
	Label->bIsVariable = true;
	Label->SetText(FText::FromString(TEXT("Choose an option")));
	Label->SetColorAndOpacity(FSlateColor(FLinearColor::Black));
	FSlateFontInfo Font = Label->GetFont();
	Font.Size = 16;
	Label->SetFont(Font);
	Button->AddChild(Label);
	Tree.RootWidget = Button;
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
	return true;
#else
	OutError = TEXT("Search option authoring is editor-only.");
	return false;
#endif
}

bool UBattleDebugMenuDesignerBuilder::UpgradeLiveSearch(UObject* WidgetBlueprint,
	UClass* OptionClass, FString& OutError)
{
	OutError.Reset();
#if WITH_EDITOR
	UWidgetBlueprint* Blueprint = Cast<UWidgetBlueprint>(WidgetBlueprint);
	UWidgetTree* Tree = Blueprint ? Blueprint->WidgetTree : nullptr;
	if (!Tree || !Tree->RootWidget || !OptionClass
		|| !OptionClass->IsChildOf(UBattleDebugSearchOptionWidget::StaticClass())
		|| Tree->FindWidget(FName(TEXT("SlotOverlay"))))
	{
		OutError = TEXT("The saved slot or compiled result row is unavailable.");
		return false;
	}
	const TCHAR* OldNames[] = {TEXT("SpeciesBox"), TEXT("AbilityBox"),
		TEXT("Move1Box"), TEXT("Move2Box"), TEXT("Move3Box"), TEXT("Move4Box")};
	const TCHAR* ArrowNames[] = {TEXT("SpeciesArrow"), TEXT("AbilityArrow"),
		TEXT("Move1Arrow"), TEXT("Move2Arrow"), TEXT("Move3Arrow"),
		TEXT("Move4Arrow")};
	for (const TCHAR* Name : OldNames)
	{
		UComboBoxString* Combo = Tree->FindWidget<UComboBoxString>(FName(Name));
		if (!Combo || !Cast<USizeBox>(Combo->GetParent()))
		{
			OutError = FString::Printf(TEXT("The saved %s control has changed."), Name);
			return false;
		}
	}
	Blueprint->Modify();
	Tree->Modify();
	for (int32 Index = 0; Index < 6; ++Index)
	{
		UComboBoxString* Combo = Tree->FindWidget<UComboBoxString>(FName(OldNames[Index]));
		USizeBox* ArrowWidth = CastChecked<USizeBox>(Combo->GetParent());
		ArrowWidth->Modify();
		ArrowWidth->SetHeightOverride(30.f);
		ArrowWidth->RemoveChild(Combo);
		Combo->Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors);
		UButton* Arrow = Tree->ConstructWidget<UButton>(UButton::StaticClass(),
			FName(ArrowNames[Index]));
		Arrow->bIsVariable = true;
		UTextBlock* Glyph = Tree->ConstructWidget<UTextBlock>();
		Glyph->SetText(FText::FromString(TEXT("▼")));
		Glyph->SetColorAndOpacity(FSlateColor(FLinearColor::Black));
		Arrow->AddChild(Glyph);
		ArrowWidth->AddChild(Arrow);
	}
	UWidget* PreviousRoot = Tree->RootWidget;
	UOverlay* Overlay = Tree->ConstructWidget<UOverlay>(UOverlay::StaticClass(),
		FName(TEXT("SlotOverlay")));
	Overlay->bIsVariable = true;
	Tree->RootWidget = Overlay;
	UOverlaySlot* ContentSlot = Overlay->AddChildToOverlay(PreviousRoot);
	ContentSlot->SetHorizontalAlignment(HAlign_Fill);
	ContentSlot->SetVerticalAlignment(VAlign_Fill);
	USizeBox* Popup = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),
		FName(TEXT("SearchPopupSize")));
	Popup->bIsVariable = true;
	Popup->SetWidthOverride(440.f);
	Popup->SetHeightOverride(220.f);
	Popup->SetVisibility(ESlateVisibility::Collapsed);
	UOverlaySlot* PopupSlot = Overlay->AddChildToOverlay(Popup);
	PopupSlot->SetHorizontalAlignment(HAlign_Left);
	PopupSlot->SetVerticalAlignment(VAlign_Top);
	UBorder* PopupBorder = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),
		FName(TEXT("SearchPopupBorder")));
	PopupBorder->SetBrushColor(FLinearColor::White);
	PopupBorder->SetPadding(FMargin(2.f));
	Popup->AddChild(PopupBorder);
	UScrollBox* Results = Tree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(),
		FName(TEXT("SearchResults")));
	Results->bIsVariable = true;
	PopupBorder->SetContent(Results);
	UBattleDebugSearchOptionWidget* Template =
		Tree->ConstructWidget<UBattleDebugSearchOptionWidget>(OptionClass,
			FName(TEXT("SearchOptionTemplate")));
	Template->bIsVariable = true;
	Results->AddChild(Template);
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
	return true;
#else
	OutError = TEXT("Live search authoring is editor-only.");
	return false;
#endif
}

bool UBattleDebugMenuDesignerBuilder::FitLiveSearchLayout(UObject* WidgetBlueprint,
	FString& OutError)
{
	OutError.Reset();
#if WITH_EDITOR
	UWidgetBlueprint* Blueprint = Cast<UWidgetBlueprint>(WidgetBlueprint);
	UWidgetTree* Tree = Blueprint ? Blueprint->WidgetTree : nullptr;
	UOverlay* Overlay = Tree ? Tree->FindWidget<UOverlay>(FName(TEXT("SlotOverlay"))) : nullptr;
	if (!Overlay || Overlay->GetChildrenCount() < 2)
	{
		OutError = TEXT("The saved live search panel is unavailable.");
		return false;
	}
	const TCHAR* Names[] = {TEXT("SpeciesArrow"), TEXT("AbilityArrow"),
		TEXT("Move1Arrow"), TEXT("Move2Arrow"), TEXT("Move3Arrow"),
		TEXT("Move4Arrow")};
	for (const TCHAR* Name : Names)
	{
		UButton* Arrow = Tree->FindWidget<UButton>(FName(Name));
		if (!Arrow || !Cast<USizeBox>(Arrow->GetParent()))
		{
			OutError = FString::Printf(TEXT("Missing live search arrow %s."), Name);
			return false;
		}
	}
	Blueprint->Modify();
	Tree->Modify();
	UOverlaySlot* ContentSlot = CastChecked<UOverlaySlot>(Overlay->GetChildAt(0)->Slot);
	ContentSlot->Modify();
	ContentSlot->SetHorizontalAlignment(HAlign_Fill);
	ContentSlot->SetVerticalAlignment(VAlign_Fill);
	for (const TCHAR* Name : Names)
	{
		UButton* Arrow = Tree->FindWidget<UButton>(FName(Name));
		USizeBox* Size = CastChecked<USizeBox>(Arrow->GetParent());
		Size->Modify();
		Size->SetHeightOverride(30.f);
	}
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
	return true;
#else
	OutError = TEXT("Live search layout refinement is editor-only.");
	return false;
#endif
}
