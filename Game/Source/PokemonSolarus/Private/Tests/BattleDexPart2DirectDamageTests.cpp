#if WITH_DEV_AUTOMATION_TESTS

#include "BattleCanonicalIntegrationTestSupport.h"
#include "Battle/BattleDirectDamage.h"
#include "Misc/AutomationTest.h"

namespace BattleDexPart2DirectDamagePrivate
{
	using namespace BattleCanonicalIntegrationTestSupport;

	struct FMoveCase
	{
		const TCHAR* Name;
		EPokemonType Type;
		EBattleMoveCategory Category;
		int32 Accuracy;
		int32 PP;
		bool bContact;
		EBattleDirectDamageKind Kind;
		int32 Numerator;
		int32 Denominator;
	};

	const FMoveCase Moves[] = {
		{TEXT("Move.SonicBoom"), EPokemonType::Normal, EBattleMoveCategory::Special,
			90, 20, false, EBattleDirectDamageKind::FixedAmount, 20, 1},
		{TEXT("Move.DragonRage"), EPokemonType::Dragon, EBattleMoveCategory::Special,
			100, 10, false, EBattleDirectDamageKind::FixedAmount, 40, 1},
		{TEXT("Move.SeismicToss"), EPokemonType::Fighting, EBattleMoveCategory::Physical,
			100, 20, true, EBattleDirectDamageKind::UserLevel, 0, 1},
		{TEXT("Move.NightShade"), EPokemonType::Ghost, EBattleMoveCategory::Special,
			100, 15, false, EBattleDirectDamageKind::UserLevel, 0, 1},
		{TEXT("Move.SuperFang"), EPokemonType::Normal, EBattleMoveCategory::Physical,
			90, 10, true, EBattleDirectDamageKind::TargetCurrentHPFraction, 1, 2},
		{TEXT("Move.Fissure"), EPokemonType::Ground, EBattleMoveCategory::Physical,
			30, 5, false, EBattleDirectDamageKind::OneHitKnockOut, 0, 1},
		{TEXT("Move.Guillotine"), EPokemonType::Normal, EBattleMoveCategory::Physical,
			30, 5, true, EBattleDirectDamageKind::OneHitKnockOut, 0, 1},
		{TEXT("Move.HornDrill"), EPokemonType::Normal, EBattleMoveCategory::Physical,
			30, 5, true, EBattleDirectDamageKind::OneHitKnockOut, 0, 1},
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleDexPart2DirectDamageCatalogTest,
	"PokemonSolarus.Battle.DirectDamage.ProductionCatalogRows",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleDexPart2DirectDamageCatalogTest::RunTest(const FString& Parameters)
{
	using namespace BattleDexPart2DirectDamagePrivate;
	FCatalogFixture Fixture;
	FString Error;
	if (!TestTrue(TEXT("production catalog loads"),
		TryLoadProductionFixture(*this, Fixture, Error)))
	{
		AddError(Error);
		return false;
	}
	for (const FMoveCase& Case : Moves)
	{
		const FBattleMoveDefinition* Move = Fixture.Catalog.FindMove(
			MakeDefinitionId<FMoveId>(Case.Name));
		if (!TestNotNull(*FString::Printf(TEXT("%s is catalog-backed"), Case.Name), Move))
		{
			continue;
		}
		TestEqual(TEXT("type"), Move->Type, Case.Type);
		TestEqual(TEXT("category"), Move->Category, Case.Category);
		TestEqual(TEXT("direct-damage moves author no power"), Move->Power, 0);
		TestFalse(TEXT("accuracy is numeric"), Move->bAlwaysHits);
		TestEqual(TEXT("accuracy"), Move->Accuracy, Case.Accuracy);
		TestEqual(TEXT("PP"), Move->BasePP, Case.PP);
		TestEqual(TEXT("target class"), Move->TargetClass,
			EBattleTargetClass::SelectedOpponent);
		TestEqual(TEXT("contact flag"),
			EnumHasAllFlags(Move->Flags, EBattleMoveFlags::MakesContact), Case.bContact);
		TestTrue(TEXT("blocked by Protect"),
			EnumHasAllFlags(Move->Flags, EBattleMoveFlags::BlockedByProtect));
		TestTrue(TEXT("direct-damage authoring is valid"),
			FBattleDirectDamageRules::IsMoveDefinitionValid(*Move));
		TestEqual(TEXT("direct-damage kind"),
			FBattleDirectDamageRules::GetMoveKind(*Move), Case.Kind);
		if (TestEqual(TEXT("one descriptor"), Move->Effects.Num(), 1))
		{
			TestEqual(TEXT("magnitude numerator"),
				Move->Effects[0].MagnitudeNumerator, Case.Numerator);
			TestEqual(TEXT("magnitude denominator"),
				Move->Effects[0].MagnitudeDenominator, Case.Denominator);
		}
	}
	return true;
}

#endif
