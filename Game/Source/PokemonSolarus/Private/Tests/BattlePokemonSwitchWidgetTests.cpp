#if WITH_DEV_AUTOMATION_TESTS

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
