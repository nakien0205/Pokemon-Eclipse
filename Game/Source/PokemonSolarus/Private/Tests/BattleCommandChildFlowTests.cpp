#if WITH_DEV_AUTOMATION_TESTS

#include "Components/TextBlock.h"
#include "Misc/AutomationTest.h"
#include "UI/BattleCommandWidget.h"
#include "UI/BattleHUDWidget.h"

class FBattleCommandChildFlowTestFixture
{
public:
	static void Prepare(
		UBattleHUDWidget& HUD,
		UBattleCommandWidget& CommandUI,
		UWidget& BagOverlay,
		UWidget& PokemonOverlay)
	{
		HUD.CommandUI = &CommandUI;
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
	}

	static void RemovePokemonOverlay(UBattleHUDWidget& HUD)
	{
		HUD.Canvas_PokemonOverlay = nullptr;
	}
};

namespace BattleCommandChildFlowTests
{
	FBattleCommandDisplayState MakeState()
	{
		FBattleCommandDisplayState State;
		State.NormalPrompt = FText::FromString(TEXT("What will you do?"));
		State.Fight.bAvailable = true;
		State.Bag.bAvailable = false;
		State.Bag.UnavailableReason = FText::FromString(TEXT("Bag unavailable."));
		State.Pokemon.bAvailable = false;
		State.Pokemon.UnavailableReason = FText::FromString(TEXT("Pokemon unavailable."));
		State.Run.bAvailable = true;
		return State;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleCommandChildFlowOpenCloseTest,
	"PokemonSolarus.Battle.Step2.CommandChildFlows.OpenCloseAndRestore",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBattleCommandChildFlowOpenCloseTest::RunTest(const FString& Parameters)
{
	UBattleHUDWidget* HUD = NewObject<UBattleHUDWidget>();
	UBattleCommandWidget* CommandUI = NewObject<UBattleCommandWidget>(HUD);
	UTextBlock* BagOverlay = NewObject<UTextBlock>(HUD);
	UTextBlock* PokemonOverlay = NewObject<UTextBlock>(HUD);
	if (!TestNotNull(TEXT("HUD exists"), HUD)
		|| !TestNotNull(TEXT("Command UI exists"), CommandUI)
		|| !TestNotNull(TEXT("Bag overlay exists"), BagOverlay)
		|| !TestNotNull(TEXT("Pokemon overlay exists"), PokemonOverlay))
	{
		return false;
	}

	TestTrue(TEXT("Command state applies"),
		CommandUI->ApplyDisplayState(BattleCommandChildFlowTests::MakeState()));
	TestTrue(TEXT("Bag receives focus"), CommandUI->Navigate(FVector2D(1.0, 0.0)));
	FBattleCommandChildFlowTestFixture::Prepare(
		*HUD, *CommandUI, *BagOverlay, *PokemonOverlay);

	TestTrue(TEXT("Focused Bag opens"), HUD->OpenCommandChildFlow(EBattleUICommand::Bag));
	TestTrue(TEXT("A child flow is open"), HUD->IsCommandChildFlowOpen());
	TestEqual(TEXT("Bag overlay is visible"),
		BagOverlay->GetVisibility(), ESlateVisibility::Visible);
	TestEqual(TEXT("Pokemon overlay stays collapsed"),
		PokemonOverlay->GetVisibility(), ESlateVisibility::Collapsed);
	TestEqual(TEXT("Command presentation is concealed"),
		CommandUI->GetVisibility(), ESlateVisibility::Collapsed);
	TestFalse(TEXT("Command input is disabled"), HUD->IsCommandInputEnabled());
	TestFalse(TEXT("A second open is rejected"),
		HUD->OpenCommandChildFlow(EBattleUICommand::Bag));

	TestTrue(TEXT("Cancel path closes the child"), HUD->CloseCommandChildFlow());
	TestFalse(TEXT("No child remains open"), HUD->IsCommandChildFlowOpen());
	TestEqual(TEXT("Bag overlay collapses"),
		BagOverlay->GetVisibility(), ESlateVisibility::Collapsed);
	TestEqual(TEXT("Command presentation returns"),
		CommandUI->GetVisibility(), ESlateVisibility::Visible);
	EBattleUICommand Focus = EBattleUICommand::Fight;
	TestTrue(TEXT("Focus remains readable"), CommandUI->TryGetFocusedCommand(Focus));
	TestEqual(TEXT("Exact Bag focus is restored"), Focus, EBattleUICommand::Bag);
	TestFalse(TEXT("Closing twice is a no-op"), HUD->CloseCommandChildFlow());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleCommandChildFlowRejectsInvalidStateTest,
	"PokemonSolarus.Battle.Step2.CommandChildFlows.RejectsInvalidState",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBattleCommandChildFlowRejectsInvalidStateTest::RunTest(const FString& Parameters)
{
	UBattleHUDWidget* HUD = NewObject<UBattleHUDWidget>();
	UBattleCommandWidget* CommandUI = NewObject<UBattleCommandWidget>(HUD);
	UTextBlock* BagOverlay = NewObject<UTextBlock>(HUD);
	UTextBlock* PokemonOverlay = NewObject<UTextBlock>(HUD);
	TestTrue(TEXT("Command state applies"),
		CommandUI->ApplyDisplayState(BattleCommandChildFlowTests::MakeState()));
	FBattleCommandChildFlowTestFixture::Prepare(
		*HUD, *CommandUI, *BagOverlay, *PokemonOverlay);

	TestFalse(TEXT("Wrong focused child is rejected"),
		HUD->OpenCommandChildFlow(EBattleUICommand::Pokemon));
	TestFalse(TEXT("Fight is not a child flow"),
		HUD->OpenCommandChildFlow(EBattleUICommand::Fight));
	FBattleCommandChildFlowTestFixture::RemovePokemonOverlay(*HUD);
	TestFalse(TEXT("Missing overlay binding rejects open"),
		HUD->OpenCommandChildFlow(EBattleUICommand::Bag));
	TestEqual(TEXT("Bag stays collapsed after rejection"),
		BagOverlay->GetVisibility(), ESlateVisibility::Collapsed);
	return true;
}

#endif
