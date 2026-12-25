#if WITH_DEV_AUTOMATION_TESTS

// Batch 23a MoveBehavior rows, Gen VII rules: moves whose damage follows its own rule (Chip Away,
// Psyshock, Psystrike, Freeze-Dry, False Swipe, Dream Eater, Sheer Cold), Twineedle, and Fell Stinger.
// The harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleMajorStatus.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorDamageRulePrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	const TCHAR* const SwordsDance = TEXT("Move.SwordsDance");
	const TCHAR* const Substitute = TEXT("Move.Substitute");
	inline const FSide PsychicUser = {TEXT("Species.Alakazam"), TEXT("Ability.InnerFocus"), 50, 100};
	inline const FSide Frail = {TEXT("Species.Abra"), TEXT("Ability.InnerFocus"), 50, 50};

	/** A 100% roll, no secondary effect, against a target that never changes its own defenses. */
	FScenario MakeAttack(const TCHAR* Label, const TCHAR* Move)
	{
		FScenario S{Label, Move};
		S.OpponentMove = SwordsDance;
		S.Dice.DamageRoll = 0;
		S.Dice.Secondary = 99;
		return S;
	}

	/** The opponent acts first with this move, so the player's move meets its result. */
	FScenario After(FScenario S, const TCHAR* OpponentMove)
	{
		S.OpponentMove = OpponentMove;
		S.Opponent.Speed = 200;
		return S;
	}

	FScenario WithTargetStage(FScenario S, const EBattleStat Stat, const int32 Change)
	{
		S.OpponentStartStages = {{Stat, Change}};
		return S;
	}

	/** Damage of the player's last use, or -1 after reporting a run that failed. */
	int32 DamageOf(FAutomationTestBase& Test, const FBattleDefinitionCatalog& Catalog, const FScenario& S)
	{
		FOutcome O;
		FString Error;
		if (!TryRun(Catalog, S, O, Error))
		{
			Test.AddError(FString::Printf(TEXT("%s: %s"), S.Label, *Error));
			return -1;
		}
		return O.LastUseDamage;
	}

	/** The special damage formula at level 50 with the 100% roll, before type effectiveness. */
	int32 SpecialFormula(const FOutcome& O, const int32 Power, const bool bAgainstDefense, const bool bSameType)
	{
		const int32 Attack = O.Forms.Get(PlayerBattler).PermanentStats.SpecialAttack;
		const auto& Target = O.Forms.Get(OpponentBattler).PermanentStats;
		const int32 Damage = 22 * Power * Attack
			/ (bAgainstDefense ? Target.Defense : Target.SpecialDefense) / 50 + 2;
		return bSameType ? (Damage * 6144 + 2047) / 4096 : Damage;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorChipAwayTest,
	"PokemonSolarus.Battle.MoveBehavior.DamageRule.ChipAway",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorChipAwayTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorDamageRulePrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const FScenario ChipAway = MakeAttack(TEXT("Chip Away"), TEXT("Move.ChipAway"));
	const FScenario Tackle = MakeAttack(TEXT("Tackle"), TEXT("Move.Tackle"));
	const int32 Plain = DamageOf(*this, Catalog, ChipAway);
	const int32 PlainTackle = DamageOf(*this, Catalog, Tackle);
	TestTrue(TEXT("Chip Away deals damage"), Plain > 0);
	for (const int32 Change : {2, -2})
	{
		TestEqual(FString::Printf(TEXT("Defense %+d does not matter"), Change),
			DamageOf(*this, Catalog, WithTargetStage(ChipAway, EBattleStat::Defense, Change)), Plain);
		TestNotEqual(FString::Printf(TEXT("Defense %+d matters to Tackle"), Change),
			DamageOf(*this, Catalog, WithTargetStage(Tackle, EBattleStat::Defense, Change)), PlainTackle);
	}
	FScenario Raised = ChipAway;
	Raised.PlayerStartStages = {{EBattleStat::Attack, 2}};
	TestTrue(TEXT("The user's own Attack stage counts"), DamageOf(*this, Catalog, Raised) > Plain * 3 / 2);

	const auto ExpectMiss = [](const bool bMiss)
	{
		return [bMiss](FAutomationTestBase& T, const FOutcome& O)
			{ return T.TestEqual(TEXT("Missed"), O.bMissed, bMiss); };
	};
	FScenario Evasive = WithTargetStage(ChipAway, EBattleStat::Evasion, 6);
	Evasive.Label = TEXT("Chip Away against +6 evasion");
	Evasive.Dice.Accuracy = 99;
	Check(*this, Catalog, Evasive, ExpectMiss(false));
	Evasive.Label = TEXT("Tackle against +6 evasion");
	Evasive.Move = TEXT("Move.Tackle");
	Check(*this, Catalog, Evasive, ExpectMiss(true));

	// At -6 accuracy the user hits a third of the time, whatever the target's evasion.
	FScenario Inaccurate = WithTargetStage(ChipAway, EBattleStat::Evasion, -6);
	Inaccurate.Label = TEXT("Chip Away at -6 accuracy against -6 evasion");
	Inaccurate.PlayerStartStages = {{EBattleStat::Accuracy, -6}};
	Inaccurate.Dice.Accuracy = 50;
	Check(*this, Catalog, Inaccurate, ExpectMiss(true));
	Inaccurate.Label = TEXT("Tackle at -6 accuracy against -6 evasion");
	Inaccurate.Move = TEXT("Move.Tackle");
	Check(*this, Catalog, Inaccurate, ExpectMiss(false));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorPsyshockTest,
	"PokemonSolarus.Battle.MoveBehavior.DamageRule.Psyshock",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorPsyshockTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorDamageRulePrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const auto Make = [](const TCHAR* Label, const TCHAR* Move, const FSide& Target)
	{
		FScenario S = MakeAttack(Label, Move);
		S.Player = PsychicUser;
		S.Opponent = Target;
		return S;
	};
	const auto ExpectFormula = [](const int32 Power, const bool bAgainstDefense)
	{
		return [Power, bAgainstDefense](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("Damage"), O.LastUseDamage,
					SpecialFormula(O, Power, bAgainstDefense, true));
			};
	};
	const TCHAR* const Psyshock = TEXT("Move.Psyshock");
	const TCHAR* const Psychic = TEXT("Move.Psychic");
	const FScenario Plain = Make(TEXT("Psyshock"), Psyshock, Bulky);
	Check(*this, Catalog, Plain, ExpectFormula(80, true));
	Check(*this, Catalog, Make(TEXT("Psystrike"), TEXT("Move.Psystrike"), Bulky), ExpectFormula(100, true));
	Check(*this, Catalog, Make(TEXT("Psychic"), Psychic, Bulky), ExpectFormula(90, false));
	// Wonder Room swaps the two defenses, so the original Sp. Def is the target's Defense.
	FScenario WonderRoom = After(Plain, TEXT("Move.WonderRoom"));
	WonderRoom.Label = TEXT("Psyshock in Wonder Room");
	Check(*this, Catalog, WonderRoom, ExpectFormula(80, false));

	const int32 Damage = DamageOf(*this, Catalog, Plain);
	TestTrue(TEXT("+2 Defense lowers it"),
		DamageOf(*this, Catalog, WithTargetStage(Plain, EBattleStat::Defense, 2)) < Damage * 3 / 4);
	TestEqual(TEXT("+2 Sp. Def does not matter"),
		DamageOf(*this, Catalog, WithTargetStage(Plain, EBattleStat::SpecialDefense, 2)), Damage);
	TestTrue(TEXT("Light Screen lowers it"),
		DamageOf(*this, Catalog, After(Plain, TEXT("Move.LightScreen"))) < Damage * 3 / 4);
	TestEqual(TEXT("Reflect does not matter"),
		DamageOf(*this, Catalog, After(Plain, TEXT("Move.Reflect"))), Damage);
	FScenario Burned = Plain;
	Burned.PlayerStatus = FBattleMajorStatusRules::GetBurnId();
	TestEqual(TEXT("The user's burn does not matter"), DamageOf(*this, Catalog, Burned), Damage);

	// Each row compares a hit under some condition with the same hit without it.
	const FSide Scaled = {TEXT("Species.Dragonair"), TEXT("Ability.MarvelScale"), 50, 50};
	FScenario BurnedScale = Make(TEXT("Psyshock into a burned Marvel Scale"), Psyshock, Scaled);
	BurnedScale.OpponentStatus = FBattleMajorStatusRules::GetBurnId();
	TestTrue(TEXT("Marvel Scale lowers it"), DamageOf(*this, Catalog, BurnedScale)
		< DamageOf(*this, Catalog, Make(TEXT("Psyshock into Marvel Scale"), Psyshock, Scaled)));
	const FSide Rock = {TEXT("Species.Golem"), TEXT("Ability.RockHead"), 50, 50};
	const FSide Ice = {TEXT("Species.Dewgong"), TEXT("Ability.Hydration"), 50, 50};
	const auto Changes = [&](const TCHAR* Move, const FSide& Target, const TCHAR* Weather)
	{
		const FScenario Clear = Make(TEXT("Weather comparison"), Move, Target);
		return DamageOf(*this, Catalog, After(Clear, Weather)) < DamageOf(*this, Catalog, Clear);
	};
	TestFalse(TEXT("A sandstorm's Sp. Def does not matter"), Changes(Psyshock, Rock, TEXT("Move.Sandstorm")));
	TestTrue(TEXT("A sandstorm lowers Psychic"), Changes(Psychic, Rock, TEXT("Move.Sandstorm")));
	TestTrue(TEXT("Snow's Defense lowers it"), Changes(Psyshock, Ice, TEXT("Move.Snowscape")));
	TestFalse(TEXT("Snow does not matter to Psychic"), Changes(Psychic, Ice, TEXT("Move.Snowscape")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorFreezeDryTest,
	"PokemonSolarus.Battle.MoveBehavior.DamageRule.FreezeDry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorFreezeDryTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorDamageRulePrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	struct FMatchup
	{
		const TCHAR* Label;
		FSide Target;
		int32 Multiplier;
	};
	const FMatchup Matchups[] = {
		{TEXT("Water"), {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50}, 2},
		{TEXT("Water and Flying"), {TEXT("Species.Gyarados"), TEXT("Ability.Moxie"), 50, 50}, 4},
		{TEXT("Water and Ice"), {TEXT("Species.Lapras"), TEXT("Ability.ShellArmor"), 50, 50}, 1},
		{TEXT("Rock and Water"), {TEXT("Species.Omastar"), TEXT("Ability.ShellArmor"), 50, 50}, 2},
		{TEXT("Normal"), Bulky, 1}};
	for (const FMatchup& Matchup : Matchups)
	{
		FScenario S = MakeAttack(Matchup.Label, TEXT("Move.FreezeDry"));
		S.Opponent = Matchup.Target;
		Check(*this, Catalog, S, [&](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("Damage"), O.LastUseDamage,
					SpecialFormula(O, 70, false, false) * Matchup.Multiplier);
			});
	}

	const auto ExpectStatus = [](const FConditionId Status)
	{
		return [Status](FAutomationTestBase& T, const FOutcome& O)
			{ return T.TestEqual(TEXT("Target status"), O.TargetMajorStatus, Status); };
	};
	FScenario Freeze = MakeAttack(TEXT("A 9 draw freezes"), TEXT("Move.FreezeDry"));
	Freeze.Dice.Secondary = 9;
	Check(*this, Catalog, Freeze, ExpectStatus(FBattleMajorStatusRules::GetFreezeId()));
	FScenario InSun = After(Freeze, TEXT("Move.SunnyDay"));
	InSun.Label = TEXT("Nothing freezes in sun");
	Check(*this, Catalog, InSun, ExpectStatus(FConditionId()));
	Freeze.Label = TEXT("A 10 draw does not freeze");
	Freeze.Dice.Secondary = 10;
	Check(*this, Catalog, Freeze, ExpectStatus(FConditionId()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorFalseSwipeTest,
	"PokemonSolarus.Battle.MoveBehavior.DamageRule.FalseSwipe",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorFalseSwipeTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorDamageRulePrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	/** Enough Attack to knock the target out from full HP with any other move. */
	const auto Lethal = [](const TCHAR* Label)
	{
		FScenario S = MakeAttack(Label, TEXT("Move.FalseSwipe"));
		S.Player = {TEXT("Species.Tauros"), TEXT("Ability.AngerPoint"), 50, 100};
		S.Opponent = Frail;
		S.PlayerStartStages = {{EBattleStat::Attack, 6}};
		return S;
	};
	const auto ExpectOneHP = [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Target HP"), O.TargetHPAfter, 1)
			&& T.TestEqual(TEXT("The move does not fail"), O.PlayerMoveFailures, 0)
			&& T.TestFalse(TEXT("Not an immunity"), O.bImmune)
			&& T.TestFalse(TEXT("Not a miss"), O.bMissed);
	};
	const FScenario Plain = Lethal(TEXT("A lethal hit leaves 1 HP"));
	Check(*this, Catalog, Plain, ExpectOneHP);
	FScenario Critical = Plain;
	Critical.Label = TEXT("So does a critical hit");
	Critical.Dice.Critical = 0;
	Check(*this, Catalog, Critical, ExpectOneHP);
	FScenario AtOne = Plain;
	AtOne.Label = TEXT("A target at 1 HP keeps it");
	AtOne.Opponent.CurrentHP = 1;
	Check(*this, Catalog, AtOne, ExpectOneHP);

	FScenario Sturdy = Plain;
	Sturdy.Label = TEXT("Sturdy has nothing to do");
	Sturdy.Opponent = {TEXT("Species.Magnemite"), TEXT("Ability.Sturdy"), 20, 50};
	Check(*this, Catalog, Sturdy, [&](FAutomationTestBase& T, const FOutcome& O)
		{
			return ExpectOneHP(T, O)
				&& T.TestEqual(TEXT("Sturdy activations"),
					O.Abilities.CountActivations(OpponentBattler, TEXT("Ability.Sturdy")), 0);
		});
	FScenario Sash = Plain;
	Sash.Label = TEXT("The Focus Sash is kept");
	Sash.Opponent.HeldItem = TEXT("Item.FocusSash");
	Check(*this, Catalog, Sash, [&](FAutomationTestBase& T, const FOutcome& O)
		{
			return ExpectOneHP(T, O)
				&& T.TestEqual(TEXT("Held item"), O.TargetItem, FName(TEXT("Item.FocusSash")));
		});

	FScenario Shielded = After(Plain, Substitute);
	Shielded.Label = TEXT("A Substitute breaks");
	Check(*this, Catalog, Shielded, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("The hit takes the whole Substitute"), O.TargetDamageDealt, O.TargetMaxHP / 4)
				&& T.TestEqual(TEXT("The target only paid for it"), O.TargetHPLost, O.TargetMaxHP / 4);
		});

	FScenario Light = MakeAttack(TEXT("A light hit is not changed"), TEXT("Move.FalseSwipe"));
	FScenario Slash = Light;
	Slash.Move = TEXT("Move.Pound");  // Also 40 power, Normal, and physical.
	TestEqual(TEXT("An ordinary hit deals ordinary damage"),
		DamageOf(*this, Catalog, Light), DamageOf(*this, Catalog, Slash));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorDreamEaterTest,
	"PokemonSolarus.Battle.MoveBehavior.DamageRule.DreamEater",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorDreamEaterTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorDamageRulePrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;
	const FConditionId Sleep = FBattleMajorStatusRules::GetSleepId();

	FScenario Awake = MakeAttack(TEXT("A target that is awake"), TEXT("Move.DreamEater"));
	Awake.PlayerHPDivisor = 2;
	Check(*this, Catalog, Awake, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Not affected"), O.bImmune)
				&& T.TestEqual(TEXT("HP lost"), O.TargetHPLost, 0)
				&& T.TestEqual(TEXT("PP spent"), O.PlayerMovePPSpent, 1)
				&& T.TestEqual(TEXT("Nothing drained"), O.PlayerHPAfter, O.PlayerHPBefore);
		});

	FScenario Asleep = Awake;
	Asleep.Label = TEXT("A sleeping target");
	Asleep.OpponentStatus = Sleep;
	Check(*this, Catalog, Asleep, [Sleep](FAutomationTestBase& T, const FOutcome& O)
		{
			const int32 Healed = O.PlayerHPAfter - O.PlayerHPBefore;
			return T.TestEqual(TEXT("Damage"), O.LastUseDamage, SpecialFormula(O, 100, false, false))
				&& T.TestTrue(TEXT("Half of it is drained"), FMath::Abs(Healed * 2 - O.LastUseDamage) <= 1)
				&& T.TestEqual(TEXT("The target stays asleep"), O.TargetMajorStatus, Sleep);
		});

	// Sing passes through the Substitute, so the target is asleep behind it on turn 2.
	FScenario Shielded = After(Awake, Substitute);
	Shielded.Label = TEXT("A sleeping target's Substitute");
	Shielded.PlayerFirstTurnMove = TEXT("Move.Sing");
	Shielded.Turns = 2;
	Check(*this, Catalog, Shielded, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("The Substitute takes the hit"), O.LastUseDamage > 0)
				&& T.TestEqual(TEXT("The target only paid for it"), O.TargetHPLost, O.TargetMaxHP / 4)
				&& T.TestTrue(TEXT("The user still drains"), O.PlayerHPAfter > O.PlayerHPBefore);
		});

	FScenario Ooze = Asleep;
	Ooze.Label = TEXT("Liquid Ooze");
	Ooze.Opponent = {TEXT("Species.Tentacruel"), TEXT("Ability.LiquidOoze"), 50, 50};
	Check(*this, Catalog, Ooze, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestTrue(TEXT("The user is hurt instead"), O.PlayerHPAfter < O.PlayerHPBefore); });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorSheerColdTest,
	"PokemonSolarus.Battle.MoveBehavior.DamageRule.SheerCold",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorSheerColdTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorDamageRulePrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const FSide IceUser = {TEXT("Species.Articuno"), TEXT("Ability.Pressure"), 50, 100};
	const FSide OtherUser = {TEXT("Species.Charizard"), TEXT("Ability.Blaze"), 50, 100};
	struct FAccuracyCase
	{
		const TCHAR* Label;
		FSide User;
		int32 LevelLead;
		int32 Accuracy;
	};
	const FAccuracyCase Cases[] = {
		{TEXT("Ice user"), IceUser, 0, 30},
		{TEXT("Other user"), OtherUser, 0, 20},
		{TEXT("Ice user ten levels up"), IceUser, 10, 40},
		{TEXT("Other user ten levels up"), OtherUser, 10, 30}};
	for (const FAccuracyCase& Case : Cases)
	{
		for (const bool bHits : {true, false})
		{
			FScenario S = MakeAttack(Case.Label, TEXT("Move.SheerCold"));
			S.Player = Case.User;
			S.Player.Level += Case.LevelLead;
			S.Dice.Accuracy = bHits ? Case.Accuracy - 1 : Case.Accuracy;
			Check(*this, Catalog, S, [bHits](FAutomationTestBase& T, const FOutcome& O)
				{
					return T.TestEqual(TEXT("Missed"), O.bMissed, !bHits)
						&& T.TestEqual(TEXT("HP lost"), O.TargetHPLost, bHits ? O.TargetMaxHP : 0);
				});
		}
	}

	const auto ExpectImmune = [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Not affected"), O.bImmune) && T.TestEqual(TEXT("HP lost"), O.TargetHPLost, 0);
	};
	FScenario Immune = MakeAttack(TEXT("An Ice target"), TEXT("Move.SheerCold"));
	Immune.Player = IceUser;
	Immune.Opponent = {TEXT("Species.Dewgong"), TEXT("Ability.ThickFat"), 50, 50};
	Check(*this, Catalog, Immune, ExpectImmune);
	Immune.Label = TEXT("Sturdy");
	Immune.Opponent = {TEXT("Species.Golem"), TEXT("Ability.Sturdy"), 50, 50};
	Check(*this, Catalog, Immune, ExpectImmune);
	Immune.Label = TEXT("A higher level");
	Immune.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 51, 50};
	Check(*this, Catalog, Immune, ExpectImmune);

	FScenario NoGuard = MakeAttack(TEXT("No Guard"), TEXT("Move.SheerCold"));
	NoGuard.Player = {TEXT("Species.Machamp"), TEXT("Ability.NoGuard"), 50, 100};
	NoGuard.Dice.Accuracy = 99;
	Check(*this, Catalog, NoGuard, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("HP lost"), O.TargetHPLost, O.TargetMaxHP); });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorTwineedleTest,
	"PokemonSolarus.Battle.MoveBehavior.DamageRule.Twineedle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorTwineedleTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorDamageRulePrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	struct FCase
	{
		const TCHAR* Label;
		TArray<uint32> Draws;
		bool bPoisons;
	};
	const FCase Cases[] = {
		{TEXT("Hit 1 poisons"), {19, 99}, true},
		{TEXT("Hit 2 poisons"), {99, 19}, true},
		{TEXT("Neither hit poisons"), {20, 20}, false}};
	for (const FCase& Case : Cases)
	{
		FScenario S = MakeAttack(Case.Label, TEXT("Move.Twineedle"));
		S.Dice.SecondaryDraws = Case.Draws;
		Check(*this, Catalog, S, [&Case](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("Hits"), O.DamageEvents, 2)
					&& T.TestEqual(TEXT("Status"), O.TargetMajorStatus,
						Case.bPoisons ? FBattleMajorStatusRules::GetPoisonId() : FConditionId())
					&& (Case.Draws[0] < 20 || T.TestEqual(TEXT("One roll per hit"), O.SecondaryDraws, 2));
			});
	}

	const auto ExpectClean = [](const int32 Hits)
	{
		return [Hits](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("Hits"), O.DamageEvents, Hits)
					&& T.TestEqual(TEXT("Status"), O.TargetMajorStatus, FConditionId());
			};
	};
	FScenario Blocked = MakeAttack(TEXT("Shield Dust"), TEXT("Move.Twineedle"));
	Blocked.Dice.Secondary = 0;
	Blocked.Opponent = {TEXT("Species.Caterpie"), TEXT("Ability.ShieldDust"), 100, 50};
	Check(*this, Catalog, Blocked, ExpectClean(2));
	Blocked.Label = TEXT("Steel type");
	Blocked.Opponent = {TEXT("Species.Magneton"), TEXT("Ability.MagnetPull"), 50, 50};
	Check(*this, Catalog, Blocked, ExpectClean(2));
	FScenario Berry = Blocked;
	Berry.Label = TEXT("A Lum Berry cures hit 1, and hit 2 poisons again");
	Berry.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	Berry.Opponent.HeldItem = TEXT("Item.LumBerry");
	Check(*this, Catalog, Berry, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Status"), O.TargetMajorStatus, FBattleMajorStatusRules::GetPoisonId())
				&& T.TestFalse(TEXT("The berry is eaten"), O.bTargetHoldsItem);
		});
	Blocked.Label = TEXT("Knocked out by hit 1");
	Blocked.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50, 1};
	Check(*this, Catalog, Blocked, ExpectClean(1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorFellStingerTest,
	"PokemonSolarus.Battle.MoveBehavior.DamageRule.FellStinger",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorFellStingerTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorDamageRulePrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const auto ExpectAttack = [](const int32 Attack, const int32 Changes)
	{
		return [Attack, Changes](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("Attack stage"), Stage(O.PlayerStages, EBattleStat::Attack), Attack)
					&& T.TestEqual(TEXT("Stage changes"), O.StageChangeEvents, Changes)
					&& T.TestEqual(TEXT("The move does not fail"), O.PlayerMoveFailures, 0);
			};
	};
	// The knocked-out opponent never acts, so every stage change is the user's.
	FScenario Knockout = MakeAttack(TEXT("A knockout"), TEXT("Move.FellStinger"));
	Knockout.bOpponentReserve = true;
	Knockout.Opponent.CurrentHP = 1;
	Check(*this, Catalog, Knockout, ExpectAttack(3, 1));
	FScenario Capped = Knockout;
	Capped.Label = TEXT("A knockout at +5");
	Capped.PlayerStartStages = {{EBattleStat::Attack, 5}};
	Check(*this, Catalog, Capped, ExpectAttack(6, 1));

	FScenario Survivor = MakeAttack(TEXT("No knockout"), TEXT("Move.FellStinger"));
	Survivor.bOpponentReserve = true;
	Survivor.OpponentMove = TEXT("Move.Tackle");
	Check(*this, Catalog, Survivor, ExpectAttack(0, 0));
	FScenario Shielded = After(Survivor, Substitute);
	Shielded.Label = TEXT("A broken Substitute");
	Shielded.OpponentStartStages = {{EBattleStat::Defense, -6}};
	Check(*this, Catalog, Shielded, [&](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("The Substitute broke"), O.TargetDamageDealt, O.TargetMaxHP / 4)
				&& ExpectAttack(0, 0)(T, O);
		});

	FScenario Aftermath = Knockout;
	Aftermath.Label = TEXT("Aftermath knocks the user out");
	Aftermath.Opponent = {TEXT("Species.Electrode"), TEXT("Ability.Aftermath"), 50, 50, 1};
	Aftermath.Player.CurrentHP = 1;
	Aftermath.bPlayerReserve = true;
	Check(*this, Catalog, Aftermath, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("The user fainted"), O.PlayerHPAfter, 0)
				&& T.TestEqual(TEXT("Stage changes"), O.StageChangeEvents, 0);
		});

	FScenario Winning = Knockout;
	Winning.Label = TEXT("The knockout that wins the battle");
	Winning.bOpponentReserve = false;
	Check(*this, Catalog, Winning, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("The battle is over"), O.BattleOutcome != EBattleOutcome::InProgress)
				&& T.TestEqual(TEXT("Stage changes"), O.StageChangeEvents, 0);
		});
	return true;
}

#endif
