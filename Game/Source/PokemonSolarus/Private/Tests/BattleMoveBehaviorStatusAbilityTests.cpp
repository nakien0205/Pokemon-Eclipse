#if WITH_DEV_AUTOMATION_TESTS

// Ability Batch 2 MoveBehavior rows: abilities that stop a status or a stat drop (Gen VII).
// Immunity (poison), Insomnia (sleep), and Water Veil (burn) block their status and cure it
// right after a Mold Breaker hit lands it; Leaf Guard blocks any major status in harsh
// sunlight; Own Tempo blocks confusion and Oblivious blocks Taunt (both shed it after a Mold
// Breaker hit); Clear Body, Hyper Cutter (Attack), and Big Pecks (Defense) stop drops from
// other battlers, including Intimidate for the first two; Overcoat blocks powder moves and
// sandstorm damage. Each row pairs the holder with the same species holding a neutral ability.
// The harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorStatusAbilityPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	inline const FSide MoldBreaker = {TEXT("Species.Excadrill"), TEXT("Ability.MoldBreaker"), 50, 100};

	bool TargetHolds(const FOutcome& Outcome, const FConditionId& VolatileId)
	{
		return Outcome.TargetVolatiles.Contains(VolatileId);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorMajorStatusAbilityTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.MajorStatusPrevention",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorMajorStatusAbilityTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorStatusAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	struct FRow
	{
		const TCHAR* Move;
		const TCHAR* Species;
		const TCHAR* Ability;
		const TCHAR* NeutralAbility;
	};
	const FRow Rows[] = {
		{TEXT("Move.Toxic"), TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), TEXT("Ability.ThickFat")},
		{TEXT("Move.Hypnosis"), TEXT("Species.Hypno"), TEXT("Ability.Insomnia"), TEXT("Ability.Forewarn")},
		{TEXT("Move.WillOWisp"), TEXT("Species.Seaking"), TEXT("Ability.WaterVeil"), TEXT("Ability.SwiftSwim")},
	};
	for (const FRow& Row : Rows)
	{
		FScenario Blocked{Row.Ability, Row.Move};
		Blocked.Opponent = {Row.Species, Row.Ability, 50, 50};
		Check(*this, Catalog, Blocked, [](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestFalse(TEXT("The ability blocks the status"), O.TargetMajorStatus.IsValid());
			});
		FScenario Neutral = Blocked;
		Neutral.Label = Row.NeutralAbility;
		Neutral.Opponent.Ability = Row.NeutralAbility;
		Check(*this, Catalog, Neutral, [](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestTrue(TEXT("Without the ability the status lands"), O.TargetMajorStatus.IsValid());
			});
		// Mold Breaker lands the status, and the holder cures it right away (Gen VII onUpdate).
		FScenario Broken = Blocked;
		Broken.Label = TEXT("Mold Breaker status into a status-blocking ability");
		Broken.Player = MoldBreaker;
		Check(*this, Catalog, Broken, [](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestFalse(TEXT("The holder cures the status at once"), O.TargetMajorStatus.IsValid());
			});
	}

	FScenario Secondary{TEXT("Sludge Bomb into Immunity"), TEXT("Move.SludgeBomb")};
	Secondary.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
	Check(*this, Catalog, Secondary, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Sludge Bomb deals damage"), O.TargetHPLost > 0)
				&& T.TestFalse(TEXT("The forced poison does not land"), O.TargetMajorStatus.IsValid());
		});

	// The faster opponent sets harsh sunlight before the player's Toxic.
	FScenario Sun{TEXT("Toxic into Leaf Guard in sun"), TEXT("Move.Toxic")};
	Sun.Opponent = {TEXT("Species.Tangela"), TEXT("Ability.LeafGuard"), 50, 200};
	Sun.OpponentMove = TEXT("Move.SunnyDay");
	Check(*this, Catalog, Sun, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestFalse(TEXT("Leaf Guard blocks the status in sun"), O.TargetMajorStatus.IsValid());
		});
	FScenario NoSun = Sun;
	NoSun.Label = TEXT("Toxic into Leaf Guard without sun");
	NoSun.OpponentMove = TEXT("Move.Harden");
	Check(*this, Catalog, NoSun, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Without sun the status lands"), O.TargetMajorStatus.IsValid());
		});
	FScenario BrokenSun = Sun;
	BrokenSun.Label = TEXT("Mold Breaker Toxic into Leaf Guard in sun");
	BrokenSun.Player = MoldBreaker;
	Check(*this, Catalog, BrokenSun, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Mold Breaker ignores Leaf Guard"), O.TargetMajorStatus.IsValid());
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorVolatileAbilityTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.VolatilePrevention",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorVolatileAbilityTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorStatusAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;
	const FSide OwnTempo = {TEXT("Species.Slowbro"), TEXT("Ability.OwnTempo"), 50, 50};
	const FSide Oblivious = {TEXT("Species.Slowbro"), TEXT("Ability.Oblivious"), 50, 50};
	const FConditionId Taunt = FBattleVolatileRules::GetTauntId();

	FScenario Confuse{TEXT("Confuse Ray into Own Tempo"), TEXT("Move.ConfuseRay")};
	Confuse.Opponent = OwnTempo;
	Check(*this, Catalog, Confuse, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestFalse(TEXT("Own Tempo blocks confusion"), O.bTargetConfused);
		});
	FScenario ConfuseOblivious = Confuse;
	ConfuseOblivious.Label = TEXT("Confuse Ray into Oblivious");
	ConfuseOblivious.Opponent = Oblivious;
	Check(*this, Catalog, ConfuseOblivious, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Oblivious does not block confusion"), O.bTargetConfused);
		});
	FScenario Psybeam{TEXT("Psybeam into Own Tempo"), TEXT("Move.Psybeam")};
	Psybeam.Opponent = OwnTempo;
	Check(*this, Catalog, Psybeam, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Psybeam deals damage"), O.TargetHPLost > 0)
				&& T.TestFalse(TEXT("The forced confusion does not land"), O.bTargetConfused);
		});
	FScenario BrokenConfuse = Confuse;
	BrokenConfuse.Label = TEXT("Mold Breaker Confuse Ray into Own Tempo");
	BrokenConfuse.Player = MoldBreaker;
	Check(*this, Catalog, BrokenConfuse, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestFalse(TEXT("Own Tempo sheds the confusion at once"), O.bTargetConfused);
		});

	FScenario TauntOblivious{TEXT("Taunt into Oblivious"), TEXT("Move.Taunt")};
	TauntOblivious.Opponent = Oblivious;
	Check(*this, Catalog, TauntOblivious, [&Taunt](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestFalse(TEXT("Oblivious blocks Taunt"), TargetHolds(O, Taunt));
		});
	FScenario TauntOwnTempo = TauntOblivious;
	TauntOwnTempo.Label = TEXT("Taunt into Own Tempo");
	TauntOwnTempo.Opponent = OwnTempo;
	Check(*this, Catalog, TauntOwnTempo, [&Taunt](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Own Tempo does not block Taunt"), TargetHolds(O, Taunt));
		});
	FScenario BrokenTaunt = TauntOblivious;
	BrokenTaunt.Label = TEXT("Mold Breaker Taunt into Oblivious");
	BrokenTaunt.Player = MoldBreaker;
	Check(*this, Catalog, BrokenTaunt, [&Taunt](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestFalse(TEXT("Oblivious sheds the Taunt at once"), TargetHolds(O, Taunt));
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorStatDropAbilityTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.StatDropPrevention",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorStatDropAbilityTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorStatusAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	struct FRow
	{
		const TCHAR* Label;
		const TCHAR* Move;
		FSide Opponent;
		EBattleStat Stat;
		int32 ExpectedStage;
	};
	// The opponent uses Tackle, so Harden's Defense boost does not hide a drop.
	const FRow Rows[] = {
		{TEXT("Growl into Clear Body"), TEXT("Move.Growl"),
			{TEXT("Species.Tentacruel"), TEXT("Ability.ClearBody"), 50, 50}, EBattleStat::Attack, 0},
		{TEXT("Growl into Liquid Ooze Tentacruel"), TEXT("Move.Growl"),
			{TEXT("Species.Tentacruel"), TEXT("Ability.LiquidOoze"), 50, 50}, EBattleStat::Attack, -1},
		{TEXT("Bubble Beam into Clear Body"), TEXT("Move.BubbleBeam"),
			{TEXT("Species.Tentacruel"), TEXT("Ability.ClearBody"), 50, 50}, EBattleStat::Speed, 0},
		{TEXT("Growl into Hyper Cutter"), TEXT("Move.Growl"),
			{TEXT("Species.Kingler"), TEXT("Ability.HyperCutter"), 50, 50}, EBattleStat::Attack, 0},
		{TEXT("Leer into Hyper Cutter"), TEXT("Move.Leer"),
			{TEXT("Species.Kingler"), TEXT("Ability.HyperCutter"), 50, 50}, EBattleStat::Defense, -1},
		{TEXT("Growl into Shell Armor Kingler"), TEXT("Move.Growl"),
			{TEXT("Species.Kingler"), TEXT("Ability.ShellArmor"), 50, 50}, EBattleStat::Attack, -1},
		{TEXT("Leer into Big Pecks"), TEXT("Move.Leer"),
			{TEXT("Species.Pidgeot"), TEXT("Ability.BigPecks"), 50, 50}, EBattleStat::Defense, 0},
		{TEXT("Growl into Big Pecks"), TEXT("Move.Growl"),
			{TEXT("Species.Pidgeot"), TEXT("Ability.BigPecks"), 50, 50}, EBattleStat::Attack, -1},
		{TEXT("Leer into Keen Eye Pidgeot"), TEXT("Move.Leer"),
			{TEXT("Species.Pidgeot"), TEXT("Ability.KeenEye"), 50, 50}, EBattleStat::Defense, -1},
	};
	for (const FRow& Row : Rows)
	{
		FScenario Scenario{Row.Label, Row.Move};
		Scenario.Opponent = Row.Opponent;
		Scenario.OpponentMove = TEXT("Move.Tackle");
		const EBattleStat Stat = Row.Stat;
		const int32 Expected = Row.ExpectedStage;
		Check(*this, Catalog, Scenario, [Stat, Expected](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("The target's stat stage"), Stage(O.TargetStages, Stat), Expected);
			});
		FScenario Broken = Scenario;
		Broken.Label = TEXT("Mold Breaker stat drop");
		Broken.Player = MoldBreaker;
		Check(*this, Catalog, Broken, [Stat](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("Mold Breaker's drop always lands"), Stage(O.TargetStages, Stat), -1);
			});
	}

	// Intimidate on entry: Clear Body and Hyper Cutter stop it; Mold Breaker does not apply.
	for (const TCHAR* Holder : {TEXT("Ability.ClearBody"), TEXT("Ability.LiquidOoze")})
	{
		FScenario Intimidate{Holder, TEXT("Move.Harden")};
		Intimidate.Player = {TEXT("Species.Gyarados"), TEXT("Ability.Intimidate"), 50, 100};
		Intimidate.Opponent = {TEXT("Species.Tentacruel"), Holder, 50, 50};
		Intimidate.OpponentMove = TEXT("Move.Tackle");
		const int32 Expected = FCString::Strcmp(Holder, TEXT("Ability.ClearBody")) == 0 ? 0 : -1;
		Check(*this, Catalog, Intimidate, [Expected](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("Intimidate against the target's Attack"),
					Stage(O.TargetStages, EBattleStat::Attack), Expected);
			});
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorOvercoatAbilityTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.Overcoat",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorOvercoatAbilityTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorStatusAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;
	const FSide Overcoat = {TEXT("Species.Cloyster"), TEXT("Ability.Overcoat"), 50, 50};
	const FSide ShellArmor = {TEXT("Species.Cloyster"), TEXT("Ability.ShellArmor"), 50, 50};

	FScenario Powder{TEXT("Sleep Powder into Overcoat"), TEXT("Move.SleepPowder")};
	Powder.Opponent = Overcoat;
	Check(*this, Catalog, Powder, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Overcoat makes the target immune"), O.bImmune)
				&& T.TestFalse(TEXT("The target stays awake"), O.TargetMajorStatus.IsValid());
		});
	FScenario Plain = Powder;
	Plain.Label = TEXT("Sleep Powder into Shell Armor Cloyster");
	Plain.Opponent = ShellArmor;
	Check(*this, Catalog, Plain, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Without Overcoat the target falls asleep"), O.TargetMajorStatus.IsValid());
		});
	FScenario Broken = Powder;
	Broken.Label = TEXT("Mold Breaker Spore into Overcoat");
	Broken.Move = TEXT("Move.Spore");
	Broken.Player = MoldBreaker;
	Check(*this, Catalog, Broken, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Mold Breaker's powder lands"), O.TargetMajorStatus.IsValid());
		});

	FScenario Sand{TEXT("Overcoat in a sandstorm"), TEXT("Move.Sandstorm")};
	Sand.Opponent = Overcoat;
	Sand.bResolveLastEndTurn = true;
	Check(*this, Catalog, Sand, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Overcoat takes no sandstorm damage"), O.TargetHPAfter, O.TargetMaxHP);
		});
	FScenario PlainSand = Sand;
	PlainSand.Label = TEXT("Shell Armor Cloyster in a sandstorm");
	PlainSand.Opponent = ShellArmor;
	Check(*this, Catalog, PlainSand, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Sandstorm deals 1/16 of max HP"),
				O.TargetHPAfter, O.TargetMaxHP - FMath::Max(1, O.TargetMaxHP / 16));
		});
	return true;
}

#endif
