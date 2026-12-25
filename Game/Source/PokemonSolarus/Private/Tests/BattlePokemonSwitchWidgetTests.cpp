#if WITH_DEV_AUTOMATION_TESTS

#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "Misc/AutomationTest.h"
#include "UI/BattleHUDWidget.h"
#include "UI/BattlePokemonTargetPickerWidget.h"

class FBattlePokemonSwitchWidgetTestFixture
{
public:
	static int32 FocusedIndex(const UBattlePokemonTargetPickerWidget& Widget)
	{
		return Widget.FocusedTargetIndex;
	}

	static bool IsRejectionShown(const UBattlePokemonTargetPickerWidget& Widget)
	{
		return Widget.bShowingRejection;
	}

	static FName CardWidgetName(const int32 VisualSlotIndex)
	{
		return UBattlePokemonTargetPickerWidget::GetCardWidgetNameForVisualSlot(
			VisualSlotIndex);
	}

	static bool MandatoryCancelIsBlocked(
		UBattleHUDWidget& HUD,
		UBattlePokemonTargetPickerWidget& Picker)
	{
		HUD.OpenChildFlowCommand = EBattleUICommand::Pokemon;
		HUD.PokemonTargetPicker = &Picker;
		Picker.MenuMode = EBattlePokemonMenuMode::MandatoryReplacement;
		return !HUD.CloseCommandChildFlow();
	}
};

namespace BattlePokemonSwitchWidgetTests
{
	bool MakeId(const uint64 Value, FBattlerId& Out)
	{
		return FBattlerId::TryCreate(Value, Out);
	}

	bool MakeSlot(const int32 Value, FPartySlotId& Out)
	{
		return FPartySlotId::TryCreate(Value, Out);
	}

	bool MakeActive(FActiveSlotId& Out)
	{
		return FActiveSlotId::TryCreate(
			EBattleSide::Player, EBattlePosition::Left, Out);
	}

	bool MakeTrainer(FTrainerId& Out)
	{
		return FTrainerId::TryCreate(1, Out);
	}

	bool MakeProjection(
		const EBattlePokemonMenuMode Mode,
		FBattlePokemonSwitchProjection& Out)
	{
		FTrainerId Trainer;
		FActiveSlotId ActiveSlot;
		FBattlerId ActiveBattler;
		FPartySlotId SlotOne;
		FPartySlotId SlotTwo;
		if (!MakeTrainer(Trainer) || !MakeActive(ActiveSlot)
			|| !MakeId(11, ActiveBattler)
			|| !MakeSlot(1, SlotOne) || !MakeSlot(2, SlotTwo))
		{
			return false;
		}
		FBattleDecisionRequestSpec Spec;
		Spec.StateVersion = 10;
		Spec.RequestKind = Mode == EBattlePokemonMenuMode::VoluntarySwitch
			? EBattleDecisionRequestKind::Action
			: EBattleDecisionRequestKind::MandatoryReplacement;
		Spec.DecisionOwnerTrainerId = Trainer;
		Spec.ActingBattlerId = Mode == EBattlePokemonMenuMode::VoluntarySwitch
			? ActiveBattler : FBattlerId();
		Spec.ActingSlotId = ActiveSlot;
		Spec.LegalActionKinds.Add(Mode == EBattlePokemonMenuMode::VoluntarySwitch
			? EBattleActionKind::Switch : EBattleActionKind::Replacement);
		Spec.LegalSwitchPartySlots = {SlotOne, SlotTwo};
		Spec.LegalActiveTargets.Add(ActiveSlot);
		FBattleRejection Rejection;
		if (!FBattleDecisionRequest::TryCreate(Spec, Out.Request, Rejection))
		{
			return false;
		}
		Out.Mode = Mode;
		Out.Cards.SetNum(6);
		for (int32 Index = 0; Index < 6; ++Index)
		{
			Out.Cards[Index].VisualSlotIndex = Index;
		}
		const TCHAR* Names[] = {TEXT("Charizard"), TEXT("Venusaur"), TEXT("Blastoise")};
		const FName SpriteIds[] = {
			TEXT("Species.Charizard"), TEXT("Species.Venusaur"), TEXT("Species.Blastoise")};
		for (int32 Index = 0; Index < 3; ++Index)
		{
			FBattlePokemonCardDisplayState& Card = Out.Cards[Index];
			Card.bOccupied = true;
			Card.PokemonSpriteId = SpriteIds[Index];
			Card.PokemonName = FText::FromString(Names[Index]);
			Card.Level = 50;
			Card.CurrentHP = 100;
			Card.MaxHP = 100;
			MakeSlot(Index, Card.NativePartySlotId);
			MakeId(11 + Index, Card.NativeBattlerId);
			Card.bActive = Index == 0 && Mode == EBattlePokemonMenuMode::VoluntarySwitch;
			Card.bSelectable = Index > 0;
		}
		return Out.IsValid();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattlePokemonSwitchWidgetTest,
	"PokemonSolarus.Battle.Step4.PokemonSwitch.Widget.NavigationIntentAndMandatoryCancel",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattlePokemonSwitchWidgetTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattlePokemonSwitchWidgetTests;
	const FName ExpectedCardNames[] = {
		TEXT("PartyCard_01_Battle"), TEXT("PartyCard_04_Battle"),
		TEXT("PartyCard_02_Battle"), TEXT("PartyCard_05_Battle"),
		TEXT("PartyCard_03_Battle"), TEXT("PartyCard_06_Battle")};
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(ExpectedCardNames); ++Index)
	{
		TestEqual(
			FString::Printf(TEXT("Visual slot %d uses its row-major card"), Index + 1),
			FBattlePokemonSwitchWidgetTestFixture::CardWidgetName(Index),
			ExpectedCardNames[Index]);
	}
	UBattlePokemonTargetPickerWidget* Picker =
		NewObject<UBattlePokemonTargetPickerWidget>();
	FBattlePokemonSwitchProjection Voluntary;
	if (!TestTrue(TEXT("A voluntary projection is valid"),
		Picker && MakeProjection(EBattlePokemonMenuMode::VoluntarySwitch, Voluntary)
		&& Picker->ApplySwitchProjection(Voluntary)))
	{
		return false;
	}
	TestEqual(TEXT("Voluntary focus starts on active slot one"),
		FBattlePokemonSwitchWidgetTestFixture::FocusedIndex(*Picker), 0);
	TestTrue(TEXT("Down reaches visual slot three"), Picker->Navigate(FVector2D(0, -1)));
	TestEqual(TEXT("Visual slot three is focused"),
		FBattlePokemonSwitchWidgetTestFixture::FocusedIndex(*Picker), 2);
	TestTrue(TEXT("Right toward blank slot four is consumed without movement"),
		Picker->Navigate(FVector2D(1, 0)));
	TestEqual(TEXT("Missing-card movement preserves focus"),
		FBattlePokemonSwitchWidgetTestFixture::FocusedIndex(*Picker), 2);
	TestTrue(TEXT("Up returns to visual slot one"), Picker->Navigate(FVector2D(0, 1)));
	TestFalse(TEXT("The active card cannot be confirmed"), Picker->ConfirmFocusedTarget());
	TestTrue(TEXT("Illegal confirmation presents rejection"),
		FBattlePokemonSwitchWidgetTestFixture::IsRejectionShown(*Picker));

	int32 IntentCount = 0;
	FBattlePokemonSwitchIntent CapturedIntent;
	Picker->GetSwitchRequestedNativeDelegate().AddLambda(
		[&IntentCount, &CapturedIntent](const FBattlePokemonSwitchIntent& Intent)
		{
			++IntentCount;
			CapturedIntent = Intent;
		});
	TestTrue(TEXT("Right focuses Venusaur"), Picker->Navigate(FVector2D(1, 0)));
	TestTrue(TEXT("A legal reserve emits one exact intent"), Picker->ConfirmFocusedTarget());
	TestEqual(TEXT("Exactly one intent is emitted"), IntentCount, 1);
	TestTrue(TEXT("The emitted intent is valid"), CapturedIntent.IsValid());
	TestEqual(TEXT("The intent preserves the exact request"),
		AreBattleDecisionRequestsExactlyEqual(CapturedIntent.Request, Voluntary.Request), true);

	UClass* ProductionPickerClass = LoadClass<UBattlePokemonTargetPickerWidget>(
		nullptr,
		TEXT("/Game/UI/Pokemon/WBP_PokemonMenu_BattleVisual.WBP_PokemonMenu_BattleVisual_C"));
	FBattlePokemonSwitchProjection DamagedVoluntary = Voluntary;
	DamagedVoluntary.Cards[1].CurrentHP = 25;
	DamagedVoluntary.Cards[0].bHasHeldItem = true;
	DamagedVoluntary.Cards[2].CurrentHP = 0;
	DamagedVoluntary.Cards[2].bFainted = true;
	DamagedVoluntary.Cards[2].bSelectable = false;
	UBattlePokemonTargetPickerWidget* ProductionPicker = ProductionPickerClass
		? NewObject<UBattlePokemonTargetPickerWidget>(
			GetTransientPackage(), ProductionPickerClass)
		: nullptr;
	if (TestNotNull(TEXT("The production Pokemon menu class loads"), ProductionPicker)
		&& TestTrue(TEXT("The production Pokemon menu initializes"), ProductionPicker->Initialize())
		&& TestTrue(TEXT("The production Pokemon menu accepts the projection"),
			ProductionPicker->ApplySwitchProjection(DamagedVoluntary)))
	{
		UWidget* FirstCard = ProductionPicker->GetWidgetFromName(
			TEXT("PartyCard_01_Battle"));
		UWidget* RightCard = ProductionPicker->GetWidgetFromName(
			TEXT("PartyCard_04_Battle"));
		UUserWidget* DamagedCard = Cast<UUserWidget>(RightCard);
		UTextBlock* LevelText = DamagedCard
			? Cast<UTextBlock>(DamagedCard->GetWidgetFromName(TEXT("Text_Level"))) : nullptr;
		UWidget* LevelLabel = DamagedCard
			? DamagedCard->GetWidgetFromName(TEXT("Text_LevelLabel")) : nullptr;
		if (TestNotNull(TEXT("The refined card has live level digits"), LevelText)
			&& TestNotNull(TEXT("The refined card has a separate level label"), LevelLabel))
		{
			TestEqual(TEXT("Level digits use the observed value without a duplicate label"),
				LevelText->GetText().ToString(), FText::AsNumber(DamagedVoluntary.Cards[1].Level).ToString());
			TestEqual(TEXT("An occupied card exposes its non-interactive level label"),
				LevelLabel->GetVisibility(), ESlateVisibility::HitTestInvisible);
		}
		UProgressBar* DamagedHPBar = DamagedCard
			? Cast<UProgressBar>(DamagedCard->GetWidgetFromName(TEXT("Progress_HP")))
			: nullptr;
		if (TestNotNull(TEXT("The damaged production card has an HP bar"), DamagedHPBar))
		{
			TestEqual(TEXT("The green HP bar uses current HP divided by maximum HP"),
				DamagedHPBar->GetPercent(), 0.25f);
		}
		UUserWidget* FaintedCard = Cast<UUserWidget>(ProductionPicker->GetWidgetFromName(
			TEXT("PartyCard_02_Battle")));
		UTextBlock* FaintedHPValue = FaintedCard
			? Cast<UTextBlock>(FaintedCard->GetWidgetFromName(TEXT("Text_HPValue"))) : nullptr;
		UProgressBar* FaintedHPBar = FaintedCard
			? Cast<UProgressBar>(FaintedCard->GetWidgetFromName(TEXT("Progress_HP"))) : nullptr;
		UImage* FaintedImage = FaintedCard
			? Cast<UImage>(FaintedCard->GetWidgetFromName(TEXT("Image_Fainted"))) : nullptr;
		if (TestNotNull(TEXT("A fainted card has a dedicated Fainted image"), FaintedImage))
		{
			if (TestNotNull(TEXT("The Fainted image has an authored texture"),
				FaintedImage->GetBrush().GetResourceObject()))
			{
				TestEqual(TEXT("The dedicated image uses the Fainted texture"),
					FaintedImage->GetBrush().GetResourceObject()->GetPathName(),
					FString(TEXT("/Game/UI/Battle/assets/Others/fainted.fainted")));
			}
			TestEqual(TEXT("The dedicated fainted image is visible"),
				FaintedImage->GetVisibility(), ESlateVisibility::Visible);
			const UCanvasPanelSlot* FaintedImageSlot =
				Cast<UCanvasPanelSlot>(FaintedImage->Slot);
			const UCanvasPanelSlot* FaintedHPBarSlot = FaintedHPBar
				? Cast<UCanvasPanelSlot>(FaintedHPBar->Slot) : nullptr;
			if (TestNotNull(TEXT("The Fainted image has a canvas slot"), FaintedImageSlot)
				&& TestNotNull(TEXT("The fainted card HP bar has a canvas slot"), FaintedHPBarSlot))
			{
				TestTrue(TEXT("The Fainted image renders above the HP bar"),
					FaintedImageSlot->GetZOrder() > FaintedHPBarSlot->GetZOrder());
			}
		}
		if (TestNotNull(TEXT("A fainted card retains its HP-value widget"), FaintedHPValue))
		{
			TestEqual(TEXT("Text_HPValue never shows Fainted"),
				FaintedHPValue->GetText().ToString(), FString());
			TestEqual(TEXT("Text_HPValue is hidden for a fainted Pokemon"),
				FaintedHPValue->GetVisibility(), ESlateVisibility::Collapsed);
		}
		UUserWidget* HeldItemCard = Cast<UUserWidget>(FirstCard);
		UWidget* HeldItem = HeldItemCard
			? HeldItemCard->GetWidgetFromName(TEXT("Border_HeldItemCylinder")) : nullptr;
		if (TestNotNull(TEXT("The occupied production card has a held-item marker"), HeldItem))
		{
			TestEqual(TEXT("The held-item marker appears only when the Pokemon has an item"),
				HeldItem->GetVisibility(), ESlateVisibility::Visible);
		}
		UUserWidget* BlankCard = Cast<UUserWidget>(ProductionPicker->GetWidgetFromName(
			TEXT("PartyCard_05_Battle")));
		const FName BlankCardContentNames[] = {
			TEXT("Text_LevelLabel"),
			TEXT("Border_SpriteBay"),
			TEXT("Border_HPFrame"),
			TEXT("Progress_HP"),
			TEXT("Border_HeldItemCylinder")};
		for (const FName ContentName : BlankCardContentNames)
		{
			UWidget* Content = BlankCard
				? BlankCard->GetWidgetFromName(ContentName) : nullptr;
			if (TestNotNull(
				FString::Printf(TEXT("A blank card has %s to hide"), *ContentName.ToString()),
				Content))
			{
				TestEqual(
					FString::Printf(TEXT("A blank card hides %s"), *ContentName.ToString()),
					Content->GetVisibility(), ESlateVisibility::Collapsed);
			}
		}
		const UCanvasPanelSlot* FirstSlot = FirstCard
			? Cast<UCanvasPanelSlot>(FirstCard->Slot) : nullptr;
		const UCanvasPanelSlot* RightSlot = RightCard
			? Cast<UCanvasPanelSlot>(RightCard->Slot) : nullptr;
		if (TestNotNull(TEXT("The first production card has a canvas slot"), FirstSlot)
			&& TestNotNull(TEXT("The right production card has a canvas slot"), RightSlot))
		{
			const FVector2D ExpectedTranslation =
				RightSlot->GetPosition() - FirstSlot->GetPosition();
			TestTrue(TEXT("The second production card is to the right of the first"),
				ExpectedTranslation.X > 0.0f);
			const FName FocusOverlayNames[] = {
				TEXT("Text_Card01_FocusArrow"),
				TEXT("Border_Card01_FocusTop"),
				TEXT("Border_Card01_FocusBottom"),
				TEXT("Border_Card01_FocusLeft"),
				TEXT("Border_Card01_FocusRight")};
			for (const FName OverlayName : FocusOverlayNames)
			{
				UWidget* Overlay = ProductionPicker->GetWidgetFromName(OverlayName);
				if (TestNotNull(
					FString::Printf(TEXT("%s exists in the production menu"), *OverlayName.ToString()),
					Overlay))
				{
					TestEqual(
						FString::Printf(TEXT("%s starts visible"), *OverlayName.ToString()),
						Overlay->GetVisibility(), ESlateVisibility::Visible);
					TestTrue(
						FString::Printf(TEXT("%s starts on card one"), *OverlayName.ToString()),
						Overlay->GetRenderTransform().Translation.IsNearlyZero());
				}
			}

			TestTrue(TEXT("Right is consumed by the production menu"),
				ProductionPicker->Navigate(FVector2D(1.0f, 0.0f)));
			TestEqual(TEXT("Right focuses the second production card"),
				FBattlePokemonSwitchWidgetTestFixture::FocusedIndex(*ProductionPicker), 1);
			for (const FName OverlayName : FocusOverlayNames)
			{
				UWidget* Overlay = ProductionPicker->GetWidgetFromName(OverlayName);
				if (Overlay)
				{
					TestEqual(
						FString::Printf(TEXT("%s remains visible after Right"), *OverlayName.ToString()),
						Overlay->GetVisibility(), ESlateVisibility::Visible);
					TestTrue(
						FString::Printf(TEXT("%s moves to the right card"), *OverlayName.ToString()),
						Overlay->GetRenderTransform().Translation.Equals(ExpectedTranslation));
				}
			}
		}
	}

	FBattlePokemonSwitchProjection Mandatory;
	TestTrue(TEXT("A mandatory projection opens on the first legal reserve"),
		MakeProjection(EBattlePokemonMenuMode::MandatoryReplacement, Mandatory)
		&& Picker->ApplySwitchProjection(Mandatory));
	TestEqual(TEXT("Mandatory focus starts on the first legal card"),
		FBattlePokemonSwitchWidgetTestFixture::FocusedIndex(*Picker), 1);
	UBattleHUDWidget* HUD = NewObject<UBattleHUDWidget>();
	TestTrue(TEXT("X cannot close mandatory replacement"),
		HUD && FBattlePokemonSwitchWidgetTestFixture::MandatoryCancelIsBlocked(*HUD, *Picker));
	return true;
}

#endif
