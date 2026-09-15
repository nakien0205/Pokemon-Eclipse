#if WITH_DEV_AUTOMATION_TESTS

#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Misc/AutomationTest.h"
#include "UI/BattlePokemonHealthPanel.h"
#include "UObject/UObjectGlobals.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleHealthPanelRefinementTest,
	"PokemonSolarus.Battle.Step8.HealthPanel.DisplayBindings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBattleHealthPanelRefinementTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	UClass* PanelClass = LoadClass<UBattlePokemonHealthPanel>(nullptr,
		TEXT("/Game/UI/Battle/WBP_BattlePokemonHealthPanel.WBP_BattlePokemonHealthPanel_C"));
	if (!TestNotNull(TEXT("The authored health panel loads"), PanelClass))
	{
		return false;
	}
	UBattlePokemonHealthPanel* Panel = NewObject<UBattlePokemonHealthPanel>(
		GetTransientPackage(), PanelClass);
	Panel->Initialize();
	const auto SlateWidget = Panel->TakeWidget();
	UTextBlock* Level = Cast<UTextBlock>(Panel->GetWidgetFromName(TEXT("Text_Level")));
	UTextBlock* HP = Cast<UTextBlock>(Panel->GetWidgetFromName(TEXT("Text_HPValue")));
	UWidget* PlayerBacking = Panel->GetWidgetFromName(TEXT("Border_StatusBacking"));
	UWidget* OpponentBacking = Panel->GetWidgetFromName(TEXT("Border_StatusBacking_Opponent"));
	UWidget* EXP = Panel->GetWidgetFromName(TEXT("Border_EXPPlaceholder"));
	UProgressBar* EXPFill = Cast<UProgressBar>(
		Panel->GetWidgetFromName(TEXT("Progress_EXPPlaceholder")));
	if (!TestNotNull(TEXT("Level binding exists"), Level)
		|| !TestNotNull(TEXT("Exact HP binding exists"), HP)
		|| !TestNotNull(TEXT("Player status backing exists"), PlayerBacking)
		|| !TestNotNull(TEXT("Opponent status backing exists"), OpponentBacking)
		|| !TestNotNull(TEXT("EXP placeholder exists"), EXP)
		|| !TestNotNull(TEXT("EXP placeholder fill exists"), EXPFill))
	{
		return false;
	}
	TestTrue(TEXT("Player HP state is accepted"), Panel->ApplyDisplayState(
		FText::FromString(TEXT("Charizard")), 29, 31, true));
	Panel->SetPokemonLevel(11);
	TestEqual(TEXT("Level shows the observed numeral"), Level->GetText().ToString(), FString(TEXT("11")));
	TestEqual(TEXT("HP uses reference slash spacing"), HP->GetText().ToString(), FString(TEXT("29/31")));
	TestEqual(TEXT("Player status backing is selected for exact HP"), PlayerBacking->GetVisibility(),
		ESlateVisibility::HitTestInvisible);
	TestEqual(TEXT("Opponent status backing is hidden for exact HP"), OpponentBacking->GetVisibility(),
		ESlateVisibility::Collapsed);
	TestTrue(TEXT("Player EXP placeholder is visible"), EXP->IsVisible());
	TestEqual(TEXT("EXP is empty, not invented progress"), EXPFill->GetPercent(), 0.0f);
	Panel->AnimateHPTo(7, 31, 0.5f);
	Panel->CompleteHPAnimation();
	TestEqual(TEXT("Animation retains exact HP formatting"), HP->GetText().ToString(), FString(TEXT("7/31")));
	Panel->SetExactHPVisible(false);
	TestEqual(TEXT("Player status backing is hidden for opponents"), PlayerBacking->GetVisibility(),
		ESlateVisibility::Collapsed);
	TestEqual(TEXT("Opponent status backing is selected for opponents"), OpponentBacking->GetVisibility(),
		ESlateVisibility::HitTestInvisible);
	TestEqual(TEXT("Opponent exact HP stays hidden"), HP->GetVisibility(), ESlateVisibility::Collapsed);
	TestEqual(TEXT("Opponent EXP track stays hidden"), EXP->GetVisibility(), ESlateVisibility::Collapsed);
	TestEqual(TEXT("Opponent EXP fill stays hidden"), EXPFill->GetVisibility(), ESlateVisibility::Collapsed);
	Panel->SetPokemonLevel(0);
	TestTrue(TEXT("Unavailable level clears rather than invents a value"), Level->GetText().IsEmpty());
	return true;
}

#endif
