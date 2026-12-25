#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleBagItem.h"
#include "BattleTestFactories.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/Image.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Misc/AutomationTest.h"
#include "UI/BattleBagWidget.h"
#include "UI/BattleCommandWidget.h"
#include "UI/BattleHUDWidget.h"

class FBattleBagFlowWidgetTestFixture
{
public:
	static void PrepareHUD(
		UBattleHUDWidget& HUD,
		UBattleCommandWidget& CommandUI,
		UBattleBagWidget& Bag,
		UWidget& BagOverlay,
		UWidget& PokemonOverlay)
	{
		HUD.CommandUI = &CommandUI;
		HUD.BagBattleSkeleton = &Bag;
		HUD.Canvas_BagOverlay = &BagOverlay;
		HUD.Canvas_PokemonOverlay = &PokemonOverlay;
		HUD.bNativeConstructed = true;
		HUD.bHasValidatedDisplayState = true;
		HUD.bPresentationVisible = true;
		HUD.bCommandInputEnabled = true;
		HUD.OpenChildFlowCommand.Reset();
		HUD.SetVisibility(ESlateVisibility::Visible);
		BagOverlay.SetVisibility(ESlateVisibility::Collapsed);
		PokemonOverlay.SetVisibility(ESlateVisibility::Collapsed);
		HUD.BindBagFlowDelegates();
	}

	static int32 GetFocusedCategory(const UBattleBagWidget& Bag)
	{
		return Bag.FocusedCategoryIndex;
	}

	static int32 GetFocusedTargetIndex(const UBattleBagWidget& Bag)
	{
		return Bag.FocusedTargetIndex;
	}

	static bool IsShowingRejection(const UBattleBagWidget& Bag)
	{
		return Bag.bShowingTargetRejection;
	}

	static UImage* GetItemSelectionArrow(const UBattleBagWidget& Bag)
	{
		return Bag.ItemSelectionArrow;
	}

	static FName CardWidgetName(const int32 VisualSlotIndex)
	{
		return UBattleBagWidget::GetPartyCardWidgetName(VisualSlotIndex);
	}

	static void SetFeedbackPending(UBattleHUDWidget& HUD)
	{
		HUD.bBattleFeedbackAcknowledgementPending = true;
	}
};

namespace BattleBagFlowWidgetTests
{
	using BattleTest::MakeActiveSlotId;
	using BattleTest::MakeNumericId;
	using BattleTest::MakePartySlotId;

	FBattleDecisionRequest MakeRequest(
		const uint64 StateVersion = 71,
		const FBattlerId ActingBattlerId = MakeNumericId<FBattlerId>(7111))
	{
		FBattleDecisionRequestSpec Spec;
		Spec.StateVersion = StateVersion;
		Spec.RequestKind = EBattleDecisionRequestKind::Action;
		Spec.DecisionOwnerTrainerId = MakeNumericId<FTrainerId>(7101);
		Spec.ActingBattlerId = ActingBattlerId;
		Spec.ActingSlotId = MakeActiveSlotId(
			EBattleSide::Player, EBattlePosition::Left);
		Spec.LegalActionKinds.Add(EBattleActionKind::Bag);
		Spec.LegalItemIds.Add(FBattleBagItemRules::GetHyperPotionId());
		for (int32 PartySlotIndex = 0; PartySlotIndex < 3; ++PartySlotIndex)
		{
			const FPartySlotId PartySlotId = MakePartySlotId(PartySlotIndex);
			Spec.LegalPartyTargets.Add(PartySlotId);
			Spec.LegalItemPartyTargets.Add(
				{FBattleBagItemRules::GetHyperPotionId(), PartySlotId});
		}

		FBattleDecisionRequest Request;
		FBattleRejection Rejection;
		check(FBattleDecisionRequest::TryCreate(Spec, Request, Rejection));
		return Request;
	}

	void AddTarget(
		FBattleBagProjection& Projection,
		const TCHAR* Name,
		const TCHAR* SpriteId,
		const int32 PartySlotIndex,
		const uint64 BattlerId,
		const int32 CurrentHP,
		const int32 MaxHP,
		const bool bHasHeldItem = false)
	{
		FBattleBagPartyTargetDisplayState& Target =
			Projection.PartyTargets.AddDefaulted_GetRef();
		Target.PokemonName = FText::FromString(Name);
		Target.PokemonSpriteId = FName(SpriteId);
		Target.PartySlotIndex = PartySlotIndex;
		Target.Level = 50;
		Target.CurrentHP = CurrentHP;
		Target.MaxHP = MaxHP;
		Target.bHasHeldItem = bHasHeldItem;
		Target.NativePartySlotId = MakePartySlotId(PartySlotIndex);
		Target.NativeBattlerId = MakeNumericId<FBattlerId>(BattlerId);
	}

	FBattleBagProjection MakeProjection(const bool bFullParty = false)
	{
		FBattleBagProjection Projection;
		Projection.Request = MakeRequest();
		FBattleBagItemDisplayState& Item = Projection.Items.AddDefaulted_GetRef();
		Item.ItemDefinitionId = TEXT("Item.HyperPotion");
		Item.Category = EBattleBagDisplayCategory::Medicine;
		Item.DisplayName = FText::FromString(TEXT("Hyper Potion"));
		Item.Description = FText::FromString(
			TEXT("Restores a Pokémon's HP by 120 points"));
		Item.Count = 1;
		Item.NativeItemId = FBattleBagItemRules::GetHyperPotionId();
		AddTarget(
			Projection, TEXT("Charizard"), TEXT("Species.Charizard"),
			0, 7111, 33, 153, true);
		if (bFullParty)
		{
			AddTarget(
				Projection, TEXT("Venusaur"), TEXT("Species.Venusaur"),
				1, 7112, 140, 140);
			AddTarget(
				Projection, TEXT("Blastoise"), TEXT("Species.Blastoise"),
				2, 7113, 0, 139);
		}
		return Projection;
	}

	FBattleBagProjection MakeProjectionAfterSwitch()
	{
		FBattleBagProjection Projection = MakeProjection();
		Projection.Request = MakeRequest(
			72, MakeNumericId<FBattlerId>(7113));
		Projection.PartyTargets.Reset();
		// Mirrors PlayerBattleDisplayOrder after Charizard and Blastoise swap.
		AddTarget(
			Projection, TEXT("Blastoise"), TEXT("Species.Blastoise"),
			2, 7113, 19, 139);
		AddTarget(
			Projection, TEXT("Venusaur"), TEXT("Species.Venusaur"),
			1, 7112, 140, 140);
		AddTarget(
			Projection, TEXT("Charizard"), TEXT("Species.Charizard"),
			0, 7111, 33, 153, true);
		return Projection;
	}

	FBattleCommandDisplayState MakeCommandState()
	{
		FBattleCommandDisplayState State;
		State.NormalPrompt = FText::FromString(TEXT("What will you do?"));
		State.Fight.bAvailable = true;
		State.Bag.bAvailable = true;
		State.Pokemon.bAvailable = false;
		State.Pokemon.UnavailableReason = FText::FromString(TEXT("Unavailable."));
		State.Run.bAvailable = true;
		return State;
	}

	struct FFlowObjects
	{
		UBattleHUDWidget* HUD = nullptr;
		UBattleCommandWidget* Command = nullptr;
		UBattleBagWidget* Bag = nullptr;
		UTextBlock* BagOverlay = nullptr;
		UTextBlock* PokemonOverlay = nullptr;
	};

	FFlowObjects MakeFlowObjects()
	{
		FFlowObjects Objects;
		Objects.HUD = NewObject<UBattleHUDWidget>();
		Objects.Command = NewObject<UBattleCommandWidget>(Objects.HUD);
		Objects.Bag = NewObject<UBattleBagWidget>(Objects.HUD);
		Objects.BagOverlay = NewObject<UTextBlock>(Objects.HUD);
		Objects.PokemonOverlay = NewObject<UTextBlock>(Objects.HUD);
		check(Objects.Command->ApplyDisplayState(MakeCommandState()));
		check(Objects.Command->Navigate(FVector2D(1.0, 0.0)));
		FBattleBagFlowWidgetTestFixture::PrepareHUD(
			*Objects.HUD, *Objects.Command, *Objects.Bag,
			*Objects.BagOverlay, *Objects.PokemonOverlay);
		return Objects;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleBagFlowOpenSelectCancelTest,
	"PokemonSolarus.Battle.Step3.UI.Bag.OpenSelectCancelAndRestore",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBattleBagFlowOpenSelectCancelTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattleBagFlowWidgetTests;
	const FFlowObjects Objects = MakeFlowObjects();
	const FBattleBagProjection Projection = MakeProjection();

	TestTrue(TEXT("The exact Bag projection opens"),
		Objects.HUD->OpenBattleBag(Projection));
	TestEqual(TEXT("Medicine is the initial fixed tab"),
		FBattleBagFlowWidgetTestFixture::GetFocusedCategory(*Objects.Bag), 0);
	TestFalse(TEXT("Fixed tabs do not wrap left from Medicine"),
		Objects.HUD->NavigateCommandChildFlow(FVector2D(-1.0, 0.0)));
	TestTrue(TEXT("A fixed tab can move right"),
		Objects.HUD->NavigateCommandChildFlow(FVector2D(1.0, 0.0)));
	TestFalse(TEXT("An empty category has no confirmable placeholder"),
		Objects.HUD->ConfirmCommandChildFlow());
	TestTrue(TEXT("Returning left restores Medicine"),
		Objects.HUD->NavigateCommandChildFlow(FVector2D(-1.0, 0.0)));
	TestTrue(TEXT("Confirming Hyper Potion enters in-Bag target selection"),
		Objects.HUD->ConfirmCommandChildFlow());
	TestTrue(TEXT("The Bag owns the target mode"),
		Objects.Bag->IsTargetSelectionActive());
	TestEqual(TEXT("The Bag overlay remains visible"),
		Objects.BagOverlay->GetVisibility(), ESlateVisibility::Visible);
	TestEqual(TEXT("The Pokemon overlay remains collapsed"),
		Objects.PokemonOverlay->GetVisibility(), ESlateVisibility::Collapsed);

	TestTrue(TEXT("Cancel from target returns to item browsing"),
		Objects.HUD->CloseCommandChildFlow());
	TestFalse(TEXT("Target mode closes without closing the Bag"),
		Objects.Bag->IsTargetSelectionActive());
	TestTrue(TEXT("The Bag flow remains open"),
		Objects.HUD->IsCommandChildFlowOpen());
	TestTrue(TEXT("Hyper Potion remains confirmable after returning"),
		Objects.HUD->ConfirmCommandChildFlow());
	TestTrue(TEXT("Canceling target mode again returns to item browsing"),
		Objects.HUD->CloseCommandChildFlow());
	TestTrue(TEXT("Cancel from item browsing restores the top-level command"),
		Objects.HUD->CloseCommandChildFlow());
	TestFalse(TEXT("The child flow is closed"),
		Objects.HUD->IsCommandChildFlowOpen());
	EBattleUICommand Focus = EBattleUICommand::Fight;
	TestTrue(TEXT("Command focus remains readable"),
		Objects.Command->TryGetFocusedCommand(Focus));
	TestEqual(TEXT("Exact Bag focus is restored"), Focus, EBattleUICommand::Bag);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleBagFlowExactIntentAndRejectionTest,
	"PokemonSolarus.Battle.Step3.UI.Bag.ExactIntentRejectionAndFeedback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBattleBagFlowExactIntentAndRejectionTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattleBagFlowWidgetTests;
	const FFlowObjects Objects = MakeFlowObjects();
	const FBattleBagProjection Projection = MakeProjection(true);
	FBattleBagUseIntent SubmittedIntent;
	int32 SubmitCount = 0;
	Objects.HUD->GetBagUseRequestedNativeDelegate().AddLambda(
		[&SubmittedIntent, &SubmitCount](const FBattleBagUseIntent& Intent)
		{
			SubmittedIntent = Intent;
			++SubmitCount;
		});

	TestTrue(TEXT("The Bag opens"), Objects.HUD->OpenBattleBag(Projection));
	TestTrue(TEXT("Hyper Potion enters party target selection"),
		Objects.HUD->ConfirmCommandChildFlow());
	TestEqual(TEXT("Card one is the initial active target"),
		FBattleBagFlowWidgetTestFixture::GetFocusedTargetIndex(*Objects.Bag), 0);
	TestTrue(TEXT("Confirm submits the selected card"),
		Objects.HUD->ConfirmCommandChildFlow());
	TestEqual(TEXT("Exactly one intent is emitted"), SubmitCount, 1);
	TestTrue(TEXT("The exact request is preserved"),
		AreBattleDecisionRequestsExactlyEqual(SubmittedIntent.Request, Projection.Request));
	TestEqual(TEXT("The exact item is preserved"),
		SubmittedIntent.ItemId, FBattleBagItemRules::GetHyperPotionId());
	TestEqual(TEXT("The exact party target is preserved"),
		SubmittedIntent.PartySlotId, MakePartySlotId(0));

	TestTrue(TEXT("An illegal target use can show the Bag rejection"),
		Objects.HUD->PresentBagTargetRejection());
	TestTrue(TEXT("The rejection is retained"),
		FBattleBagFlowWidgetTestFixture::IsShowingRejection(*Objects.Bag));
	TestTrue(TEXT("C dismisses the rejection without retrying"),
		Objects.HUD->ConfirmCommandChildFlow());
	TestEqual(TEXT("Dismissal does not emit another intent"), SubmitCount, 1);
	TestFalse(TEXT("C restores the normal description state"),
		FBattleBagFlowWidgetTestFixture::IsShowingRejection(*Objects.Bag));

	TestTrue(TEXT("The rejection can be shown again"),
		Objects.HUD->PresentBagTargetRejection());
	TestTrue(TEXT("X dismisses the rejection without leaving target mode"),
		Objects.HUD->CloseCommandChildFlow());
	TestTrue(TEXT("Target mode remains active after rejection dismissal"),
		Objects.Bag->IsTargetSelectionActive());
	TestFalse(TEXT("X restores the normal description state"),
		FBattleBagFlowWidgetTestFixture::IsShowingRejection(*Objects.Bag));

	TestTrue(TEXT("The rejection can be shown before navigation"),
		Objects.HUD->PresentBagTargetRejection());
	TestTrue(TEXT("Up at the first card is consumed without moving"),
		Objects.HUD->NavigateCommandChildFlow(FVector2D(0.0, 1.0)));
	TestEqual(TEXT("Boundary navigation keeps the first card focused"),
		FBattleBagFlowWidgetTestFixture::GetFocusedTargetIndex(*Objects.Bag), 0);
	TestTrue(TEXT("Boundary navigation does not dismiss the rejection"),
		FBattleBagFlowWidgetTestFixture::IsShowingRejection(*Objects.Bag));
	TestTrue(TEXT("Down moves to a new card"),
		Objects.HUD->NavigateCommandChildFlow(FVector2D(0.0, -1.0)));
	TestEqual(TEXT("The next party card is focused"),
		FBattleBagFlowWidgetTestFixture::GetFocusedTargetIndex(*Objects.Bag), 1);
	TestFalse(TEXT("Changing card dismisses the rejection"),
		FBattleBagFlowWidgetTestFixture::IsShowingRejection(*Objects.Bag));
	TestTrue(TEXT("Confirm submits the newly focused Venusaur card"),
		Objects.HUD->ConfirmCommandChildFlow());
	TestEqual(TEXT("The second card emits a second exact intent"), SubmitCount, 2);
	TestEqual(TEXT("The Venusaur card keeps party-slot identity"),
		SubmittedIntent.PartySlotId, MakePartySlotId(1));
	TestEqual(TEXT("The Venusaur card keeps battler identity"),
		SubmittedIntent.TargetBattlerId, MakeNumericId<FBattlerId>(7112));

	int32 AcknowledgementCount = 0;
	Objects.HUD->GetFeedbackAcknowledgedNativeDelegate().AddLambda(
		[&AcknowledgementCount]() { ++AcknowledgementCount; });
	FBattleBagFlowWidgetTestFixture::SetFeedbackPending(*Objects.HUD);
	TestTrue(TEXT("C or X can acknowledge battle feedback once"),
		Objects.HUD->AcknowledgeBattleFeedback());
	TestFalse(TEXT("A repeated acknowledgement is inert"),
		Objects.HUD->AcknowledgeBattleFeedback());
	TestEqual(TEXT("Feedback continuation broadcasts exactly once"),
		AcknowledgementCount, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleBagFlowSwitchedActiveTargetTest,
	"PokemonSolarus.Battle.Step4.PokemonSwitch.Bag.DefaultTargetTracksActivePokemon",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBattleBagFlowSwitchedActiveTargetTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattleBagFlowWidgetTests;
	const FFlowObjects Objects = MakeFlowObjects();
	const FBattleBagProjection Projection = MakeProjectionAfterSwitch();
	FBattleBagUseIntent SubmittedIntent;
	int32 SubmitCount = 0;
	Objects.HUD->GetBagUseRequestedNativeDelegate().AddLambda(
		[&SubmittedIntent, &SubmitCount](const FBattleBagUseIntent& Intent)
		{
			SubmittedIntent = Intent;
			++SubmitCount;
		});

	TestTrue(TEXT("The Bag opens after switching"),
		Objects.HUD->OpenBattleBag(Projection));
	TestTrue(TEXT("Hyper Potion enters in-Bag party selection"),
		Objects.HUD->ConfirmCommandChildFlow());
	TestEqual(TEXT("The switched active Pokemon occupies card one"),
		FBattleBagFlowWidgetTestFixture::GetFocusedTargetIndex(*Objects.Bag), 0);
	TestTrue(TEXT("Down reaches the second Pokemon-menu position"),
		Objects.HUD->NavigateCommandChildFlow(FVector2D(0.0, -1.0)));
	TestTrue(TEXT("Down reaches the third Pokemon-menu position"),
		Objects.HUD->NavigateCommandChildFlow(FVector2D(0.0, -1.0)));
	TestEqual(TEXT("The third displayed Pokemon is focused"),
		FBattleBagFlowWidgetTestFixture::GetFocusedTargetIndex(*Objects.Bag), 2);
	TestTrue(TEXT("Up returns to the second position"),
		Objects.HUD->NavigateCommandChildFlow(FVector2D(0.0, 1.0)));
	TestTrue(TEXT("Up returns to the active card"),
		Objects.HUD->NavigateCommandChildFlow(FVector2D(0.0, 1.0)));
	TestTrue(TEXT("Confirm submits the displayed active Pokemon"),
		Objects.HUD->ConfirmCommandChildFlow());
	TestEqual(TEXT("Exactly one active target intent is emitted"), SubmitCount, 1);
	TestEqual(TEXT("Display position does not rewrite party identity"),
		SubmittedIntent.PartySlotId, MakePartySlotId(2));
	TestEqual(TEXT("The switched active battler identity is submitted"),
		SubmittedIntent.TargetBattlerId, MakeNumericId<FBattlerId>(7113));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleBagProductionCardPresentationTest,
	"PokemonSolarus.Battle.Step8.Bag.InMenuPartyCardPresentation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleBagProductionCardPresentationTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattleBagFlowWidgetTests;
	UClass* BagClass = LoadClass<UBattleBagWidget>(
		nullptr,
		TEXT("/Game/UI/Bag/WBP_BagBattleSkeleton.WBP_BagBattleSkeleton_C"));
	UBattleBagWidget* Bag = BagClass
		? NewObject<UBattleBagWidget>(GetTransientPackage(), BagClass) : nullptr;
	FBattleBagProjection Projection = MakeProjection(true);
	Projection.PartyTargets[0].Level = 17;
	Projection.PartyTargets[1].Level = 64;
	Projection.PartyTargets[2].Level = 100;
	if (!TestNotNull(TEXT("The production Bag class loads"), Bag)
		|| !TestTrue(TEXT("The production Bag initializes"), Bag->Initialize())
		|| !TestTrue(TEXT("The production Bag accepts the party projection"),
			Bag->ApplyProjection(Projection)))
	{
		return false;
	}

	UUserWidget* FirstCard = Cast<UUserWidget>(Bag->GetWidgetFromName(
		FBattleBagFlowWidgetTestFixture::CardWidgetName(0)));
	UUserWidget* FaintedCard = Cast<UUserWidget>(Bag->GetWidgetFromName(
		FBattleBagFlowWidgetTestFixture::CardWidgetName(2)));
	UCanvasPanel* FirstCardCanvas = FirstCard
		? Cast<UCanvasPanel>(FirstCard->GetWidgetFromName(TEXT("Canvas_PartyCardRoot")))
		: nullptr;
	UTextBlock* LevelText = FirstCard
		? Cast<UTextBlock>(FirstCard->GetWidgetFromName(TEXT("Text_Level")))
		: nullptr;
	if (TestNotNull(TEXT("The first Bag card exposes its level"), LevelText))
	{
		TestEqual(TEXT("The level is a direct Bag-card canvas child"),
			LevelText->GetParent(), static_cast<UPanelWidget*>(FirstCardCanvas));
		TestEqual(TEXT("The projected level is displayed"),
			LevelText->GetText().ToString(), FString(TEXT("17")));
	}
	for (int32 Index = 0; Index < FPartySlotId::PartySize; ++Index)
	{
		UUserWidget* Card = Cast<UUserWidget>(Bag->GetWidgetFromName(
			FBattleBagFlowWidgetTestFixture::CardWidgetName(Index)));
		UTextBlock* LevelLabel = Card
			? Cast<UTextBlock>(Card->GetWidgetFromName(TEXT("Text_LevelLabel")))
			: nullptr;
		UTextBlock* Number = Card
			? Cast<UTextBlock>(Card->GetWidgetFromName(TEXT("Text_Level"))) : nullptr;
		const bool bOccupied = Projection.PartyTargets.IsValidIndex(Index);
		if (TestNotNull(TEXT("Each card owns its level number"), Number))
		{
			TestEqual(TEXT("Each number reflects its own Pokemon's level"),
				Number->GetText().ToString(), bOccupied
					? FText::AsNumber(Projection.PartyTargets[Index].Level).ToString()
					: FString());
			TestEqual(TEXT("Empty cards hide their level number"), Number->GetVisibility(),
				bOccupied ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
		if (TestNotNull(FString::Printf(TEXT("Bag card %d owns its level label"),
			Index + 1), LevelLabel))
		{
			TestEqual(FString::Printf(TEXT("Bag card %d shows its label only when occupied"),
				Index + 1), LevelLabel->GetVisibility(),
				Projection.PartyTargets.IsValidIndex(Index)
					? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
	}
	Projection.PartyTargets[0].Level = 18;
	TestTrue(TEXT("A changed Pokemon level refreshes the Bag"), Bag->ApplyProjection(Projection));
	if (LevelText)
	{
		TestEqual(TEXT("The displayed level updates without a hardcoded preview value"),
			LevelText->GetText().ToString(), FString(TEXT("18")));
	}
	UProgressBar* FirstHP = FirstCard
		? Cast<UProgressBar>(FirstCard->GetWidgetFromName(TEXT("Progress_HP")))
		: nullptr;
	if (TestNotNull(TEXT("The first Bag card owns a live HP progress bar"), FirstHP))
	{
		TestEqual(TEXT("HP progress uses current divided by maximum"),
			FirstHP->GetPercent(), 33.0f / 153.0f);
		TestEqual(TEXT("HP progress masks its fill without shrinking the bar"),
			FirstHP->GetBarFillStyle(), EProgressBarFillStyle::Mask);
		TestEqual(TEXT("The authored HP fill has neutral tint"),
			FirstHP->GetFillColorAndOpacity(), FLinearColor::White);
		const UOverlaySlot* HPSlot = Cast<UOverlaySlot>(FirstHP->Slot);
		if (TestNotNull(TEXT("HP has an authored overlay slot"), HPSlot))
		{
			TestEqual(TEXT("HP fills the authored bar width"),
				HPSlot->GetHorizontalAlignment(), HAlign_Fill);
			TestEqual(TEXT("HP fills the authored bar height"),
				HPSlot->GetVerticalAlignment(), VAlign_Fill);
		}
	}
	UImage* FaintedImage = FaintedCard
		? Cast<UImage>(FaintedCard->GetWidgetFromName(TEXT("Image_Fainted")))
		: nullptr;
	if (TestNotNull(TEXT("A fainted Bag card owns the Fainted image"), FaintedImage))
	{
		if (TestNotNull(TEXT("The Fainted image has an authored texture"),
			FaintedImage->GetBrush().GetResourceObject()))
		{
			TestEqual(TEXT("The Fainted image uses the supplied texture"),
				FaintedImage->GetBrush().GetResourceObject()->GetPathName(),
				FString(TEXT("/Game/UI/Battle/assets/Others/fainted.fainted")));
		}
		TestEqual(TEXT("The Fainted image replaces the HP fill"),
			FaintedImage->GetVisibility(), ESlateVisibility::HitTestInvisible);
	}
	if (TestNotNull(TEXT("The fainted Bag card exists"), FaintedCard))
	{
		TestEqual(TEXT("The fainted Bag card is greyed"),
			FaintedCard->GetRenderOpacity(), 0.55f);
	}

	TestTrue(TEXT("Hyper Potion enters target mode"),
		Bag->ConfirmFocusedSelection());
	if (TestNotNull(TEXT("The focused Bag card exists"), FirstCard))
	{
		TestEqual(TEXT("The focused card enlarges in place"),
			FirstCard->GetRenderTransform().Scale, FVector2D(1.14f));
	}
	TestTrue(TEXT("Down moves focus to the next Bag card"),
		Bag->Navigate(FVector2D(0.0f, -1.0f)));
	if (FirstCard)
	{
		TestEqual(TEXT("The old card returns to normal size"),
			FirstCard->GetRenderTransform().Scale, FVector2D(1.0f));
	}
	UUserWidget* SecondCard = Cast<UUserWidget>(Bag->GetWidgetFromName(
		FBattleBagFlowWidgetTestFixture::CardWidgetName(1)));
	if (TestNotNull(TEXT("The second Bag card exists"), SecondCard))
	{
		TestEqual(TEXT("The newly focused card enlarges"),
			SecondCard->GetRenderTransform().Scale, FVector2D(1.14f));
	}

	UButton* Description = Cast<UButton>(Bag->GetWidgetFromName(
		TEXT("Button_ItemDescriptionPlaceholder")));
	UTextBlock* DescriptionText = Description
		? Cast<UTextBlock>(Description->GetContent()) : nullptr;
	TestTrue(TEXT("The target rejection is displayed in the Bag"),
		Bag->ShowTargetRejection());
	if (TestNotNull(TEXT("The Bag description text exists"), DescriptionText))
	{
		TestEqual(TEXT("The rejection temporarily replaces the description"),
			DescriptionText->GetText().ToString(),
			FString(TEXT("You cannot use that item right now")));
	}
	TestTrue(TEXT("C dismisses the production rejection"),
		Bag->ConfirmFocusedSelection());
	if (DescriptionText)
	{
		TestEqual(TEXT("The item description returns after dismissal"),
			DescriptionText->GetText().ToString(),
			FString(TEXT("Restores a Pokémon's HP by 120 points")));
	}

	UButton* SelectedItemCard = Cast<UButton>(Bag->GetWidgetFromName(
		TEXT("Button_SelectedItemCardPlaceholder")));
	UImage* ItemIcon = SelectedItemCard
		? Cast<UImage>(SelectedItemCard->GetContent()) : nullptr;
	if (TestNotNull(TEXT("The selected item card owns an icon"), ItemIcon))
	{
		TestNotNull(TEXT("The Hyper Potion icon resolves from WBP defaults"),
			ItemIcon->GetBrush().GetResourceObject());
		const FVector2D AuthoredIconSize(ItemIcon->GetBrush().ImageSize);
		TestTrue(TEXT("The authored icon is larger than the native item texture"),
			AuthoredIconSize.X >= 100.0 && AuthoredIconSize.Y >= 100.0);
		TestEqual(TEXT("The icon container does not darken its content"),
			SelectedItemCard->GetColorAndOpacity(), FLinearColor::White);
		const FLinearColor OwnerTint(0.7f, 0.8f, 0.9f, 1.0f);
		ItemIcon->SetColorAndOpacity(OwnerTint);
		FSlateBrush OwnerBrush = ItemIcon->GetBrush();
		OwnerBrush.SetImageSize(FVector2D(128.0, 128.0));
		ItemIcon->SetBrush(OwnerBrush);
		if (FirstHP)
		{
			FirstHP->SetFillColorAndOpacity(OwnerTint);
		}
		TestTrue(TEXT("Refreshing data still accepts the projection"),
			Bag->ApplyProjection(Projection));
		TestEqual(TEXT("Data refresh preserves owner icon size"),
			FVector2D(ItemIcon->GetBrush().ImageSize), FVector2D(128.0, 128.0));
		TestEqual(TEXT("Data refresh preserves owner icon tint"),
			ItemIcon->GetColorAndOpacity(), OwnerTint);
		if (FirstHP)
		{
			TestEqual(TEXT("Data refresh preserves owner HP fill tint"),
				FirstHP->GetFillColorAndOpacity(), OwnerTint);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleBagProductionItemFocusPresentationTest,
	"PokemonSolarus.Battle.Step8.Bag.ItemRowFocusPresentation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleBagProductionItemFocusPresentationTest::RunTest(
	const FString& Parameters)
{
	(void)Parameters;
	using namespace BattleBagFlowWidgetTests;
	UClass* BagClass = LoadClass<UBattleBagWidget>(
		nullptr,
		TEXT("/Game/UI/Bag/WBP_BagBattleSkeleton.WBP_BagBattleSkeleton_C"));
	UBattleBagWidget* Bag = BagClass
		? NewObject<UBattleBagWidget>(GetTransientPackage(), BagClass) : nullptr;
	FBattleBagProjection Projection = MakeProjection();
	FBattleBagItemDisplayState& FullHeal =
		Projection.Items.AddDefaulted_GetRef();
	FullHeal.ItemDefinitionId = TEXT("Item.FullHeal");
	FullHeal.Category = EBattleBagDisplayCategory::Medicine;
	FullHeal.DisplayName = FText::FromString(TEXT("Full Heal"));
	FullHeal.Description = FText::FromString(
		TEXT("Cures a Pokémon's major status condition and confusion"));
	FullHeal.Count = 1;
	FullHeal.NativeItemId = FBattleBagItemRules::GetFullHealId();
	FBattleBagItemDisplayState& Revive =
		Projection.Items.AddDefaulted_GetRef();
	Revive.ItemDefinitionId = TEXT("Item.Revive");
	Revive.Category = EBattleBagDisplayCategory::Medicine;
	Revive.DisplayName = FText::FromString(TEXT("Revive"));
	Revive.Description = FText::FromString(
		TEXT("Revives a fainted Pokémon with half of its maximum HP"));
	Revive.Count = 1;
	Revive.NativeItemId = FBattleBagItemRules::GetReviveId();
	if (!TestNotNull(TEXT("The production Bag class loads"), Bag)
		|| !TestTrue(TEXT("The production Bag initializes"), Bag->Initialize())
		|| !TestTrue(TEXT("The production Bag accepts three Medicine rows"),
			Bag->ApplyProjection(Projection)))
	{
		return false;
	}
	for (int32 RowIndex = 0; RowIndex < 7; ++RowIndex)
	{
		const FString RowName = FString::Printf(
			TEXT("BagItemRow_%02d"), RowIndex + 1);
		UUserWidget* Row = Cast<UUserWidget>(Bag->GetWidgetFromName(
			FName(*RowName)));
		if (TestNotNull(*FString::Printf(
			TEXT("Item row %d remains authored"), RowIndex + 1), Row))
		{
			TestEqual(*FString::Printf(
				TEXT("Item row %d keeps its layout space"), RowIndex + 1),
				Row->GetVisibility(), ESlateVisibility::Visible);
		}
	}

	UUserWidget* FirstItemRow = Cast<UUserWidget>(Bag->GetWidgetFromName(
		TEXT("BagItemRow_01")));
	UUserWidget* SecondItemRow = Cast<UUserWidget>(Bag->GetWidgetFromName(
		TEXT("BagItemRow_02")));
	UUserWidget* ThirdItemRow = Cast<UUserWidget>(Bag->GetWidgetFromName(
		TEXT("BagItemRow_03")));
	UWidget* FirstItemRowRoot = FirstItemRow
		? FirstItemRow->GetWidgetFromName(TEXT("Canvas_ItemRowRoot")) : nullptr;
	UWidget* SecondItemRowRoot = SecondItemRow
		? SecondItemRow->GetWidgetFromName(TEXT("Canvas_ItemRowRoot")) : nullptr;
	UWidget* ThirdItemRowRoot = ThirdItemRow
		? ThirdItemRow->GetWidgetFromName(TEXT("Canvas_ItemRowRoot")) : nullptr;
	UImage* ItemSelectionArrow =
		FBattleBagFlowWidgetTestFixture::GetItemSelectionArrow(*Bag);
	if (TestNotNull(TEXT("The Bag exposes its authored item focus arrow"),
		ItemSelectionArrow))
	{
		TestTrue(TEXT("The arrow begins on the first item row"),
			ItemSelectionArrow->GetParent() == FirstItemRowRoot);
		TestNotNull(TEXT("The arrow keeps its red-arrow texture"),
			ItemSelectionArrow->GetBrush().GetResourceObject());
	}
	TestTrue(TEXT("Down moves item focus to the second row"),
		Bag->Navigate(FVector2D(0.0f, -1.0f)));
	if (ItemSelectionArrow)
	{
		TestEqual(TEXT("The first authored arrow hides when focus moves"),
			ItemSelectionArrow->GetVisibility(), ESlateVisibility::Collapsed);
	}
	ItemSelectionArrow = FBattleBagFlowWidgetTestFixture::GetItemSelectionArrow(*Bag);
	if (TestNotNull(TEXT("The second row owns an authored arrow"), ItemSelectionArrow))
	{
		TestTrue(TEXT("The second arrow belongs to the focused row"),
			ItemSelectionArrow->GetParent() == SecondItemRowRoot);
	}
	TestTrue(TEXT("Down moves item focus to the third row"),
		Bag->Navigate(FVector2D(0.0f, -1.0f)));
	ItemSelectionArrow = FBattleBagFlowWidgetTestFixture::GetItemSelectionArrow(*Bag);
	if (TestNotNull(TEXT("The third row owns an authored arrow"), ItemSelectionArrow))
	{
		TestTrue(TEXT("The third row shows its arrow"),
			ItemSelectionArrow->GetParent() == ThirdItemRowRoot);
	}
	TestTrue(TEXT("Down wraps item focus to the first row"),
		Bag->Navigate(FVector2D(0.0f, -1.0f)));
	ItemSelectionArrow = FBattleBagFlowWidgetTestFixture::GetItemSelectionArrow(*Bag);
	if (TestNotNull(TEXT("Wrap restores the first authored arrow"), ItemSelectionArrow))
	{
		TestTrue(TEXT("The arrow wraps to the first row"),
			ItemSelectionArrow->GetParent() == FirstItemRowRoot);
	}
	TestTrue(TEXT("Confirm transfers focus to the party cards"),
		Bag->ConfirmFocusedSelection());
	if (ItemSelectionArrow)
	{
		TestEqual(TEXT("The item arrow hides in target mode"),
			ItemSelectionArrow->GetVisibility(), ESlateVisibility::Collapsed);
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
