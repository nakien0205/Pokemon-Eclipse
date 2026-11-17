#if WITH_DEV_AUTOMATION_TESTS

#include "BattleCanonicalIntegrationTestSupport.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

namespace BattleDexPart2FlinchMultiHitPrivate
{
	using namespace BattleCanonicalIntegrationTestSupport;

	struct FFlinchCase
	{
		const TCHAR* Name;
		int32 Chance;
		bool bMinimizeRule;
	};

	struct FMultiHitCase
	{
		const TCHAR* Name;
		int32 Minimum;
		int32 Maximum;
	};

	const FFlinchCase FlinchMoves[] = {
		{TEXT("Move.AirSlash"), 30, false}, {TEXT("Move.ZenHeadbutt"), 20, false},
		{TEXT("Move.Headbutt"), 30, false}, {TEXT("Move.Astonish"), 30, false},
		{TEXT("Move.DarkPulse"), 20, false}, {TEXT("Move.DragonRush"), 20, true},
		{TEXT("Move.HyperFang"), 10, false}, {TEXT("Move.Extrasensory"), 10, false},
		{TEXT("Move.BoneClub"), 10, false}, {TEXT("Move.Waterfall"), 20, false},
		{TEXT("Move.IcicleCrash"), 30, false}, {TEXT("Move.RollingKick"), 30, false},
		{TEXT("Move.HeartStamp"), 30, false}, {TEXT("Move.IronHead"), 30, false},
		{TEXT("Move.Stomp"), 30, true}, {TEXT("Move.Steamroller"), 30, true},
	};

	const FMultiHitCase MultiHitMoves[] = {
		{TEXT("Move.FuryAttack"), 2, 5}, {TEXT("Move.FurySwipes"), 2, 5},
		{TEXT("Move.DoubleSlap"), 2, 5}, {TEXT("Move.RockBlast"), 2, 5},
		{TEXT("Move.SpikeCannon"), 2, 5}, {TEXT("Move.CometPunch"), 2, 5},
		{TEXT("Move.PinMissile"), 2, 5}, {TEXT("Move.Barrage"), 2, 5},
		{TEXT("Move.BoneRush"), 2, 5}, {TEXT("Move.IcicleSpear"), 2, 5},
		{TEXT("Move.DoubleKick"), 2, 2}, {TEXT("Move.DoubleHit"), 2, 2},
		{TEXT("Move.DualChop"), 2, 2}, {TEXT("Move.Bonemerang"), 2, 2},
	};

	const FBattleMoveDefinition* FindDamagingMove(
		FAutomationTestBase& Test, const FCatalogFixture& Fixture, const TCHAR* Name)
	{
		const FBattleMoveDefinition* Move = Fixture.Catalog.FindMove(
			MakeDefinitionId<FMoveId>(Name));
		if (!Test.TestNotNull(*FString::Printf(TEXT("%s is catalog-backed"), Name), Move))
		{
			return nullptr;
		}
		Test.TestTrue(TEXT("damaging category"),
			Move->Category == EBattleMoveCategory::Physical
				|| Move->Category == EBattleMoveCategory::Special);
		Test.TestTrue(TEXT("positive power"), Move->Power > 0);
		Test.TestEqual(TEXT("single selected opponent"), Move->TargetClass,
			EBattleTargetClass::SelectedOpponent);
		Test.TestTrue(TEXT("blocked by Protect"),
			EnumHasAllFlags(Move->Flags, EBattleMoveFlags::BlockedByProtect));
		return Test.TestEqual(TEXT("two descriptors"), Move->Effects.Num(), 2) ? Move : nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleDexPart2FlinchMultiHitCatalogTest,
	"PokemonSolarus.Battle.DexPart2.FlinchMultiHit.ProductionCatalogRows",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleDexPart2FlinchMultiHitCatalogTest::RunTest(const FString& Parameters)
{
	using namespace BattleDexPart2FlinchMultiHitPrivate;
	FCatalogFixture Fixture;
	FString Error;
	if (!TestTrue(TEXT("production catalog loads"),
		TryLoadProductionFixture(*this, Fixture, Error)))
	{
		AddError(Error);
		return false;
	}
	for (const FFlinchCase& Case : FlinchMoves)
	{
		const FBattleMoveDefinition* Move = FindDamagingMove(*this, Fixture, Case.Name);
		if (Move == nullptr)
		{
			continue;
		}
		TestEqual(TEXT("damage first"), Move->Effects[0].Kind, EBattleMoveEffectKind::Damage);
		const FBattleMoveEffectDescriptor& Flinch = Move->Effects[1];
		TestEqual(TEXT("secondary applies a condition"), Flinch.Kind,
			EBattleMoveEffectKind::ApplyCondition);
		TestEqual(TEXT("secondary is Flinch"), Flinch.ConditionId,
			FBattleVolatileRules::GetFlinchId());
		TestEqual(TEXT("flinch chance numerator"), Flinch.ChanceNumerator, Case.Chance);
		TestEqual(TEXT("flinch chance denominator"), Flinch.ChanceDenominator, 100);
		TestEqual(TEXT("Minimize rule matches Gen VII"),
			EnumHasAllFlags(Move->Flags, EBattleMoveFlags::MinimizedTargetHitAndDamage),
			Case.bMinimizeRule);
	}
	for (const FMultiHitCase& Case : MultiHitMoves)
	{
		const FBattleMoveDefinition* Move = FindDamagingMove(*this, Fixture, Case.Name);
		if (Move == nullptr)
		{
			continue;
		}
		TestEqual(TEXT("hit count first"), Move->Effects[0].Kind, EBattleMoveEffectKind::MultiHit);
		TestEqual(TEXT("minimum hits"), Move->Effects[0].MinimumCount, Case.Minimum);
		TestEqual(TEXT("maximum hits"), Move->Effects[0].MaximumCount, Case.Maximum);
		TestEqual(TEXT("damage second"), Move->Effects[1].Kind, EBattleMoveEffectKind::Damage);
	}
	return true;
}

#endif
