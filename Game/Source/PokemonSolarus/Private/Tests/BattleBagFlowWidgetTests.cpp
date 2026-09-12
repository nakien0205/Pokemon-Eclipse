#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleBagItem.h"
#include "BattleTestFactories.h"
#include "Components/TextBlock.h"
#include "Misc/AutomationTest.h"
#include "UI/BattleBagWidget.h"
#include "UI/BattleCommandWidget.h"
#include "UI/BattleHUDWidget.h"
#include "UI/BattlePokemonTargetPickerWidget.h"

class FBattleBagFlowWidgetTestFixture
{
public:
	static void PrepareHUD(
		UBattleHUDWidget& HUD,
		UBattleCommandWidget& CommandUI,
		UBattleBagWidget& Bag,
		UBattlePokemonTargetPickerWidget& TargetPicker,
		UWidget& BagOverlay,
		UWidget& PokemonOverlay)
	{
		HUD.CommandUI = &CommandUI;
		HUD.BagBattleSkeleton = &Bag;
		HUD.PokemonTargetPicker = &TargetPicker;
		HUD.Canvas_BagOverlay = &BagOverlay;
		HUD.Canvas_PokemonOverlay = &PokemonOverlay;
		HUD.bNativeConstructed = true;
		HUD.bHasValidatedDisplayState = true;
		HUD.bPresentationVisible = true;
		HUD.bCommandInputEnabled = true;
		HUD.OpenChildFlowCommand.Reset();
		HUD.bBagTargetPickerOpen = false;
		HUD.SetVisibility(ESlateVisibility::Visible);
		BagOverlay.SetVisibility(ESlateVisibility::Collapsed);
		PokemonOverlay.SetVisibility(ESlateVisibility::Collapsed);
		HUD.BindBagFlowDelegates();
	}

	static int32 GetFocusedCategory(const UBattleBagWidget& Bag)
	{
		return Bag.FocusedCategoryIndex;
	}

	static bool IsShowingRejection(
		const UBattlePokemonTargetPickerWidget& TargetPicker)
	{
		return TargetPicker.bShowingRejection;
	}

	static int32 GetFocusedTargetIndex(
		const UBattlePokemonTargetPickerWidget& TargetPicker)
	{
		return TargetPicker.FocusedTargetIndex;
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

	FBattleDecisionRequest MakeRequest(const uint64 StateVersion = 71)
	{
		FBattleDecisionRequestSpec Spec;
		Spec.StateVersion = StateVersion;
		Spec.RequestKind = EBattleDecisionRequestKind::Action;
		Spec.DecisionOwnerTrainerId = MakeNumericId<FTrainerId>(7101);
		Spec.ActingBattlerId = MakeNumericId<FBattlerId>(7111);
		Spec.ActingSlotId = MakeActiveSlotId(
			EBattleSide::Player,
			EBattlePosition::Left);
		Spec.LegalActionKinds.Add(EBattleActionKind::Bag);
		Spec.LegalItemIds.Add(FBattleBagItemRules::GetHyperPotionId());
		Spec.LegalPartyTargets.Add(MakePartySlotId(0));
		Spec.LegalItemPartyTargets.Add(
			{FBattleBagItemRules::GetHyperPotionId(), MakePartySlotId(0)});

		FBattleDecisionRequest Request;
		FBattleRejection Rejection;
		check(FBattleDecisionRequest::TryCreate(Spec, Request, Rejection));
		return Request;
	}

	FBattleBagProjection MakeProjection(const uint64 StateVersion = 71)
	{
		FBattleBagProjection Projection;
		Projection.Request = MakeRequest(StateVersion);

		FBattleBagItemDisplayState& Item = Projection.Items.AddDefaulted_GetRef();
		Item.ItemDefinitionId = TEXT("Item.HyperPotion");
		Item.Category = EBattleBagDisplayCategory::Medicine;
		Item.DisplayName = FText::FromString(TEXT("Hyper Potion"));
		Item.Description = FText::FromString(
			TEXT("Restores a Pokémon's HP by 120 points"));
		Item.Count = 1;
		Item.NativeItemId = FBattleBagItemRules::GetHyperPotionId();

		FBattleBagPartyTargetDisplayState& Target =
			Projection.PartyTargets.AddDefaulted_GetRef();
		Target.PokemonName = FText::FromString(TEXT("Charizard"));
		Target.PokemonSpriteId = TEXT("Species.Charizard");
		Target.PartySlotIndex = 0;
		Target.Level = 50;
		Target.CurrentHP = 33;
		Target.MaxHP = 153;
		Target.NativePartySlotId = MakePartySlotId(0);
		Target.NativeBattlerId = MakeNumericId<FBattlerId>(7111);
		return Projection;
	}

	FBattleBagProjection MakeProjectionAfterSwitch()
	{
		FBattleDecisionRequestSpec Spec;
		Spec.StateVersion = 72;
		Spec.RequestKind = EBattleDecisionRequestKind::Action;
		Spec.DecisionOwnerTrainerId = MakeNumericId<FTrainerId>(7101);
		Spec.ActingBattlerId = MakeNumericId<FBattlerId>(7113);
		Spec.ActingSlotId = MakeActiveSlotId(
			EBattleSide::Player,
			EBattlePosition::Left);
		Spec.LegalActionKinds.Add(EBattleActionKind::Bag);
		Spec.LegalItemIds.Add(FBattleBagItemRules::GetHyperPotionId());
		for (int32 PartySlotIndex = 0; PartySlotIndex < 3; ++PartySlotIndex)
		{
			const FPartySlotId PartySlotId = MakePartySlotId(PartySlotIndex);
			Spec.LegalPartyTargets.Add(PartySlotId);
			Spec.LegalItemPartyTargets.Add(
				{FBattleBagItemRules::GetHyperPotionId(), PartySlotId});
		}

		FBattleBagProjection Projection = MakeProjection(72);
		FBattleRejection Rejection;
		check(FBattleDecisionRequest::TryCreate(Spec, Projection.Request, Rejection));

		FBattleBagPartyTargetDisplayState& Venusaur =
			Projection.PartyTargets.AddDefaulted_GetRef();
		Venusaur.PokemonName = FText::FromString(TEXT("Venusaur"));
		Venusaur.PokemonSpriteId = TEXT("Species.Venusaur");
		Venusaur.PartySlotIndex = 1;
		Venusaur.Level = 50;
		Venusaur.CurrentHP = 140;
		Venusaur.MaxHP = 140;
		Venusaur.NativePartySlotId = MakePartySlotId(1);
		Venusaur.NativeBattlerId = MakeNumericId<FBattlerId>(7112);

		FBattleBagPartyTargetDisplayState& Blastoise =
			Projection.PartyTargets.AddDefaulted_GetRef();
		Blastoise.PokemonName = FText::FromString(TEXT("Blastoise"));
		Blastoise.PokemonSpriteId = TEXT("Species.Blastoise");
		Blastoise.PartySlotIndex = 2;
		Blastoise.Level = 50;
		Blastoise.CurrentHP = 19;
		Blastoise.MaxHP = 139;
		Blastoise.NativePartySlotId = MakePartySlotId(2);
		Blastoise.NativeBattlerId = MakeNumericId<FBattlerId>(7113);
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
		UBattlePokemonTargetPickerWidget* Target = nullptr;
		UTextBlock* BagOverlay = nullptr;
		UTextBlock* PokemonOverlay = nullptr;
	};

	FFlowObjects MakeFlowObjects()
	{
		FFlowObjects Objects;
		Objects.HUD = NewObject<UBattleHUDWidget>();
		Objects.Command = NewObject<UBattleCommandWidget>(Objects.HUD);
		Objects.Bag = NewObject<UBattleBagWidget>(Objects.HUD);
		Objects.Target = NewObject<UBattlePokemonTargetPickerWidget>(Objects.HUD);
		Objects.BagOverlay = NewObject<UTextBlock>(Objects.HUD);
		Objects.PokemonOverlay = NewObject<UTextBlock>(Objects.HUD);
		check(Objects.Command->ApplyDisplayState(MakeCommandState()));
		check(Objects.Command->Navigate(FVector2D(1.0, 0.0)));
		FBattleBagFlowWidgetTestFixture::PrepareHUD(
			*Objects.HUD,
			*Objects.Command,
			*Objects.Bag,
			*Objects.Target,
			*Objects.BagOverlay,
			*Objects.PokemonOverlay);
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
	TestTrue(TEXT("Confirming Hyper Potion opens the target picker"),
		Objects.HUD->ConfirmCommandChildFlow());
	TestEqual(TEXT("The Bag overlay is concealed"),
		Objects.BagOverlay->GetVisibility(), ESlateVisibility::Collapsed);
	TestEqual(TEXT("The target overlay is visible"),
		Objects.PokemonOverlay->GetVisibility(), ESlateVisibility::Visible);

	TestTrue(TEXT("Cancel from target returns to Bag"),
		Objects.HUD->CloseCommandChildFlow());
	TestTrue(TEXT("The Bag flow remains open"),
		Objects.HUD->IsCommandChildFlowOpen());
	TestTrue(TEXT("Hyper Potion remains confirmable after returning"),
		Objects.HUD->ConfirmCommandChildFlow());
	TestTrue(TEXT("Canceling the target again returns to Bag"),
		Objects.HUD->CloseCommandChildFlow());
	TestTrue(TEXT("Cancel from Bag restores the top-level command"),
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
	FBattleBagFlowExactIntentAndFeedbackTest,
	"PokemonSolarus.Battle.Step3.UI.Bag.ExactIntentRejectionAndFeedback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBattleBagFlowExactIntentAndFeedbackTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattleBagFlowWidgetTests;
	const FFlowObjects Objects = MakeFlowObjects();
	const FBattleBagProjection Projection = MakeProjection();
	FBattleBagUseIntent SubmittedIntent;
	int32 SubmitCount = 0;
	Objects.HUD->GetBagUseRequestedNativeDelegate().AddLambda(
		[&SubmittedIntent, &SubmitCount](const FBattleBagUseIntent& Intent)
		{
			SubmittedIntent = Intent;
			++SubmitCount;
		});

	TestTrue(TEXT("The Bag opens"), Objects.HUD->OpenBattleBag(Projection));
	TestTrue(TEXT("Hyper Potion opens Charizard target selection"),
		Objects.HUD->ConfirmCommandChildFlow());
	TestTrue(TEXT("Confirm submits the target"),
		Objects.HUD->ConfirmCommandChildFlow());
	TestEqual(TEXT("Exactly one intent is emitted"), SubmitCount, 1);
	TestTrue(TEXT("The exact request is preserved"),
		AreBattleDecisionRequestsExactlyEqual(SubmittedIntent.Request, Projection.Request));
	TestEqual(TEXT("The exact item is preserved"),
		SubmittedIntent.ItemId, FBattleBagItemRules::GetHyperPotionId());
	TestEqual(TEXT("The exact party target is preserved"),
		SubmittedIntent.PartySlotId, MakePartySlotId(0));
	TestEqual(TEXT("The exact battler target is preserved"),
		SubmittedIntent.TargetBattlerId, MakeNumericId<FBattlerId>(7111));

	TestTrue(TEXT("The full-HP rejection can remain in target selection"),
		Objects.HUD->PresentBagTargetRejection());
	TestTrue(TEXT("The rejection state is retained"),
		FBattleBagFlowWidgetTestFixture::IsShowingRejection(*Objects.Target));

	FBattleBagItemSelectionIntent StaleItemIntent;
	StaleItemIntent.Request = MakeRequest(72);
	StaleItemIntent.ItemId = FBattleBagItemRules::GetHyperPotionId();
	TestFalse(TEXT("A stale request cannot open a submit-capable target picker"),
		Objects.Target->ApplyTargetProjection(Projection, StaleItemIntent));

	int32 AcknowledgementCount = 0;
	Objects.HUD->GetFeedbackAcknowledgedNativeDelegate().AddLambda(
		[&AcknowledgementCount]() { ++AcknowledgementCount; });
	FBattleBagFlowWidgetTestFixture::SetFeedbackPending(*Objects.HUD);
	TestTrue(TEXT("C or X can acknowledge feedback once"),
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
	TestTrue(TEXT("Hyper Potion opens party target selection"),
		Objects.HUD->ConfirmCommandChildFlow());
	TestEqual(TEXT("The current acting Blastoise is focused"),
		FBattleBagFlowWidgetTestFixture::GetFocusedTargetIndex(*Objects.Target), 2);
	TestTrue(TEXT("Up navigates from Blastoise to Charizard"),
		Objects.HUD->NavigateCommandChildFlow(FVector2D(0.0, 1.0)));
	TestEqual(TEXT("Charizard is focused after Up"),
		FBattleBagFlowWidgetTestFixture::GetFocusedTargetIndex(*Objects.Target), 0);
	TestTrue(TEXT("Right navigates from Charizard to Venusaur"),
		Objects.HUD->NavigateCommandChildFlow(FVector2D(1.0, 0.0)));
	TestEqual(TEXT("Venusaur is focused after Right"),
		FBattleBagFlowWidgetTestFixture::GetFocusedTargetIndex(*Objects.Target), 1);
	TestTrue(TEXT("Left navigates from Venusaur to Charizard"),
		Objects.HUD->NavigateCommandChildFlow(FVector2D(-1.0, 0.0)));
	TestEqual(TEXT("Charizard is focused after Left"),
		FBattleBagFlowWidgetTestFixture::GetFocusedTargetIndex(*Objects.Target), 0);
	TestTrue(TEXT("Down navigates from Charizard to Blastoise"),
		Objects.HUD->NavigateCommandChildFlow(FVector2D(0.0, -1.0)));
	TestEqual(TEXT("Blastoise is focused again after Down"),
		FBattleBagFlowWidgetTestFixture::GetFocusedTargetIndex(*Objects.Target), 2);
	TestTrue(TEXT("Immediate Confirm submits the focused active Pokemon"),
		Objects.HUD->ConfirmCommandChildFlow());
	TestEqual(TEXT("Exactly one active target intent is emitted"), SubmitCount, 1);
	TestEqual(TEXT("The switched active party slot is submitted"),
		SubmittedIntent.PartySlotId, MakePartySlotId(2));
	TestEqual(TEXT("The switched active battler identity is submitted"),
		SubmittedIntent.TargetBattlerId, MakeNumericId<FBattlerId>(7113));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
