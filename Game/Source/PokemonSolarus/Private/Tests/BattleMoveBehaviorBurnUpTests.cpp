#if WITH_DEV_AUTOMATION_TESTS

// Batch 23b MoveBehavior rows, Gen VII rules: Burn Up needs a Fire user and takes that type away when
// it hits, until the user leaves the field. The harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "../Battle/BattleTypeLoss.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorBurnUpPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	const TCHAR* const BurnUp = TEXT("Move.BurnUp");
	const TCHAR* const SwordsDance = TEXT("Move.SwordsDance");
	inline const FSide FireOnly = {TEXT("Species.Arcanine"), TEXT("Ability.Justified"), 50, 100};
	inline const FSide Moltres = {TEXT("Species.Moltres"), TEXT("Ability.Pressure"), 50, 100};

	/** The user acts first against a bulky target that only raises its Attack. */
	FScenario MakeBurnUp(const TCHAR* Label, const int32 Turns = 1)
	{
		FScenario S{Label, BurnUp};
		S.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 100, 50};
		S.OpponentMove = SwordsDance;
		S.Dice.DamageRoll = 0;
		S.Dice.Secondary = 99;
		S.Turns = Turns;
		return S;
	}

	bool HasBurnedUp(const FOutcome& O)
	{
		return O.PlayerVolatiles.Contains(BattleTypeLoss::GetBurnedUpId());
	}

	bool ExpectLost(FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("The Fire type is gone"), HasBurnedUp(O));
	}

	bool ExpectKept(FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("The Fire type stays"), HasBurnedUp(O));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorBurnUpUseTest,
	"PokemonSolarus.Battle.MoveBehavior.BurnUp.Use",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorBurnUpUseTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorBurnUpPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	Check(*this, Catalog, MakeBurnUp(TEXT("Burn Up twice"), 2), [](FAutomationTestBase& T, const FOutcome& O)
		{
			return ExpectLost(T, O)
				&& T.TestTrue(TEXT("Only the first use hits"),
					O.DamageEventsByTurn == TArray<int32>({1, 0}))
				&& T.TestEqual(TEXT("The second use fails"), O.PlayerMoveFailures, 1)
				&& T.TestEqual(TEXT("Both uses spend PP"), O.PlayerMovePPSpent, 2);
		});
	FScenario Water = MakeBurnUp(TEXT("A user that never was Fire"));
	Water.Player = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 100};
	Check(*this, Catalog, Water, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return ExpectKept(T, O)
				&& T.TestEqual(TEXT("No damage"), O.TargetHPLost, 0)
				&& T.TestEqual(TEXT("It fails"), O.PlayerMoveFailures, 1);
		});

	FScenario Substitute = MakeBurnUp(TEXT("Into a Substitute"));
	Substitute.OpponentMove = TEXT("Move.Substitute");
	Substitute.Opponent.Speed = 200;
	Check(*this, Catalog, Substitute, ExpectLost);
	FScenario Protect = MakeBurnUp(TEXT("Into Protect"));
	Protect.OpponentMove = TEXT("Move.Protect");
	Check(*this, Catalog, Protect, ExpectKept);
	FScenario FlashFire = MakeBurnUp(TEXT("Into Flash Fire"));
	FlashFire.Opponent = {TEXT("Species.Ninetales"), TEXT("Ability.FlashFire"), 100, 50};
	Check(*this, Catalog, FlashFire, ExpectKept);
	FScenario Miss = MakeBurnUp(TEXT("A miss"));
	Miss.OpponentStartStages = {{EBattleStat::Evasion, 6}};
	Miss.Dice.Accuracy = 99;
	Check(*this, Catalog, Miss, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestTrue(TEXT("Missed"), O.bMissed) && ExpectKept(T, O); });

	FScenario Back = MakeBurnUp(TEXT("Back after a switch"), 4);
	Back.bPlayerReserve = true;
	Back.PlayerSwitchTurn = 1;
	Back.PlayerSwitchBackTurn = 2;
	Check(*this, Catalog, Back, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("It hits again"), O.DamageEventsByTurn == TArray<int32>({1, 0, 0, 1}))
				&& T.TestEqual(TEXT("It never fails"), O.PlayerMoveFailures, 0);
		});

	FScenario Frozen = MakeBurnUp(TEXT("A frozen Fire user thaws"));
	Frozen.PlayerStatus = FBattleMajorStatusRules::GetFreezeId();
	Check(*this, Catalog, Frozen, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return ExpectLost(T, O) && T.TestFalse(TEXT("Thawed"), O.PlayerMajorStatus.IsValid());
		});
	FScenario StaysFrozen = MakeBurnUp(TEXT("A frozen user without Fire stays frozen"), 2);
	StaysFrozen.OpponentTurnMoves = {TEXT("Move.IceBeam"), SwordsDance};
	StaysFrozen.OpponentMove = TEXT("Move.IceBeam");
	StaysFrozen.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 60, 50};
	StaysFrozen.Player = FireOnly;
	StaysFrozen.Dice.Secondary = 0;
	Check(*this, Catalog, StaysFrozen, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Still frozen"), O.PlayerMajorStatus, FBattleMajorStatusRules::GetFreezeId())
				&& T.TestEqual(TEXT("The second use never starts"), O.PlayerMovePPSpent, 1);
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorBurnUpTypesTest,
	"PokemonSolarus.Battle.MoveBehavior.BurnUp.Types",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorBurnUpTypesTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorBurnUpPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	/** Runs the scenario and its control, whose user does Swords Dance instead of Burn Up. */
	const auto RunBoth = [this, &Catalog](FScenario S, FOutcome& Burned, FOutcome& Control)
	{
		FString Error;
		const bool bBurned = TryRun(Catalog, S, Burned, Error);
		if (!TestTrue(FString::Printf(TEXT("%s runs: %s"), S.Label, *Error), bBurned)) return false;
		(S.PlayerFirstTurnMove != nullptr ? S.PlayerFirstTurnMove : S.Move) = SwordsDance;
		const bool bControl = TryRun(Catalog, S, Control, Error);
		return TestTrue(FString::Printf(TEXT("%s control runs: %s"), S.Label, *Error), bControl);
	};
	FOutcome Burned;
	FOutcome Control;

	FScenario Flamethrower = MakeBurnUp(TEXT("No same-type bonus for Fire"), 2);
	Flamethrower.Move = TEXT("Move.Flamethrower");
	Flamethrower.PlayerFirstTurnMove = BurnUp;
	if (RunBoth(Flamethrower, Burned, Control))
	{
		TestEqual(TEXT("The bonus is gone"),
			(Burned.LastUseDamage * 6144 + 2047) / 4096, Control.LastUseDamage);
	}
	// Charizard keeps Flying: Water drops from 2x to 1x, Rock from 4x to 2x.
	for (const TCHAR* Move : {TEXT("Move.Surf"), TEXT("Move.RockThrow")})
	{
		FScenario Weakness = MakeBurnUp(Move);
		Weakness.Opponent.Level = 45; // Survives Burn Up, and its 4x hit leaves the user standing.
		Weakness.OpponentMove = Move;
		if (RunBoth(Weakness, Burned, Control))
		{
			const int32 Taken = Burned.PlayerHPBefore - Burned.PlayerHPAfter;
			TestTrue(FString::Printf(TEXT("%s hurts and leaves HP"), Move), Taken > 0 && Control.PlayerHPAfter > 0);
			TestEqual(FString::Printf(TEXT("%s takes half"), Move),
				Taken * 2, Control.PlayerHPBefore - Control.PlayerHPAfter);
		}
	}
	FScenario Burn = MakeBurnUp(TEXT("It can be burned"));
	Burn.OpponentMove = TEXT("Move.WillOWisp");
	if (RunBoth(Burn, Burned, Control))
	{
		TestEqual(TEXT("Burned"), Burned.PlayerMajorStatus, FBattleMajorStatusRules::GetBurnId());
		TestFalse(TEXT("A Fire user is not"), Control.PlayerMajorStatus.IsValid());
	}

	// A pure Fire user has no type left; every rule that reads types still works.
	FScenario Typeless = MakeBurnUp(TEXT("No type left"), 4);
	Typeless.Player = FireOnly;
	Typeless.Opponent.Level = 45;
	Typeless.PlayerTurnMoves = {BurnUp, SwordsDance};
	Typeless.PlayerSpareMove = SwordsDance;
	Typeless.OpponentMove = TEXT("Move.Sandstorm");
	Typeless.OpponentSpareMove = TEXT("Move.LeechSeed");
	Typeless.OpponentTurnMoves = {
		TEXT("Move.Sandstorm"), TEXT("Move.LeechSeed"), TEXT("Move.RockThrow"), TEXT("Move.GrassyTerrain")};
	Typeless.bResolveLastEndTurn = true;
	Check(*this, Catalog, Typeless, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return ExpectLost(T, O)
				&& T.TestTrue(TEXT("Seeded"), O.PlayerVolatiles.Contains(FBattleVolatileRules::GetLeechSeedId()))
				&& T.TestTrue(TEXT("Hurt"), O.PlayerHPAfter < O.PlayerMaxHP);
		});

	FScenario Roost{TEXT("Burn Up, then Roost"), TEXT("Move.Roost")};
	Roost.Player = Moltres;
	Roost.PlayerFirstTurnMove = BurnUp;
	Roost.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 60, 50};
	Roost.OpponentMove = TEXT("Move.Tackle");
	Roost.OpponentTurnMoves = {TEXT("Move.Tackle"), TEXT("Move.Earthquake")};
	Roost.Turns = 2;
	Check(*this, Catalog, Roost, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return ExpectLost(T, O)
				&& T.TestEqual(TEXT("Roost works"), O.PlayerMoveFailures, 0)
				&& T.TestTrue(TEXT("Earthquake hits the user on the ground"),
					O.PlayerHPAfterTurn[1] < O.PlayerMaxHP);
		});

	FScenario Copy{TEXT("Transform copies the loss"), TEXT("Move.Transform")};
	Copy.Player = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	Copy.Opponent = {TEXT("Species.Charizard"), TEXT("Ability.Blaze"), 30, 100};
	Copy.OpponentMove = BurnUp;
	Check(*this, Catalog, Copy, ExpectLost);
	FScenario Replace{TEXT("Transform into a target with its types"), TEXT("Move.Transform")};
	Replace.PlayerFirstTurnMove = BurnUp;
	Replace.OpponentMove = SwordsDance;
	Replace.Turns = 2;
	Check(*this, Catalog, Replace, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Transformed"), O.Forms.CountTransformations(PlayerBattler), 1)
				&& ExpectKept(T, O);
		});
	return true;
}

#endif
