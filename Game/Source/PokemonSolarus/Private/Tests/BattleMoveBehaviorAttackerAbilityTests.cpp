#if WITH_DEV_AUTOMATION_TESTS

// Ability Batch 3 MoveBehavior rows: abilities that change how the holder's moves (or moves
// aimed at it) hit, Gen VII rules. Hustle, Solar Power, Sheer Force, Sand Force, and Analytic
// scale damage; Skill Link and Serene Grace change the move's dice; No Guard, Wonder Skin,
// and Hustle change accuracy; Scrappy, Unaware, and Infiltrator pass type immunity, stat
// stages, and protection. Each damage case compares the holder with the same species holding
// a neutral ability. Magic Guard stopping its holder's move recoil is covered here too; the
// Struggle exception is in AbilityBatch1.ForcedStruggleAbilitiesFieldsAndReplay. The harness is
// BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleMajorStatus.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorAttackerAbilityPrivate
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

	/** One damage comparison: the scenario against itself with another player (or opponent) ability. */
	struct FDamagePair
	{
		const TCHAR* Label;
		FScenario WithAbility;
		const TCHAR* NeutralAbility;
		bool bNeutralOnOpponent;
		/** Expected damage with the ability, in percent of the neutral damage. */
		int32 MinimumPercent;
		int32 MaximumPercent;
	};

	void CheckDamagePair(FAutomationTestBase& Test, const FBattleDefinitionCatalog& Catalog,
		const FDamagePair& Pair)
	{
		FScenario Neutral = Pair.WithAbility;
		(Pair.bNeutralOnOpponent ? Neutral.Opponent : Neutral.Player).Ability = Pair.NeutralAbility;
		FOutcome WithOutcome, NeutralOutcome;
		if (!TryRunForComparison(Test, Catalog, Pair.WithAbility, WithOutcome)
			|| !TryRunForComparison(Test, Catalog, Neutral, NeutralOutcome))
		{
			return;
		}
		const int32 Low = NeutralOutcome.TargetHPLost * Pair.MinimumPercent;
		const int32 High = NeutralOutcome.TargetHPLost * Pair.MaximumPercent;
		const int32 Actual = WithOutcome.TargetHPLost * 100;
		if (!Test.TestTrue(Pair.Label, NeutralOutcome.TargetHPLost > 0 && Actual >= Low && Actual <= High))
		{
			Test.AddInfo(FString::Printf(TEXT("%s: %d damage with the ability, %d without"),
				Pair.Label, WithOutcome.TargetHPLost, NeutralOutcome.TargetHPLost));
		}
	}

	inline const FSide MoldBreaker = {TEXT("Species.Excadrill"), TEXT("Ability.MoldBreaker"), 50, 100};
	inline const FSide FastBulky = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 200};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorAttackerModifierAbilityTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.AttackerModifiers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorAttackerModifierAbilityTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorAttackerAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	FScenario Hustle{TEXT("Hustle Tackle"), TEXT("Move.Tackle")};
	Hustle.Player = {TEXT("Species.Raticate"), TEXT("Ability.Hustle"), 50, 100};
	Hustle.PlayerStartStages = {{EBattleStat::Attack, 4}};
	FScenario HustleSpecial = Hustle;
	HustleSpecial.Label = TEXT("Hustle Thunder Shock");
	HustleSpecial.Move = TEXT("Move.ThunderShock");
	HustleSpecial.PlayerStartStages = {{EBattleStat::SpecialAttack, 4}};

	FScenario SolarPower{TEXT("Solar Power Flamethrower in sun"), TEXT("Move.Flamethrower")};
	SolarPower.Player = {TEXT("Species.Charizard"), TEXT("Ability.SolarPower"), 50, 100};
	SolarPower.Opponent = FastBulky;
	SolarPower.OpponentMove = TEXT("Move.SunnyDay");
	FScenario SolarPowerClear = SolarPower;
	SolarPowerClear.Label = TEXT("Solar Power Flamethrower without sun");
	SolarPowerClear.Opponent.Speed = 50;
	SolarPowerClear.OpponentMove = TEXT("Move.Harden");

	FScenario SheerForce{TEXT("Sheer Force Sludge Bomb"), TEXT("Move.SludgeBomb")};
	SheerForce.Player = {TEXT("Species.Nidoking"), TEXT("Ability.SheerForce"), 50, 100};
	FScenario SheerForcePlain = SheerForce;
	SheerForcePlain.Label = TEXT("Sheer Force Tackle (no secondary)");
	SheerForcePlain.Move = TEXT("Move.Tackle");
	SheerForcePlain.PlayerStartStages = {{EBattleStat::Attack, 4}};

	FScenario SandForce{TEXT("Sand Force Earthquake in sandstorm"), TEXT("Move.Earthquake")};
	SandForce.Player = {TEXT("Species.Excadrill"), TEXT("Ability.SandForce"), 50, 100};
	SandForce.Opponent = FastBulky;
	SandForce.OpponentMove = TEXT("Move.Sandstorm");
	FScenario SandForceOffType = SandForce;
	SandForceOffType.Label = TEXT("Sand Force Tackle in sandstorm");
	SandForceOffType.Move = TEXT("Move.Tackle");
	SandForceOffType.PlayerStartStages = {{EBattleStat::Attack, 4}};

	FScenario AnalyticLast{TEXT("Analytic Thunder Shock moving last"), TEXT("Move.ThunderShock")};
	AnalyticLast.Player = {TEXT("Species.Magneton"), TEXT("Ability.Analytic"), 50, 10};
	AnalyticLast.Opponent = Bulky;  // Snorlax takes the boosted hit without fainting.
	AnalyticLast.PlayerStartStages = {{EBattleStat::SpecialAttack, 2}};
	FScenario AnalyticFirst = AnalyticLast;
	AnalyticFirst.Label = TEXT("Analytic Thunder Shock moving first");
	AnalyticFirst.Player.Speed = 100;

	const FDamagePair Pairs[] = {
		{TEXT("Hustle raises physical damage 1.5x"), Hustle, TEXT("Ability.Guts"), false, 140, 160},
		{TEXT("Hustle leaves special damage alone"), HustleSpecial, TEXT("Ability.Guts"), false, 100, 100},
		{TEXT("Solar Power raises special damage 1.5x in sun"), SolarPower, TEXT("Ability.Blaze"), false, 140, 160},
		{TEXT("Solar Power needs sun"), SolarPowerClear, TEXT("Ability.Blaze"), false, 100, 100},
		{TEXT("Sheer Force raises a secondary move's power 1.3x"), SheerForce, TEXT("Ability.PoisonPoint"), false, 120, 140},
		{TEXT("Sheer Force leaves moves without secondaries alone"), SheerForcePlain, TEXT("Ability.PoisonPoint"), false, 100, 100},
		{TEXT("Sand Force raises Ground power 1.3x in sandstorm"), SandForce, TEXT("Ability.MoldBreaker"), false, 120, 140},
		{TEXT("Sand Force leaves other types alone"), SandForceOffType, TEXT("Ability.MoldBreaker"), false, 100, 100},
		{TEXT("Analytic raises power 1.3x when moving last"), AnalyticLast, TEXT("Ability.Sturdy"), false, 120, 140},
		{TEXT("Analytic does nothing when moving first"), AnalyticFirst, TEXT("Ability.Sturdy"), false, 100, 100},
	};
	for (const FDamagePair& Pair : Pairs)
	{
		CheckDamagePair(*this, Catalog, Pair);
	}

	Check(*this, Catalog, SheerForce, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestFalse(TEXT("Sheer Force drops the poison chance"), O.TargetMajorStatus.IsValid())
				&& T.TestEqual(TEXT("No secondary roll is made"), O.SecondaryDraws, 0);
		});
	FScenario LifeOrb = SheerForce;
	LifeOrb.Label = TEXT("Sheer Force Sludge Bomb with Life Orb");
	LifeOrb.Player.HeldItem = TEXT("Item.LifeOrb");
	Check(*this, Catalog, LifeOrb, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Sheer Force cancels Life Orb recoil"), O.PlayerHPAfter, O.PlayerHPBefore);
		});
	FScenario LifeOrbPlain = LifeOrb;
	LifeOrbPlain.Label = TEXT("Life Orb Sludge Bomb without Sheer Force");
	LifeOrbPlain.Player.Ability = TEXT("Ability.PoisonPoint");
	Check(*this, Catalog, LifeOrbPlain, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Life Orb recoil applies"), O.PlayerHPAfter < O.PlayerHPBefore);
		});

	FScenario SolarPowerResidual{TEXT("Solar Power end of turn in sun"), TEXT("Move.SunnyDay")};
	SolarPowerResidual.Player = SolarPower.Player;
	SolarPowerResidual.Opponent = Bulky;
	SolarPowerResidual.bResolveLastEndTurn = true;
	Check(*this, Catalog, SolarPowerResidual, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Sun costs 1/8 of max HP at the end of the turn"),
				O.PlayerHPAfter, O.PlayerMaxHP - FMath::Max(1, O.PlayerMaxHP / 8));
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorMoveRollAbilityTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.MoveRolls",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorMoveRollAbilityTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorAttackerAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	FScenario SkillLink{TEXT("Skill Link Spike Cannon"), TEXT("Move.SpikeCannon")};
	SkillLink.Player = {TEXT("Species.Cloyster"), TEXT("Ability.SkillLink"), 50, 100};
	SkillLink.Opponent = Bulky;
	SkillLink.Dice.MultiHit = 0;
	Check(*this, Catalog, SkillLink, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Skill Link hits five times"), O.DamageEvents, 5);
		});
	FScenario NoSkillLink = SkillLink;
	NoSkillLink.Label = TEXT("Spike Cannon without Skill Link");
	NoSkillLink.Player.Ability = TEXT("Ability.ShellArmor");
	Check(*this, Catalog, NoSkillLink, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("The lowest count draw hits twice"), O.DamageEvents, 2);
		});

	// Body Slam paralyzes on a draw below 30; Serene Grace doubles that to 60.
	FScenario SereneGrace{TEXT("Serene Grace Body Slam"), TEXT("Move.BodySlam")};
	SereneGrace.Player = {TEXT("Species.Chansey"), TEXT("Ability.SereneGrace"), 50, 100};
	SereneGrace.Dice.Secondary = 45;
	Check(*this, Catalog, SereneGrace, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("A 45 draw paralyzes under Serene Grace"),
				O.TargetMajorStatus, FBattleMajorStatusRules::GetParalysisId());
		});
	FScenario NoSereneGrace = SereneGrace;
	NoSereneGrace.Label = TEXT("Body Slam without Serene Grace");
	NoSereneGrace.Player.Ability = TEXT("Ability.NaturalCure");
	Check(*this, Catalog, NoSereneGrace, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestFalse(TEXT("A 45 draw misses the 30% chance"), O.TargetMajorStatus.IsValid());
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorAccuracyAbilityTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.Accuracy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorAccuracyAbilityTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorAttackerAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;
	auto Hits = [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("The move hits"), O.bMissed || O.bUnreachable);
	};
	auto Misses = [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("The move misses"), O.bMissed || O.bUnreachable);
	};
	const FSide NoGuard = {TEXT("Species.Machamp"), TEXT("Ability.NoGuard"), 50, 100};
	const FSide NoGuardOpponent = {TEXT("Species.Machamp"), TEXT("Ability.NoGuard"), 50, 50};

	FScenario UserNoGuard{TEXT("No Guard Dynamic Punch on a 99 draw"), TEXT("Move.DynamicPunch")};
	UserNoGuard.Player = NoGuard;
	UserNoGuard.Dice.Accuracy = 99;
	Check(*this, Catalog, UserNoGuard, Hits);
	FScenario UserGuts = UserNoGuard;
	UserGuts.Label = TEXT("Guts Dynamic Punch on a 99 draw");
	UserGuts.Player.Ability = TEXT("Ability.Guts");
	Check(*this, Catalog, UserGuts, Misses);
	FScenario TargetNoGuard{TEXT("Hydro Pump into No Guard on a 99 draw"), TEXT("Move.HydroPump")};
	TargetNoGuard.Opponent = NoGuardOpponent;
	TargetNoGuard.Dice.Accuracy = 99;
	Check(*this, Catalog, TargetNoGuard, Hits);
	FScenario TargetGuts = TargetNoGuard;
	TargetGuts.Label = TEXT("Hydro Pump into Guts on a 99 draw");
	TargetGuts.Opponent.Ability = TEXT("Ability.Guts");
	Check(*this, Catalog, TargetGuts, Misses);
	FScenario Flying{TEXT("No Guard Tackle into Fly"), TEXT("Move.Tackle")};
	Flying.Player = NoGuard;
	Flying.Opponent = {TEXT("Species.Pidgeot"), TEXT("Ability.KeenEye"), 50, 200};
	Flying.OpponentMove = TEXT("Move.Fly");
	Check(*this, Catalog, Flying, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestFalse(TEXT("No Guard reaches the flying target"), O.bUnreachable)
				&& T.TestTrue(TEXT("The hit deals damage"), O.TargetHPLost > 0);
		});
	FScenario FlyingGuts = Flying;
	FlyingGuts.Label = TEXT("Guts Tackle into Fly");
	FlyingGuts.Player.Ability = TEXT("Ability.Guts");
	Check(*this, Catalog, FlyingGuts, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("The flying target is out of reach"), O.bUnreachable);
		});

	// Hustle: physical accuracy 0.8x; 100 becomes 80, so an 85 draw misses.
	FScenario Hustle{TEXT("Hustle Tackle on an 85 draw"), TEXT("Move.Tackle")};
	Hustle.Player = {TEXT("Species.Raticate"), TEXT("Ability.Hustle"), 50, 100};
	Hustle.Dice.Accuracy = 85;
	Check(*this, Catalog, Hustle, Misses);
	FScenario HustleSpecial = Hustle;
	HustleSpecial.Label = TEXT("Hustle Thunder Shock on an 85 draw");
	HustleSpecial.Move = TEXT("Move.ThunderShock");
	Check(*this, Catalog, HustleSpecial, Hits);

	// Wonder Skin: a status move aimed at the holder has 50 accuracy.
	const FSide WonderSkin = {TEXT("Species.Venomoth"), TEXT("Ability.WonderSkin"), 50, 50};
	FScenario StatusIntoWonderSkin{TEXT("Thunder Wave into Wonder Skin on a 60 draw"), TEXT("Move.ThunderWave")};
	StatusIntoWonderSkin.Opponent = WonderSkin;
	StatusIntoWonderSkin.Dice.Accuracy = 60;
	Check(*this, Catalog, StatusIntoWonderSkin, Misses);
	FScenario StatusIntoShieldDust = StatusIntoWonderSkin;
	StatusIntoShieldDust.Label = TEXT("Thunder Wave into Shield Dust on a 60 draw");
	StatusIntoShieldDust.Opponent.Ability = TEXT("Ability.ShieldDust");
	Check(*this, Catalog, StatusIntoShieldDust, Hits);
	FScenario BrokenWonderSkin = StatusIntoWonderSkin;
	BrokenWonderSkin.Label = TEXT("Mold Breaker Thunder Wave into Wonder Skin on a 60 draw");
	BrokenWonderSkin.Player = MoldBreaker;
	Check(*this, Catalog, BrokenWonderSkin, Hits);
	FScenario DamageIntoWonderSkin = StatusIntoWonderSkin;
	DamageIntoWonderSkin.Label = TEXT("Tackle into Wonder Skin on a 60 draw");
	DamageIntoWonderSkin.Move = TEXT("Move.Tackle");
	Check(*this, Catalog, DamageIntoWonderSkin, Hits);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorBypassAbilityTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.Bypass",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorBypassAbilityTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorAttackerAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	// Scrappy: Normal and Fighting moves hit Ghost types.
	const FSide Scrappy = {TEXT("Species.Kangaskhan"), TEXT("Ability.Scrappy"), 50, 100};
	for (const TCHAR* Move : {TEXT("Move.Tackle"), TEXT("Move.DynamicPunch")})
	{
		FScenario WithScrappy{TEXT("Scrappy move into Gengar"), Move};
		WithScrappy.Player = Scrappy;
		WithScrappy.Opponent = Ghost;
		Check(*this, Catalog, WithScrappy, [](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestFalse(TEXT("Scrappy hits the Ghost type"), O.bImmune)
					&& T.TestTrue(TEXT("The hit deals damage"), O.TargetHPLost > 0);
			});
		FScenario WithoutScrappy = WithScrappy;
		WithoutScrappy.Label = TEXT("Early Bird move into Gengar");
		WithoutScrappy.Player.Ability = TEXT("Ability.EarlyBird");
		Check(*this, Catalog, WithoutScrappy, [](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestTrue(TEXT("The Ghost type is immune"), O.bImmune);
			});
	}

	// Unaware: the other battler's stat stages do not count.
	const FSide Unaware = {TEXT("Species.Clefable"), TEXT("Ability.Unaware"), 50, 50};
	FScenario BoostedIntoUnaware{TEXT("+6 Tackle into Unaware"), TEXT("Move.Tackle")};
	BoostedIntoUnaware.Opponent = Unaware;
	BoostedIntoUnaware.PlayerStartStages = {{EBattleStat::Attack, 6}};
	FScenario PlainIntoUnaware = BoostedIntoUnaware;
	PlainIntoUnaware.Label = TEXT("+0 Tackle into Unaware");
	PlainIntoUnaware.PlayerStartStages.Reset();
	FScenario BoostedIntoMagicGuard = BoostedIntoUnaware;
	BoostedIntoMagicGuard.Label = TEXT("+6 Tackle into Magic Guard");
	BoostedIntoMagicGuard.Opponent.Ability = TEXT("Ability.MagicGuard");
	FScenario BrokenBoosted = BoostedIntoUnaware;
	BrokenBoosted.Label = TEXT("Mold Breaker +6 Tackle into Unaware");
	BrokenBoosted.Player = MoldBreaker;
	FScenario BrokenPlain = BrokenBoosted;
	BrokenPlain.Label = TEXT("Mold Breaker +0 Tackle into Unaware");
	BrokenPlain.PlayerStartStages.Reset();
	FScenario UnawareIntoWall{TEXT("Unaware Tackle into +6 Defense"), TEXT("Move.Tackle")};
	UnawareIntoWall.Player = {TEXT("Species.Clefable"), TEXT("Ability.Unaware"), 50, 100};
	UnawareIntoWall.PlayerStartStages = {{EBattleStat::Attack, 4}};
	UnawareIntoWall.OpponentStartStages = {{EBattleStat::Defense, 6}};
	UnawareIntoWall.OpponentMove = TEXT("Move.Tackle");
	FScenario UnawareIntoPlain = UnawareIntoWall;
	UnawareIntoPlain.Label = TEXT("Unaware Tackle into +0 Defense");
	UnawareIntoPlain.OpponentStartStages.Reset();
	FOutcome BoostedUnaware, PlainUnaware, BoostedMagicGuard, BrokenBoostedOutcome,
		BrokenPlainOutcome, WallOutcome, PlainWallOutcome;
	if (TryRunForComparison(*this, Catalog, BoostedIntoUnaware, BoostedUnaware)
		&& TryRunForComparison(*this, Catalog, PlainIntoUnaware, PlainUnaware)
		&& TryRunForComparison(*this, Catalog, BoostedIntoMagicGuard, BoostedMagicGuard)
		&& TryRunForComparison(*this, Catalog, BrokenBoosted, BrokenBoostedOutcome)
		&& TryRunForComparison(*this, Catalog, BrokenPlain, BrokenPlainOutcome)
		&& TryRunForComparison(*this, Catalog, UnawareIntoWall, WallOutcome)
		&& TryRunForComparison(*this, Catalog, UnawareIntoPlain, PlainWallOutcome))
	{
		TestEqual(TEXT("A defending Unaware ignores the attacker's Attack stages"),
			BoostedUnaware.TargetHPLost, PlainUnaware.TargetHPLost);
		TestTrue(TEXT("Without Unaware the stages count"),
			BoostedMagicGuard.TargetHPLost > PlainUnaware.TargetHPLost * 2);
		TestTrue(TEXT("Mold Breaker ignores a defending Unaware"),
			BrokenBoostedOutcome.TargetHPLost > BrokenPlainOutcome.TargetHPLost * 2);
		TestEqual(TEXT("An attacking Unaware ignores the target's Defense stages"),
			WallOutcome.TargetHPLost, PlainWallOutcome.TargetHPLost);
	}
	FScenario UnawareIntoEvasion{TEXT("Unaware Tackle into +6 evasion on a 50 draw"), TEXT("Move.Tackle")};
	UnawareIntoEvasion.Player = UnawareIntoWall.Player;
	UnawareIntoEvasion.OpponentStartStages = {{EBattleStat::Evasion, 6}};
	UnawareIntoEvasion.Dice.Accuracy = 50;
	Check(*this, Catalog, UnawareIntoEvasion, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestFalse(TEXT("Unaware ignores the evasion stages"), O.bMissed);
		});
	FScenario EvasionMisses = UnawareIntoEvasion;
	EvasionMisses.Label = TEXT("Magic Guard Tackle into +6 evasion on a 50 draw");
	EvasionMisses.Player.Ability = TEXT("Ability.MagicGuard");
	Check(*this, Catalog, EvasionMisses, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("+6 evasion makes a 50 draw miss"), O.bMissed);
		});

	// Infiltrator: Reflect and Substitute do not stop the holder's moves.
	FScenario Infiltrator{TEXT("Infiltrator Tackle through Reflect"), TEXT("Move.Tackle")};
	Infiltrator.Player = {TEXT("Species.Golbat"), TEXT("Ability.Infiltrator"), 50, 100};
	Infiltrator.PlayerStartStages = {{EBattleStat::Attack, 4}};
	Infiltrator.Opponent = FastBulky;
	Infiltrator.OpponentMove = TEXT("Move.Reflect");
	CheckDamagePair(*this, Catalog, {TEXT("Infiltrator ignores Reflect"), Infiltrator,
		TEXT("Ability.InnerFocus"), false, 180, 220});
	FScenario SubstituteInfiltrator = Infiltrator;
	SubstituteInfiltrator.Label = TEXT("Infiltrator Tackle through Substitute");
	SubstituteInfiltrator.OpponentMove = TEXT("Move.Substitute");
	Check(*this, Catalog, SubstituteInfiltrator, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("The hit reaches the target behind its Substitute"),
				O.TargetHPLost > O.TargetMaxHP / 4);
		});
	FScenario SubstituteBlocks = SubstituteInfiltrator;
	SubstituteBlocks.Label = TEXT("Inner Focus Tackle into Substitute");
	SubstituteBlocks.Player.Ability = TEXT("Ability.InnerFocus");
	Check(*this, Catalog, SubstituteBlocks, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Only the Substitute's own HP cost is lost"),
				O.TargetHPLost, O.TargetMaxHP / 4);
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorMagicGuardRecoilTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.MagicGuardRecoil",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorMagicGuardRecoilTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorAttackerAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	FScenario MagicGuard{TEXT("Magic Guard Double-Edge"), TEXT("Move.DoubleEdge")};
	MagicGuard.Player = {TEXT("Species.Clefable"), TEXT("Ability.MagicGuard"), 50, 100};
	auto ExpectNoLoss = [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("The hit lands"), O.TargetHPLost > 0)
				&& T.TestEqual(TEXT("The holder loses no HP"), O.PlayerHPAfter, O.PlayerMaxHP);
		};
	Check(*this, Catalog, MagicGuard, ExpectNoLoss);

	FScenario WithLifeOrb = MagicGuard;
	WithLifeOrb.Label = TEXT("Magic Guard Double-Edge with Life Orb");
	WithLifeOrb.Player.HeldItem = TEXT("Item.LifeOrb");
	Check(*this, Catalog, WithLifeOrb, ExpectNoLoss);

	FScenario Neutral = MagicGuard;
	Neutral.Label = TEXT("Unaware Double-Edge");
	Neutral.Player.Ability = TEXT("Ability.Unaware");
	Check(*this, Catalog, Neutral, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Another ability still takes recoil"), O.PlayerHPAfter < O.PlayerMaxHP);
		});
	return true;
}

#endif
