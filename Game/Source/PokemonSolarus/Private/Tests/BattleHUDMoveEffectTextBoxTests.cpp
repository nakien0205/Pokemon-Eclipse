#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Misc/AutomationTest.h"
#include "UI/BattleHUDWidget.h"
#include "UObject/Package.h"

class FBattleHUDMoveEffectTextBoxTestFixture final
{
public:
	static void SetTextBox(UBattleHUDWidget& HUD, UWidget* TextBox)
	{
		HUD.Border_BattleTextBox = TextBox;
	}
};

namespace BattleHUDMoveEffectTextBoxTests
{
	const TCHAR* BattleHUDClassPath = TEXT("/Game/UI/Battle/WBP_BattleHUD.WBP_BattleHUD_C");
	const FName TextBoxName(TEXT("Border_BattleTextBox"));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleHUDMoveEffectTextBoxHideRestoreTest,
	"PokemonSolarus.UI.Battle.MoveEffect.TextBox.HidesDuringEffectAndRestores",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleHUDMoveEffectTextBoxHideRestoreTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	UBattleHUDWidget* HUD = NewObject<UBattleHUDWidget>(GetTransientPackage());
	UBorder* TextBox = HUD ? NewObject<UBorder>(HUD) : nullptr;
	if (!TestNotNull(TEXT("HUD exists"), HUD) || !TestNotNull(TEXT("Text box exists"), TextBox))
	{
		return false;
	}

	HUD->SetBattleTextBoxHiddenForMoveEffect(true);
	TestTrue(TEXT("The gate works without a bound text box"),
		HUD->IsBattleTextBoxHiddenForMoveEffect());
	HUD->SetBattleTextBoxHiddenForMoveEffect(false);
	TestFalse(TEXT("The gate reopens without a bound text box"),
		HUD->IsBattleTextBoxHiddenForMoveEffect());

	FBattleHUDMoveEffectTextBoxTestFixture::SetTextBox(*HUD, TextBox);
	TextBox->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	HUD->SetBattleTextBoxHiddenForMoveEffect(true);
	TestEqual(TEXT("A playing move effect hides the text box but keeps its layout space"),
		TextBox->GetVisibility(), ESlateVisibility::Hidden);
	HUD->SetBattleTextBoxHiddenForMoveEffect(true);
	HUD->SetBattleTextBoxHiddenForMoveEffect(false);
	TestEqual(TEXT("Ending the effect restores the authored visibility, even after a repeated hide"),
		TextBox->GetVisibility(), ESlateVisibility::SelfHitTestInvisible);
	TestFalse(TEXT("The gate reports the text box shown again"),
		HUD->IsBattleTextBoxHiddenForMoveEffect());

	HUD->SetBattleTextBoxHiddenForMoveEffect(true);
	TextBox->SetVisibility(ESlateVisibility::Collapsed);
	HUD->SetBattleTextBoxHiddenForMoveEffect(false);
	TestEqual(TEXT("A visibility set while the effect played is kept"),
		TextBox->GetVisibility(), ESlateVisibility::Collapsed);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleHUDMoveEffectTextBoxProductionBindingTest,
	"PokemonSolarus.UI.Battle.MoveEffect.TextBox.ProductionHUDBindsTextBox",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleHUDMoveEffectTextBoxProductionBindingTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattleHUDMoveEffectTextBoxTests;
	UWidgetBlueprintGeneratedClass* HUDClass = Cast<UWidgetBlueprintGeneratedClass>(
		StaticLoadClass(UBattleHUDWidget::StaticClass(), nullptr, BattleHUDClassPath));
	if (!TestNotNull(TEXT("WBP_BattleHUD loads as a widget blueprint class"), HUDClass))
	{
		return false;
	}
	const UWidgetTree* WidgetTree = HUDClass->GetWidgetTreeArchetype();
	if (!TestNotNull(TEXT("WBP_BattleHUD has a widget tree"), WidgetTree))
	{
		return false;
	}
	TestNotNull(TEXT("WBP_BattleHUD names its text box Border_BattleTextBox for the move-effect gate"),
		WidgetTree->FindWidget(TextBoxName));
	return true;
}

#endif
