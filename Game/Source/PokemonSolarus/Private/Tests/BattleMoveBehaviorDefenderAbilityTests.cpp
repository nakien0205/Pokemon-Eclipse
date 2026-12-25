#if WITH_DEV_AUTOMATION_TESTS

// Ability Batch 1 MoveBehavior rows: defender abilities that change what a hit does to
// their holder (Gen VII). Battle Armor and Shell Armor block critical hits; Sturdy keeps a
// full-HP holder at 1 HP and blocks one-hit KO moves; Water Absorb, Volt Absorb, and Dry
// Skin turn a matching move into a 1/4 heal; Dry Skin also takes 1.25x from Fire and
// heals or hurts 1/8 at the end of a rain or sun turn; Damp stops self-destructing moves;
// Multiscale halves damage at full HP; Marvel Scale raises Defense 1.5x under a major
// status. A Mold Breaker attacker ignores every one of them. The harness is
// BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleMajorStatus.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorDefenderAbilityPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	/** Runs a scenario whose outcome feeds a comparison, reporting a test error when it cannot run. */
	bool TryRunForComparison(FAutomationTestBase& Test, const FBattleDefinitionCatalog& Catalog,
		const FScenario& Scenario, FOutcome& OutOutcome)
	{
		FString Error;
		if (TryRun(Catalog, Scenario, OutOutcome, Error))
		{
			return true;
		}
		Test.AddError(FString::Printf(TEXT("%s: %s"), Scenario.Label, *Error));
		return false;
	}

	inline const FSide MoldBreaker = {TEXT("Species.Excadrill"), TEXT("Ability.MoldBreaker"), 50, 100};
	inline const FSide WaterUser = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 100};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorCriticalImmunityAbilityTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.CriticalImmunity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorCriticalImmunityAbilityTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorDefenderAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	auto NoCritical = [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("A forced critical draw does not crit"), O.bCritical)
			&& T.TestTrue(TEXT("The hit still deals damage"), O.TargetHPLost > 0);
	};
	FScenario BattleArmor{TEXT("Tackle into Battle Armor"), TEXT("Move.Tackle")};
	BattleArmor.Opponent = {TEXT("Species.Kabutops"), TEXT("Ability.BattleArmor"), 50, 50};
	BattleArmor.Dice.Critical = 0;
	Check(*this, Catalog, BattleArmor, NoCritical);
	FScenario ShellArmor{TEXT("Tackle into Shell Armor"), TEXT("Move.Tackle")};
	ShellArmor.Opponent = {TEXT("Species.Cloyster"), TEXT("Ability.ShellArmor"), 50, 50};
	ShellArmor.Dice.Critical = 0;
	Check(*this, Catalog, ShellArmor, NoCritical);

	FScenario Broken{TEXT("Mold Breaker Tackle into Battle Armor"), TEXT("Move.Tackle")};
	Broken.Player = MoldBreaker;
	Broken.Opponent = BattleArmor.Opponent;
	Broken.Dice.Critical = 0;
	Check(*this, Catalog, Broken, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Mold Breaker lands the critical hit"), O.bCritical);
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorSturdyAbilityTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.Sturdy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorSturdyAbilityTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorDefenderAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;
	const FSide Sturdy = {TEXT("Species.Golem"), TEXT("Ability.Sturdy"), 50, 50};

	// Hydro Pump at +6 Sp. Atk is a sure 4x knockout on Golem.
	FScenario FullHP{TEXT("Sturdy at full HP"), TEXT("Move.HydroPump")};
	FullHP.Player = WaterUser;
	FullHP.Opponent = Sturdy;
	FullHP.PlayerStartStages = {{EBattleStat::SpecialAttack, 6}};
	Check(*this, Catalog, FullHP, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("The knockout hit leaves 1 HP"), O.TargetHPAfter, 1);
		});
	FScenario Hurt = FullHP;
	Hurt.Label = TEXT("Sturdy below full HP");
	Hurt.Opponent.CurrentHP = 100;
	Check(*this, Catalog, Hurt, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Below full HP the holder faints"), O.TargetHPAfter, 0);
		});
	FScenario Broken = FullHP;
	Broken.Label = TEXT("Mold Breaker Earthquake into Sturdy");
	Broken.Move = TEXT("Move.Earthquake");
	Broken.Player = MoldBreaker;
	Broken.PlayerStartStages = {{EBattleStat::Attack, 6}};
	Check(*this, Catalog, Broken, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Mold Breaker knocks the holder out"), O.TargetHPAfter, 0);
		});

	for (const TCHAR* OneHitKnockout : {TEXT("Move.Fissure"), TEXT("Move.HornDrill")})
	{
		FScenario Blocked{TEXT("One-hit KO into Sturdy"), OneHitKnockout};
		Blocked.Opponent = Sturdy;
		Check(*this, Catalog, Blocked, [](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestTrue(TEXT("Sturdy blocks the one-hit KO"), O.bImmune)
					&& T.TestEqual(TEXT("The holder keeps its HP"), O.TargetHPLost, 0);
			});
	}
	FScenario BrokenFissure{TEXT("Mold Breaker Fissure into Sturdy"), TEXT("Move.Fissure")};
	BrokenFissure.Player = MoldBreaker;
	BrokenFissure.Opponent = Sturdy;
	Check(*this, Catalog, BrokenFissure, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Mold Breaker's Fissure knocks the holder out"), O.TargetHPAfter, 0);
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorTypeAbsorbAbilityTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.TypeAbsorb",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorTypeAbsorbAbilityTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorDefenderAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	auto HealsAQuarter = [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("The move does not affect the holder"), O.bImmune)
			&& T.TestEqual(TEXT("The holder heals 1/4 of its max HP"),
				O.TargetHPAfter, FMath::Min(O.TargetMaxHP, 50 + O.TargetMaxHP / 4));
	};
	FScenario Water{TEXT("Hydro Pump into Water Absorb"), TEXT("Move.HydroPump")};
	Water.Player = WaterUser;
	Water.Opponent = {TEXT("Species.Vaporeon"), TEXT("Ability.WaterAbsorb"), 50, 50, 50};
	Check(*this, Catalog, Water, HealsAQuarter);
	FScenario Volt{TEXT("Thunderbolt into Volt Absorb"), TEXT("Move.Thunderbolt")};
	Volt.Opponent = {TEXT("Species.Jolteon"), TEXT("Ability.VoltAbsorb"), 50, 50, 50};
	Check(*this, Catalog, Volt, HealsAQuarter);
	FScenario DryWater{TEXT("Hydro Pump into Dry Skin"), TEXT("Move.HydroPump")};
	DryWater.Player = WaterUser;
	DryWater.Opponent = {TEXT("Species.Jynx"), TEXT("Ability.DrySkin"), 50, 50, 50};
	Check(*this, Catalog, DryWater, HealsAQuarter);

	FScenario FullHP = Water;
	FullHP.Label = TEXT("Hydro Pump into a full-HP Water Absorb");
	FullHP.Opponent.CurrentHP = INDEX_NONE;
	Check(*this, Catalog, FullHP, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("The move does not affect the holder"), O.bImmune)
				&& T.TestEqual(TEXT("The holder stays at full HP"), O.TargetHPAfter, O.TargetMaxHP);
		});
	FScenario Broken = Water;
	Broken.Label = TEXT("Mold Breaker Hydro Pump into Water Absorb");
	Broken.Player = MoldBreaker;
	Check(*this, Catalog, Broken, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestFalse(TEXT("Mold Breaker's move connects"), O.bImmune)
				&& T.TestTrue(TEXT("The holder takes damage"), O.TargetHPAfter < 50);
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorDrySkinAbilityTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.DrySkin",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorDrySkinAbilityTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorDefenderAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;
	const FSide DrySkin = {TEXT("Species.Jynx"), TEXT("Ability.DrySkin"), 50, 50};

	// A level 30 Charizard's +2 Flamethrower cannot knock out a level 50 Jynx, even at
	// 1.25x, and deals enough damage that rounding stays inside the ratio bounds.
	FScenario Fire{TEXT("Flamethrower into Dry Skin"), TEXT("Move.Flamethrower")};
	Fire.Player.Level = 30;
	Fire.PlayerStartStages = {{EBattleStat::SpecialAttack, 2}};
	Fire.Opponent = DrySkin;
	FScenario Plain = Fire;
	Plain.Label = TEXT("Flamethrower into Oblivious Jynx");
	Plain.Opponent.Ability = TEXT("Ability.Oblivious");
	FScenario Broken = Fire;
	Broken.Label = TEXT("Mold Breaker Flamethrower into Dry Skin");
	Broken.Player = MoldBreaker;
	Broken.Player.Level = 30;
	FScenario BrokenPlain = Broken;
	BrokenPlain.Label = TEXT("Mold Breaker Flamethrower into Oblivious Jynx");
	BrokenPlain.Opponent.Ability = TEXT("Ability.Oblivious");
	FOutcome FireOutcome, PlainOutcome, BrokenOutcome, BrokenPlainOutcome;
	if (!TryRunForComparison(*this, Catalog, Fire, FireOutcome)
		|| !TryRunForComparison(*this, Catalog, Plain, PlainOutcome)
		|| !TryRunForComparison(*this, Catalog, Broken, BrokenOutcome)
		|| !TryRunForComparison(*this, Catalog, BrokenPlain, BrokenPlainOutcome))
	{
		return false;
	}
	if (!TestTrue(TEXT("Fire damage to Dry Skin is about 1.25x"),
		FireOutcome.TargetHPAfter > 0
		&& FireOutcome.TargetHPLost * 100 >= PlainOutcome.TargetHPLost * 120
		&& FireOutcome.TargetHPLost * 100 <= PlainOutcome.TargetHPLost * 130))
	{
		AddInfo(FString::Printf(TEXT("Fire damage: %d with Dry Skin (%d HP left), %d without"),
			FireOutcome.TargetHPLost, FireOutcome.TargetHPAfter, PlainOutcome.TargetHPLost));
	}
	TestEqual(TEXT("Mold Breaker ignores the Fire weakness"),
		BrokenOutcome.TargetHPLost, BrokenPlainOutcome.TargetHPLost);

	// The holder sets the weather itself, then the end of turn applies it.
	FScenario Rain{TEXT("Dry Skin in rain"), TEXT("Move.RainDance")};
	Rain.Player = {TEXT("Species.Jynx"), TEXT("Ability.DrySkin"), 50, 100, 50};
	Rain.Opponent = Bulky;
	Rain.bResolveLastEndTurn = true;
	Check(*this, Catalog, Rain, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Rain heals 1/8 of max HP at the end of the turn"),
				O.PlayerHPAfter, FMath::Min(O.PlayerMaxHP, 50 + FMath::Max(1, O.PlayerMaxHP / 8)));
		});
	FScenario Sun{TEXT("Dry Skin in sun"), TEXT("Move.SunnyDay")};
	Sun.Player = {TEXT("Species.Jynx"), TEXT("Ability.DrySkin"), 50, 100};
	Sun.Opponent = Bulky;
	Sun.bResolveLastEndTurn = true;
	Check(*this, Catalog, Sun, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Sun deals 1/8 of max HP at the end of the turn"),
				O.PlayerHPAfter, O.PlayerMaxHP - FMath::Max(1, O.PlayerMaxHP / 8));
		});
	FScenario Clear{TEXT("Dry Skin without weather"), TEXT("Move.Harden")};
	Clear.Player = Rain.Player;
	Clear.Opponent = Bulky;
	Clear.bResolveLastEndTurn = true;
	Check(*this, Catalog, Clear, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("No weather leaves HP unchanged"), O.PlayerHPAfter, 50);
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorDampAbilityTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.Damp",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorDampAbilityTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorDefenderAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;
	const FSide Damp = {TEXT("Species.Psyduck"), TEXT("Ability.Damp"), 50, 50};

	for (const TCHAR* SelfKO : {TEXT("Move.SelfDestruct"), TEXT("Move.Explosion")})
	{
		FScenario Prevented{TEXT("Self-destructing move against Damp"), SelfKO};
		Prevented.Opponent = Damp;
		Check(*this, Catalog, Prevented, [](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("The move deals no damage"), O.TargetHPLost, 0)
					&& T.TestEqual(TEXT("The user does not faint"), O.PlayerHPAfter, O.PlayerHPBefore)
					&& T.TestEqual(TEXT("The battle continues"), O.BattleOutcome, EBattleOutcome::InProgress);
			});
	}
	FScenario Broken{TEXT("Mold Breaker Self-Destruct against Damp"), TEXT("Move.SelfDestruct")};
	Broken.Player = MoldBreaker;
	Broken.Opponent = Damp;
	Check(*this, Catalog, Broken, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Mold Breaker's move deals damage"), O.TargetHPLost > 0)
				&& T.TestEqual(TEXT("The user faints"), O.PlayerHPAfter, 0);
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorDamageTakenAbilityTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.DamageTaken",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorDamageTakenAbilityTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorDefenderAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	// Each case pairs the ability with the same species holding a neutral ability.
	struct FPair
	{
		const TCHAR* Label;
		FScenario WithAbility;
		const TCHAR* NeutralAbility;
		/** Expected damage ratio with the ability, in percent of the neutral damage. */
		int32 MinimumPercent;
		int32 MaximumPercent;
	};
	FScenario Multiscale{TEXT("Tackle into full-HP Multiscale"), TEXT("Move.Tackle")};
	Multiscale.Opponent = {TEXT("Species.Dragonite"), TEXT("Ability.Multiscale"), 50, 50};
	// Attack +4 makes the damage large enough that rounding stays inside the ratio bounds.
	Multiscale.PlayerStartStages = {{EBattleStat::Attack, 4}};
	FScenario HurtMultiscale = Multiscale;
	HurtMultiscale.Label = TEXT("Tackle into hurt Multiscale");
	HurtMultiscale.Opponent.CurrentHP = 100;
	FScenario BrokenMultiscale = Multiscale;
	BrokenMultiscale.Label = TEXT("Mold Breaker Tackle into Multiscale");
	BrokenMultiscale.Player = MoldBreaker;
	FScenario MarvelScale{TEXT("Tackle into burned Marvel Scale"), TEXT("Move.Tackle")};
	MarvelScale.Opponent = {TEXT("Species.Dragonair"), TEXT("Ability.MarvelScale"), 50, 50};
	MarvelScale.OpponentStatus = FBattleMajorStatusRules::GetBurnId();
	MarvelScale.PlayerStartStages = {{EBattleStat::Attack, 4}, {EBattleStat::SpecialAttack, 4}};
	FScenario HealthyMarvelScale = MarvelScale;
	HealthyMarvelScale.Label = TEXT("Tackle into healthy Marvel Scale");
	HealthyMarvelScale.OpponentStatus = FConditionId();
	FScenario SpecialMarvelScale = MarvelScale;
	SpecialMarvelScale.Label = TEXT("Flamethrower into burned Marvel Scale");
	SpecialMarvelScale.Move = TEXT("Move.Flamethrower");
	FScenario BrokenMarvelScale = MarvelScale;
	BrokenMarvelScale.Label = TEXT("Mold Breaker Tackle into burned Marvel Scale");
	BrokenMarvelScale.Player = MoldBreaker;
	const FPair Pairs[] = {
		{TEXT("Multiscale halves damage at full HP"), Multiscale, TEXT("Ability.InnerFocus"), 45, 55},
		{TEXT("Multiscale does nothing below full HP"), HurtMultiscale, TEXT("Ability.InnerFocus"), 100, 100},
		{TEXT("Mold Breaker ignores Multiscale"), BrokenMultiscale, TEXT("Ability.InnerFocus"), 100, 100},
		{TEXT("Marvel Scale cuts physical damage to about 2/3"), MarvelScale, TEXT("Ability.ShedSkin"), 60, 72},
		{TEXT("Marvel Scale needs a major status"), HealthyMarvelScale, TEXT("Ability.ShedSkin"), 100, 100},
		{TEXT("Marvel Scale does not affect special moves"), SpecialMarvelScale, TEXT("Ability.ShedSkin"), 100, 100},
		{TEXT("Mold Breaker ignores Marvel Scale"), BrokenMarvelScale, TEXT("Ability.ShedSkin"), 100, 100},
	};
	for (const FPair& Pair : Pairs)
	{
		FScenario Neutral = Pair.WithAbility;
		Neutral.Opponent.Ability = Pair.NeutralAbility;
		FOutcome WithOutcome, NeutralOutcome;
		if (!TryRunForComparison(*this, Catalog, Pair.WithAbility, WithOutcome)
			|| !TryRunForComparison(*this, Catalog, Neutral, NeutralOutcome))
		{
			return false;
		}
		const int32 Low = NeutralOutcome.TargetHPLost * Pair.MinimumPercent;
		const int32 High = NeutralOutcome.TargetHPLost * Pair.MaximumPercent;
		const int32 Actual = WithOutcome.TargetHPLost * 100;
		if (!TestTrue(Pair.Label, NeutralOutcome.TargetHPLost > 0 && Actual >= Low && Actual <= High))
		{
			AddInfo(FString::Printf(TEXT("%s: %d damage with the ability, %d without"),
				Pair.Label, WithOutcome.TargetHPLost, NeutralOutcome.TargetHPLost));
		}
	}
	return true;
}

#endif
