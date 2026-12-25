#if WITH_DEV_AUTOMATION_TESTS

// Ability Batch 5 MoveBehavior rows: abilities that change their holder's own stats or Speed,
// Gen VII rules. Defiant answers a stat drop, Justified/Rattled/Weak Armor a hit, Steadfast a
// flinch, Moxie a knockout, Download an entry; Quick Feet and Sand Rush change turn order.
// The harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleAbility.h"
#include "Battle/BattleMajorStatus.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorStatBoostAbilityPrivate
{
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;

	inline const FSide FastSnorlax = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 100};
	inline const FSide Defiant = {TEXT("Species.Primeape"), TEXT("Ability.Defiant"), 50, 50};
	inline const FSide Moxie = {TEXT("Species.Pinsir"), TEXT("Ability.Moxie"), 50, 100};

	/** Expected stages, checked against every stat: a stat not listed must be 0. */
	using FExpectedStages = TArray<FStartStage>;

	bool StagesAre(FAutomationTestBase& Test, const TCHAR* Who,
		const FBattleStatStages& Stages, const FExpectedStages& Expected)
	{
		bool bOk = true;
		for (const EBattleStat Stat : {EBattleStat::Attack, EBattleStat::Defense,
			EBattleStat::SpecialAttack, EBattleStat::SpecialDefense, EBattleStat::Speed,
			EBattleStat::Accuracy, EBattleStat::Evasion})
		{
			const FStartStage* Match = Expected.FindByPredicate(
				[Stat](const FStartStage& Entry) { return Entry.Stat == Stat; });
			bOk &= Test.TestEqual(
				FString::Printf(TEXT("%s stage of stat %d"), Who, static_cast<int32>(Stat)),
				Stage(Stages, Stat), Match != nullptr ? Match->Stage : 0);
		}
		return bOk;
	}

	void CheckTargetStages(FAutomationTestBase& Test, const FBattleDefinitionCatalog& Catalog,
		const FScenario& Scenario, const FExpectedStages& Expected)
	{
		Check(Test, Catalog, Scenario, [&Expected](FAutomationTestBase& T, const FOutcome& O)
			{
				return StagesAre(T, TEXT("Target"), O.TargetStages, Expected);
			});
	}

	void CheckPlayerStages(FAutomationTestBase& Test, const FBattleDefinitionCatalog& Catalog,
		const FScenario& Scenario, const FExpectedStages& Expected)
	{
		Check(Test, Catalog, Scenario, [&Expected](FAutomationTestBase& T, const FOutcome& O)
			{
				return StagesAre(T, TEXT("Player"), O.PlayerStages, Expected);
			});
	}

	void CheckMovedFirst(FAutomationTestBase& Test, const FBattleDefinitionCatalog& Catalog,
		const FScenario& Scenario, const bool bExpected)
	{
		Check(Test, Catalog, Scenario, [bExpected](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("The player moved first"), O.bPlayerMovedFirstLastTurn, bExpected);
			});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorDefiantTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.Defiant",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorDefiantTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorStatBoostAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;
	using EStat = EBattleStat;

	// The target's own Harden adds +1 Defense in every row.
	FScenario Growl{TEXT("Growl into Defiant"), TEXT("Move.Growl")};
	Growl.Player = FastSnorlax;
	Growl.Opponent = Defiant;
	CheckTargetStages(*this, Catalog, Growl, {{EStat::Attack, 1}, {EStat::Defense, 1}});

	FScenario Screech = Growl;
	Screech.Label = TEXT("Screech into Defiant: one boost for a two-stage drop");
	Screech.Move = TEXT("Move.Screech");
	CheckTargetStages(*this, Catalog, Screech, {{EStat::Attack, 2}, {EStat::Defense, -1}});

	FScenario Tickle = Growl;
	Tickle.Label = TEXT("Tickle into Defiant: one boost per lowered stat");
	Tickle.Move = TEXT("Move.Tickle");
	CheckTargetStages(*this, Catalog, Tickle, {{EStat::Attack, 3}, {EStat::Defense, 0}});

	FScenario MoldBreaker = Growl;
	MoldBreaker.Label = TEXT("Mold Breaker Growl into Defiant");
	MoldBreaker.Player = {TEXT("Species.Pinsir"), TEXT("Ability.MoldBreaker"), 50, 100};
	CheckTargetStages(*this, Catalog, MoldBreaker, {{EStat::Attack, 1}, {EStat::Defense, 1}});

	FScenario Intimidate = Growl;
	Intimidate.Label = TEXT("Intimidate on entry against Defiant");
	Intimidate.Player = {TEXT("Species.Gyarados"), TEXT("Ability.Intimidate"), 50, 100};
	Intimidate.Move = TEXT("Move.Harden");
	CheckTargetStages(*this, Catalog, Intimidate, {{EStat::Attack, 1}, {EStat::Defense, 1}});

	FScenario SelfDrop{TEXT("Close Combat lowers the Defiant user's own stats"), TEXT("Move.CloseCombat")};
	SelfDrop.Player = {TEXT("Species.Primeape"), TEXT("Ability.Defiant"), 50, 100};
	CheckPlayerStages(*this, Catalog, SelfDrop, {{EStat::Defense, -1}, {EStat::SpecialDefense, -1}});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorHitStatReactionTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.HitStatReaction",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorHitStatReactionTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorStatBoostAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;
	using EStat = EBattleStat;

	// The target's own Harden adds +1 Defense unless the row says otherwise.
	FScenario Justified{TEXT("Night Slash into Justified"), TEXT("Move.NightSlash")};
	Justified.Player = FastSnorlax;
	Justified.Opponent = {TEXT("Species.Arcanine"), TEXT("Ability.Justified"), 50, 50};
	CheckTargetStages(*this, Catalog, Justified, {{EStat::Attack, 1}, {EStat::Defense, 1}});

	FScenario JustifiedOther = Justified;
	JustifiedOther.Label = TEXT("Tackle into Justified");
	JustifiedOther.Move = TEXT("Move.Tackle");
	CheckTargetStages(*this, Catalog, JustifiedOther, {{EStat::Defense, 1}});

	FScenario JustifiedCrunch = Justified;
	JustifiedCrunch.Label = TEXT("Crunch lowers Defense and triggers Justified");
	JustifiedCrunch.Move = TEXT("Move.Crunch");
	CheckTargetStages(*this, Catalog, JustifiedCrunch, {{EStat::Attack, 1}, {EStat::Defense, 0}});

	FScenario JustifiedSubstitute = Justified;
	JustifiedSubstitute.Label = TEXT("Night Slash into Justified behind a Substitute");
	JustifiedSubstitute.Opponent.Speed = 200;
	JustifiedSubstitute.OpponentMove = TEXT("Move.Substitute");
	CheckTargetStages(*this, Catalog, JustifiedSubstitute, {});

	// Level 100 and +6 defenses keep Magikarp standing.
	const FSide Magikarp = {TEXT("Species.Magikarp"), TEXT("Ability.Rattled"), 100, 50};
	for (const TCHAR* Move : {TEXT("Move.XScissor"), TEXT("Move.NightSlash"), TEXT("Move.ShadowBall")})
	{
		FScenario Rattled{Move, Move};
		Rattled.Player = FastSnorlax;
		Rattled.Opponent = Magikarp;
		Rattled.Dice.Secondary = 99;
		Rattled.OpponentStartStages = {{EStat::Defense, 5}, {EStat::SpecialDefense, 6}};
		CheckTargetStages(*this, Catalog, Rattled,
			{{EStat::Speed, 1}, {EStat::Defense, 6}, {EStat::SpecialDefense, 6}});
	}

	FScenario RattledOther{TEXT("Tackle into Rattled"), TEXT("Move.Tackle")};
	RattledOther.Player = FastSnorlax;
	RattledOther.Opponent = Magikarp;
	RattledOther.OpponentStartStages = {{EStat::Defense, 5}};
	CheckTargetStages(*this, Catalog, RattledOther, {{EStat::Defense, 6}});

	// The Speed boost from Intimidate only exists from Generation VIII on.
	FScenario RattledIntimidate{TEXT("Intimidate against Rattled"), TEXT("Move.Harden")};
	RattledIntimidate.Player = {TEXT("Species.Gyarados"), TEXT("Ability.Intimidate"), 50, 100};
	RattledIntimidate.Opponent = Magikarp;
	CheckTargetStages(*this, Catalog, RattledIntimidate, {{EStat::Attack, -1}, {EStat::Defense, 1}});

	FScenario WeakArmor{TEXT("Tackle into Weak Armor"), TEXT("Move.Tackle")};
	WeakArmor.Player = FastSnorlax;
	WeakArmor.Opponent = {TEXT("Species.Kabutops"), TEXT("Ability.WeakArmor"), 50, 50};
	WeakArmor.OpponentMove = TEXT("Move.SwordsDance");
	CheckTargetStages(*this, Catalog, WeakArmor,
		{{EStat::Attack, 2}, {EStat::Defense, -1}, {EStat::Speed, 2}});

	FScenario WeakArmorMultiHit = WeakArmor;
	WeakArmorMultiHit.Label = TEXT("Five Fury Attack hits into Weak Armor: Speed stops at +6");
	WeakArmorMultiHit.Move = TEXT("Move.FuryAttack");
	WeakArmorMultiHit.Dice.MultiHit = 19;
	CheckTargetStages(*this, Catalog, WeakArmorMultiHit,
		{{EStat::Attack, 2}, {EStat::Defense, -5}, {EStat::Speed, 6}});

	FScenario WeakArmorSpecial = WeakArmor;
	WeakArmorSpecial.Label = TEXT("Swift into Weak Armor");
	WeakArmorSpecial.Move = TEXT("Move.Swift");
	CheckTargetStages(*this, Catalog, WeakArmorSpecial, {{EStat::Attack, 2}});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorSteadfastTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.Steadfast",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorSteadfastTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorStatBoostAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;
	using EStat = EBattleStat;

	FScenario Flinch{TEXT("Headbutt flinches Steadfast"), TEXT("Move.Headbutt")};
	Flinch.Player = FastSnorlax;
	Flinch.Opponent = {TEXT("Species.Machamp"), TEXT("Ability.Steadfast"), 50, 50};
	CheckTargetStages(*this, Catalog, Flinch, {{EStat::Speed, 1}});

	FScenario NoFlinch = Flinch;
	NoFlinch.Label = TEXT("Headbutt without a flinch into Steadfast");
	NoFlinch.Dice.Secondary = 99;
	CheckTargetStages(*this, Catalog, NoFlinch, {{EStat::Defense, 1}});

	FScenario MovedAlready = Flinch;
	MovedAlready.Label = TEXT("Headbutt after Steadfast already moved");
	MovedAlready.Opponent.Speed = 200;
	CheckTargetStages(*this, Catalog, MovedAlready, {{EStat::Defense, 1}});

	FScenario Capped = Flinch;
	Capped.Label = TEXT("Headbutt flinches Steadfast at +6 Speed");
	Capped.Player.Speed = 1000;
	Capped.OpponentStartStages = {{EStat::Speed, 6}};
	CheckTargetStages(*this, Catalog, Capped, {{EStat::Speed, 6}});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorMoxieTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.Moxie",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorMoxieTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorStatBoostAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;
	using EStat = EBattleStat;

	FScenario Knockout{TEXT("Moxie Tackle knocks out"), TEXT("Move.Tackle")};
	Knockout.Player = Moxie;
	Knockout.Opponent.CurrentHP = 1;
	Knockout.bOpponentReserve = true;
	CheckPlayerStages(*this, Catalog, Knockout, {{EStat::Attack, 1}});

	FScenario Survived = Knockout;
	Survived.Label = TEXT("Moxie Tackle does not knock out");
	Survived.Opponent.CurrentHP = INDEX_NONE;
	CheckPlayerStages(*this, Catalog, Survived, {});

	FScenario Capped = Knockout;
	Capped.Label = TEXT("Moxie at +6 Attack");
	Capped.PlayerStartStages = {{EStat::Attack, 6}};
	CheckPlayerStages(*this, Catalog, Capped, {{EStat::Attack, 6}});

	FScenario LastOpponent = Knockout;
	LastOpponent.Label = TEXT("Moxie knocks out the last opponent");
	LastOpponent.bOpponentReserve = false;
	Check(*this, Catalog, LastOpponent, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Battle outcome"), O.BattleOutcome, EBattleOutcome::Victory);
		});

	// Earthquake knocks out the ally and one opponent; the other opponent survives.
	FSpreadScenario Spread{TEXT("Moxie Earthquake knocks out two"), TEXT("Move.Earthquake")};
	Spread.User = {TEXT("Species.Gyarados"), TEXT("Ability.Moxie"), 50, 200};
	Spread.Others.CurrentHP = 1;
	Spread.OpponentRight = FSide{TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 100, 50};
	CheckSpread(*this, Catalog, Spread, [](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return T.TestTrue(TEXT("The right opponent survives"),
					O.OpponentRight.HPLost > 0 && O.OpponentRight.HPLost < O.OpponentRight.MaxHP)
				&& StagesAre(T, TEXT("User"), O.UserStages, {{EStat::Attack, 2}});
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorDownloadTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.Download",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorDownloadTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorStatBoostAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;
	using EStat = EBattleStat;
	const FSide Porygon = {TEXT("Species.Porygon"), TEXT("Ability.Download"), 50, 100};

	FScenario LowerDefense{TEXT("Download against lower Defense"), TEXT("Move.Tackle")};
	LowerDefense.Player = Porygon;
	LowerDefense.OpponentStartStages = {{EStat::SpecialDefense, 6}};
	CheckPlayerStages(*this, Catalog, LowerDefense, {{EStat::Attack, 1}});

	FScenario LowerSpecialDefense = LowerDefense;
	LowerSpecialDefense.Label = TEXT("Download against lower Sp. Def");
	LowerSpecialDefense.OpponentStartStages = {{EStat::Defense, 6}};
	CheckPlayerStages(*this, Catalog, LowerSpecialDefense, {{EStat::SpecialAttack, 1}});

	// Doubles: Blastoise (Defense below Sp. Def) next to a Kabutops with far more Defense.
	FSpreadScenario Double{TEXT("Download totals both opponents"), TEXT("Move.Swift")};
	Double.User = {TEXT("Species.Porygon"), TEXT("Ability.Download"), 50, 200};
	Double.OpponentRight = FSide{TEXT("Species.Kabutops"), TEXT("Ability.BattleArmor"), 100, 50};
	CheckSpread(*this, Catalog, Double, [](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return StagesAre(T, TEXT("User"), O.UserStages, {{EStat::SpecialAttack, 1}});
		});

	FBattleAbilityStatChange Boost;
	TestTrue(TEXT("Equal totals raise a stat"), FBattleAbilityRules::TryGetDownloadBoost(
		FBattleAbilityRules::GetDownloadId(), false, 100, 100, Boost));
	TestTrue(TEXT("Equal totals raise Sp. Atk"), Boost.Stat == EStat::SpecialAttack && Boost.Delta == 1);
	TestFalse(TEXT("No opponent gives no boost"), FBattleAbilityRules::TryGetDownloadBoost(
		FBattleAbilityRules::GetDownloadId(), false, 0, 0, Boost));
	TestFalse(TEXT("A suppressed holder gets no boost"), FBattleAbilityRules::TryGetDownloadBoost(
		FBattleAbilityRules::GetDownloadId(), true, 100, 100, Boost));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorSpeedAbilityTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.QuickFeetSandRush",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorSpeedAbilityTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorStatBoostAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	// 60 Speed becomes 90: past 89, not past 91.
	FScenario QuickFeet{TEXT("Quick Feet without a status"), TEXT("Move.Tackle")};
	QuickFeet.Player = {TEXT("Species.Jolteon"), TEXT("Ability.QuickFeet"), 50, 60};
	QuickFeet.Opponent.Speed = 89;
	CheckMovedFirst(*this, Catalog, QuickFeet, false);

	FScenario Burned = QuickFeet;
	Burned.Label = TEXT("Burned Quick Feet against 89 Speed");
	Burned.PlayerStatus = FBattleMajorStatusRules::GetBurnId();
	CheckMovedFirst(*this, Catalog, Burned, true);

	FScenario BurnedSlower = Burned;
	BurnedSlower.Label = TEXT("Burned Quick Feet against 91 Speed");
	BurnedSlower.Opponent.Speed = 91;
	CheckMovedFirst(*this, Catalog, BurnedSlower, false);

	FScenario Paralyzed = QuickFeet;
	Paralyzed.Label = TEXT("Paralyzed Quick Feet keeps its full boost");
	Paralyzed.PlayerStatus = FBattleMajorStatusRules::GetParalysisId();
	Paralyzed.Dice.OtherDraws = {{TEXT("Rule.MajorStatus.Paralysis.ActionGate"), 3}};
	CheckMovedFirst(*this, Catalog, Paralyzed, true);

	// 60 Speed becomes 120 in a sandstorm: past 119, not past 121.
	FScenario SandRush{TEXT("Sand Rush in a sandstorm against 119 Speed"), TEXT("Move.Tackle")};
	SandRush.Player = {TEXT("Species.Excadrill"), TEXT("Ability.SandRush"), 50, 60};
	SandRush.PlayerFirstTurnMove = TEXT("Move.Sandstorm");
	SandRush.Turns = 2;
	SandRush.Opponent.Speed = 119;
	CheckMovedFirst(*this, Catalog, SandRush, true);

	FScenario SandRushSlower = SandRush;
	SandRushSlower.Label = TEXT("Sand Rush in a sandstorm against 121 Speed");
	SandRushSlower.Opponent.Speed = 121;
	CheckMovedFirst(*this, Catalog, SandRushSlower, false);

	FScenario SandRushClear = SandRush;
	SandRushClear.Label = TEXT("Sand Rush without a sandstorm");
	SandRushClear.PlayerFirstTurnMove = TEXT("Move.Harden");
	CheckMovedFirst(*this, Catalog, SandRushClear, false);

	// Every catalog holder is a Ground type, so the damage immunity is checked as a rule.
	const FAbilityId SandRushId = FBattleAbilityRules::GetSandRushId();
	TestTrue(TEXT("Sand Rush stops sandstorm damage"),
		FBattleAbilityRules::ShouldSandRushPreventResidual(SandRushId, false, true));
	TestFalse(TEXT("A suppressed Sand Rush does not"),
		FBattleAbilityRules::ShouldSandRushPreventResidual(SandRushId, true, true));
	return true;
}

#endif
