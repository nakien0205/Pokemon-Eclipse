#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/UserWidget.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Layout/ArrangedChildren.h"
#include "Misc/AutomationTest.h"
#include "Widgets/SWidget.h"

namespace BattleBagWidgetBoundsTests
{
	bool FindGeometry(const TSharedRef<SWidget>& Widget, const FGeometry& Geometry,
		const TSharedPtr<SWidget>& Target, FGeometry& Result)
	{
		if (Widget == Target)
		{
			Result = Geometry;
			return true;
		}
		FArrangedChildren Children(EVisibility::All);
		Widget->ArrangeChildren(Geometry, Children);
		for (int32 Index = 0; Index < Children.Num(); ++Index)
		{
			const FArrangedWidget& Child = Children[Index];
			if (FindGeometry(Child.Widget, Child.Geometry, Target, Result))
			{
				return true;
			}
		}
		return false;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleBagWidgetBoundsTest,
	"PokemonSolarus.Battle.Step8.Bag.LocalDesignBounds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleBagWidgetBoundsTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattleBagWidgetBoundsTests;
	const TCHAR* Names[] = {TEXT("WBP_BagPartyCardSkeleton"), TEXT("WBP_BagItemRowSkeleton")};
	for (const TCHAR* Name : Names)
	{
		const FString Path = FString::Printf(TEXT("/Game/UI/Bag/%s.%s_C"), Name, Name);
		UClass* Class = LoadClass<UUserWidget>(nullptr, *Path);
		if (!TestNotNull(TEXT("Bag child class loads"), Class)) { return false; }
		UUserWidget* Widget = NewObject<UUserWidget>(GetTransientPackage(), Class);
		if (!TestTrue(TEXT("Bag child initializes"), Widget->Initialize())) { return false; }
		USizeBox* Bounds = Cast<USizeBox>(Widget->GetWidgetFromName(TEXT("Size_DesignBounds")));
		if (!TestNotNull(TEXT("Bag child owns fixed local bounds"), Bounds)) { return false; }
		const FVector2D DesignSize(Bounds->GetWidthOverride(), Bounds->GetHeightOverride());
		const bool bParty = FString(Name).Contains(TEXT("PartyCard"));
		UWidget* Canvas = Widget->GetWidgetFromName(
			bParty ? TEXT("Canvas_PartyCardRoot") : TEXT("Canvas_ItemRowRoot"));
		if (!TestNotNull(TEXT("Local canvas exists"), Canvas)) { return false; }
		TestEqual(TEXT("Content is confined to its local canvas"),
			Canvas->GetClipping(), EWidgetClipping::ClipToBounds);
#if WITH_EDITORONLY_DATA
		TestEqual(TEXT("Designer previews the local size"),
			Widget->DesignSizeMode, EDesignPreviewSizeMode::Desired);
#endif
		TArray<FName> MovableNames;
		if (bParty)
		{
			MovableNames = {TEXT("Button_PokemonSpritePlaceholder"), TEXT("Image_Fainted")};
		}
		else
		{
			MovableNames = {TEXT("Button_ItemNamePlaceholder")};
		}
		for (const FName MovableName : MovableNames)
		{
			UWidget* Movable = Widget->GetWidgetFromName(MovableName);
			if (!TestNotNull(TEXT("Movable widget exists"), Movable)) { return false; }
			Movable->SetVisibility(ESlateVisibility::HitTestInvisible);
			UCanvasPanelSlot* Slot = Cast<UCanvasPanelSlot>(Movable->Slot);
			if (!TestNotNull(TEXT("Movable widget has a local canvas slot"), Slot)) { return false; }
			TestTrue(TEXT("Reparented content belongs directly to its card or row"),
				Movable->GetParent() == Canvas);
			const FMargin Original = Slot->GetOffsets();
			const TSharedRef<SWidget> Slate = Widget->TakeWidget();
			for (const float Scale : {0.75f, 1.0f, 1.5f})
			{
				Slate->SlatePrepass();
				TestTrue(TEXT("Pixel edits do not determine the child's desired size"),
					FVector2D(Slate->GetDesiredSize()).Equals(DesignSize, 0.01));
				const FGeometry Root = FGeometry::MakeRoot(
					DesignSize * Scale, FSlateLayoutTransform());
				FGeometry Before, After;
				if (!TestTrue(TEXT("Find original arranged position"),
					FindGeometry(Slate, Root, Movable->GetCachedWidget(), Before))) { return false; }
				FMargin Moved = Original;
				Moved.Top += 1.0f;
				if (Slot->GetAnchors().IsStretchedVertical()) { Moved.Bottom -= 1.0f; }
				Slot->SetOffsets(Moved);
				Slate->SlatePrepass();
				if (!TestTrue(TEXT("Find moved arranged position"),
					FindGeometry(Slate, Root, Movable->GetCachedWidget(), After))) { return false; }
				const FVector2D Delta = FVector2D(After.GetAbsolutePosition())
					- FVector2D(Before.GetAbsolutePosition());
				TestTrue(TEXT("One local pixel moves only by the containing scale"),
					Delta.Equals(FVector2D(0.0, Scale), 0.01));
				TestTrue(TEXT("Moving a child does not resize its canvas"),
					FVector2D(Slate->GetDesiredSize()).Equals(DesignSize, 0.01));
				Slot->SetOffsets(Original);
			}
		}
	}
	return true;
}

#endif
