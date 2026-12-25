#if WITH_DEV_AUTOMATION_TESTS

// Batch 22b MoveBehavior rows, Gen VII rules: Water Sport and Mud Sport cut the base power of every
// Fire or Electric move to 1352/4096 for five turns. The harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleFieldSideConditions.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorFieldPowerPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	const TCHAR* const WaterSport = TEXT("Move.WaterSport");
	const TCHAR* const MudSport = TEXT("Move.MudSport");
	const TCHAR* const Flamethrower = TEXT("Move.Flamethrower");
	const TCHAR* const Thunderbolt = TEXT("Move.Thunderbolt");
	const TCHAR* const SwordsDance = TEXT("Move.SwordsDance");

	/** Base power 90 after the sport's 1352/4096: 29.7, rounded. */
	constexpr int32 FullPower = 90;
	constexpr int32 CutPower = 30;

	/** Special damage at level 50 with the 100% roll, no critical hit, and neutral effectiveness. */
	int32 ExpectedDamage(const FOutcome& O, const int32 Power, const bool bSameType, const bool bRain)
	{
		const int32 Attack = O.Forms.Get(PlayerBattler).PermanentStats.SpecialAttack;
		const int32 Defense = O.Forms.Get(OpponentBattler).PermanentStats.SpecialDefense;
		const auto Scale = [](const int32 Value, const int32 ModifierQ12)
			{ return (Value * ModifierQ12 + 2047) / 4096; };
		int32 Damage = 22 * Power * Attack / Defense / 50 + 2;
		if (bRain) Damage = Scale(Damage, 2048);
		return bSameType ? Scale(Damage, 6144) : Damage;
	}

	/** Charizard against a neutral, bulky target. */
	FScenario MakeAttack(const TCHAR* Label, const TCHAR* Move)
	{
		FScenario S{Label, Move};
		S.Opponent = Bulky;
		S.Dice.Secondary = 99;
		S.Dice.DamageRoll = 0;  // The 100% roll.
		return S;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorSportsTest,
	"PokemonSolarus.Battle.MoveBehavior.FieldPower.Sports",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorSportsTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorFieldPowerPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const auto Expect = [](const int32 Power, const bool bSameType, const bool bRain = false)
	{
		return [Power, bSameType, bRain](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("Damage"), O.LastUseDamage,
					ExpectedDamage(O, Power, bSameType, bRain));
			};
	};
	Check(*this, Catalog, MakeAttack(TEXT("Flamethrower alone"), Flamethrower), Expect(FullPower, true));
	Check(*this, Catalog, MakeAttack(TEXT("Thunderbolt alone"), Thunderbolt), Expect(FullPower, false));

	// Either side's sport weakens the player's move, and only the matching type.
	struct FSportCase
	{
		const TCHAR* Label;
		const TCHAR* PlayerSport;
		const TCHAR* OpponentSport;
		bool bFireCut;
		bool bElectricCut;
	};
	const FSportCase Cases[] = {
		{TEXT("The user's Water Sport"), WaterSport, nullptr, true, false},
		{TEXT("The target's Water Sport"), SwordsDance, WaterSport, true, false},
		{TEXT("The user's Mud Sport"), MudSport, nullptr, false, true},
		{TEXT("The target's Mud Sport"), SwordsDance, MudSport, false, true},
		{TEXT("Both sports"), WaterSport, MudSport, true, true}};
	for (const FSportCase& Case : Cases)
	{
		for (const bool bFire : {true, false})
		{
			FScenario S = MakeAttack(Case.Label, bFire ? Flamethrower : Thunderbolt);
			S.PlayerFirstTurnMove = Case.PlayerSport;
			S.Turns = 2;
			if (Case.OpponentSport != nullptr)
			{
				S.OpponentMove = Case.OpponentSport;
			}
			const bool bCut = bFire ? Case.bFireCut : Case.bElectricCut;
			Check(*this, Catalog, S, Expect(bCut ? CutPower : FullPower, bFire));
		}
	}

	FScenario Left = MakeAttack(TEXT("The effect stays when its user leaves"), Flamethrower);
	Left.PlayerFirstTurnMove = WaterSport;
	Left.bPlayerReserve = true;
	Left.PlayerSwitchTurn = 1;
	Left.PlayerSwitchBackTurn = 2;
	Left.Turns = 4;
	Check(*this, Catalog, Left, Expect(CutPower, true));

	for (const TCHAR* Sport : {WaterSport, MudSport})
	{
		FScenario Repeat = MakeAttack(TEXT("A second use fails"), Sport);
		Repeat.Turns = 2;
		Check(*this, Catalog, Repeat, [](FAutomationTestBase& T, const FOutcome& O)
			{ return T.TestEqual(TEXT("Failures"), O.PlayerMoveFailures, 1); });
	}

	for (const int32 AttackTurn : {5, 6})
	{
		FScenario Lasts = MakeAttack(TEXT("Five turns, the first included"), Flamethrower);
		Lasts.PlayerFirstTurnMove = WaterSport;
		Lasts.PlayerSpareMove = SwordsDance;
		Lasts.PlayerTurnMoves = {WaterSport};
		while (Lasts.PlayerTurnMoves.Num() < AttackTurn - 1)
		{
			Lasts.PlayerTurnMoves.Add(SwordsDance);
		}
		Lasts.PlayerTurnMoves.Add(Flamethrower);
		Lasts.Turns = AttackTurn;
		Check(*this, Catalog, Lasts, Expect(AttackTurn == 5 ? CutPower : FullPower, true));
	}

	FScenario Rain = MakeAttack(TEXT("With rain"), Flamethrower);
	Rain.PlayerFirstTurnMove = WaterSport;
	Rain.OpponentMove = TEXT("Move.RainDance");
	Rain.Turns = 2;
	Check(*this, Catalog, Rain, Expect(CutPower, true, true));
	return true;
}

#endif
