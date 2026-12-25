#if WITH_DEV_AUTOMATION_TESTS

// Ability Batch 4 MoveBehavior rows: abilities that react to a hit or a status, Gen VII
// rules. Flame Body, Poison Touch, and Cursed Body roll 0-99 and succeed below 30; Aftermath
// and Liquid Ooze hurt the attacker; Stench adds a 10% flinch; Synchronize passes a status
// back. The harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorHitReactionAbilityPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	const TCHAR* const FlameBodyRoll = TEXT("Rule.Ability.FlameBody.Contact");
	const TCHAR* const PoisonTouchRoll = TEXT("Rule.Ability.PoisonTouch.Contact");
	const TCHAR* const CursedBodyRoll = TEXT("Rule.Ability.CursedBody.Hit");

	inline const FSide FastSnorlax = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 100};
	inline const FSide FastVenusaur = {TEXT("Species.Venusaur"), TEXT("Ability.Overgrow"), 50, 100};
	inline const FSide MagicGuard = {TEXT("Species.Clefable"), TEXT("Ability.MagicGuard"), 50, 100};

	bool KnowsMove(const FOutcome& Outcome, const TCHAR* Move)
	{
		return Outcome.PlayerNextLegalMoves.ContainsByPredicate([Move](const FMoveId& Id)
			{
				return Id.GetDefinitionId().GetName() == FName(Move);
			});
	}

	/** Runs a scenario and checks the status each battler ends with (unset = none). */
	void CheckStatuses(FAutomationTestBase& Test, const FBattleDefinitionCatalog& Catalog,
		const FScenario& Scenario, const FConditionId& PlayerStatus, const FConditionId& TargetStatus)
	{
		Check(Test, Catalog, Scenario, [&](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("Attacker status"), O.PlayerMajorStatus, PlayerStatus)
					&& T.TestEqual(TEXT("Target status"), O.TargetMajorStatus, TargetStatus)
					&& T.TestFalse(TEXT("The move is not reported as having no effect"), O.bImmune);
			});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorContactStatusAbilityTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.ContactStatus",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorContactStatusAbilityTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorHitReactionAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;
	const FConditionId None;
	const FConditionId Burn = FBattleMajorStatusRules::GetBurnId();
	const FConditionId Poison = FBattleMajorStatusRules::GetPoisonId();

	FScenario FlameBody{TEXT("Tackle into Flame Body, roll 29"), TEXT("Move.Tackle")};
	FlameBody.Player = FastSnorlax;
	FlameBody.Opponent = {TEXT("Species.Magmar"), TEXT("Ability.FlameBody"), 50, 50};
	FlameBody.Dice.OtherDraws = {{FlameBodyRoll, 29}};
	CheckStatuses(*this, Catalog, FlameBody, Burn, None);

	FScenario FlameBodyMiss = FlameBody;
	FlameBodyMiss.Label = TEXT("Tackle into Flame Body, roll 30");
	FlameBodyMiss.Dice.OtherDraws = {{FlameBodyRoll, 30}};
	CheckStatuses(*this, Catalog, FlameBodyMiss, None, None);

	FScenario FlameBodyRanged = FlameBody;
	FlameBodyRanged.Label = TEXT("Swift into Flame Body");
	FlameBodyRanged.Move = TEXT("Move.Swift");
	CheckStatuses(*this, Catalog, FlameBodyRanged, None, None);

	FScenario FlameBodyFireType = FlameBody;
	FlameBodyFireType.Label = TEXT("Fire-type Tackle into Flame Body");
	FlameBodyFireType.Player = {TEXT("Species.Charizard"), TEXT("Ability.Blaze"), 50, 100};
	CheckStatuses(*this, Catalog, FlameBodyFireType, None, None);

	FScenario PoisonTouch{TEXT("Poison Touch Tackle, roll 29"), TEXT("Move.Tackle")};
	PoisonTouch.Player = {TEXT("Species.Muk"), TEXT("Ability.PoisonTouch"), 50, 100};
	PoisonTouch.Dice.OtherDraws = {{PoisonTouchRoll, 29}};
	CheckStatuses(*this, Catalog, PoisonTouch, None, Poison);

	FScenario PoisonTouchMiss = PoisonTouch;
	PoisonTouchMiss.Label = TEXT("Poison Touch Tackle, roll 30");
	PoisonTouchMiss.Dice.OtherDraws = {{PoisonTouchRoll, 30}};
	CheckStatuses(*this, Catalog, PoisonTouchMiss, None, None);

	FScenario PoisonTouchRanged = PoisonTouch;
	PoisonTouchRanged.Label = TEXT("Poison Touch Swift");
	PoisonTouchRanged.Move = TEXT("Move.Swift");
	CheckStatuses(*this, Catalog, PoisonTouchRanged, None, None);

	FScenario PoisonTouchPoisonType = PoisonTouch;
	PoisonTouchPoisonType.Label = TEXT("Poison Touch Tackle into a Poison type");
	PoisonTouchPoisonType.Opponent = GrassType;
	CheckStatuses(*this, Catalog, PoisonTouchPoisonType, None, None);

	// Caterpie is not a Poison type, so only Shield Dust can stop the poison.
	FScenario PoisonTouchShieldDust = PoisonTouch;
	PoisonTouchShieldDust.Label = TEXT("Poison Touch Tackle into Shield Dust");
	PoisonTouchShieldDust.Opponent = {TEXT("Species.Caterpie"), TEXT("Ability.ShieldDust"), 100, 50};
	PoisonTouchShieldDust.OpponentStartStages = {{EBattleStat::Defense, 6}};
	CheckStatuses(*this, Catalog, PoisonTouchShieldDust, None, None);

	FScenario PoisonTouchSubstitute = PoisonTouch;
	PoisonTouchSubstitute.Label = TEXT("Poison Touch Tackle into a Substitute");
	PoisonTouchSubstitute.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.ThickFat"), 50, 200};
	PoisonTouchSubstitute.OpponentMove = TEXT("Move.Substitute");
	CheckStatuses(*this, Catalog, PoisonTouchSubstitute, None, None);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorCursedBodyTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.CursedBody",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorCursedBodyTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorHitReactionAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	FScenario Disabled{TEXT("Sludge into Cursed Body, roll 29"), TEXT("Move.Sludge")};
	Disabled.Player = FastSnorlax;
	Disabled.Opponent = Ghost;
	Disabled.Dice.OtherDraws = {{CursedBodyRoll, 29}};
	Disabled.PlayerSpareMove = TEXT("Move.Harden");
	Disabled.bReadPlayerNextTurn = true;
	auto ExpectDisabled = [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("The attacker is under Disable"),
					O.PlayerVolatiles.Contains(FBattleVolatileRules::GetDisableId()))
				&& T.TestFalse(TEXT("The used move cannot be chosen next turn"), KnowsMove(O, TEXT("Move.Sludge")))
				&& T.TestTrue(TEXT("The other move still can"), KnowsMove(O, TEXT("Move.Harden")));
		};
	auto ExpectFree = [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestFalse(TEXT("The attacker is not under Disable"),
				O.PlayerVolatiles.Contains(FBattleVolatileRules::GetDisableId()));
		};
	Check(*this, Catalog, Disabled, ExpectDisabled);

	FScenario Missed = Disabled;
	Missed.Label = TEXT("Sludge into Cursed Body, roll 30");
	Missed.Dice.OtherDraws = {{CursedBodyRoll, 30}};
	Check(*this, Catalog, Missed, ExpectFree);

	FScenario Knockout = Disabled;
	Knockout.Label = TEXT("Sludge knocks out Cursed Body");
	Knockout.Opponent.CurrentHP = 1;
	Knockout.bOpponentReserve = true;
	Knockout.bReadPlayerNextTurn = false;
	Check(*this, Catalog, Knockout, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("A fainting holder still disables the move"),
				O.PlayerVolatiles.Contains(FBattleVolatileRules::GetDisableId()));
		});

	FScenario Substitute = Disabled;
	Substitute.Label = TEXT("Sludge into Cursed Body behind a Substitute");
	Substitute.Opponent.Speed = 200;
	Substitute.OpponentMove = TEXT("Move.Substitute");
	Check(*this, Catalog, Substitute, ExpectFree);

	FScenario StatusMove = Disabled;
	StatusMove.Label = TEXT("Will-O-Wisp into Cursed Body");
	StatusMove.Move = TEXT("Move.WillOWisp");
	Check(*this, Catalog, StatusMove, ExpectFree);

	// The turn of the hit counts: turns 2-4 are blocked, turn 5 is free.
	for (const int32 Turns : {3, 4})
	{
		FScenario Duration = Disabled;
		Duration.Label = Turns == 3 ? TEXT("Cursed Body on turn 4") : TEXT("Cursed Body on turn 5");
		Duration.PlayerFirstTurnMove = TEXT("Move.Sludge");
		Duration.Move = TEXT("Move.Harden");
		Duration.PlayerSpareMove = nullptr;
		Duration.Turns = Turns;
		const bool bFree = Turns == 4;
		Check(*this, Catalog, Duration, [bFree](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("The disabled move is legal again"),
					KnowsMove(O, TEXT("Move.Sludge")), bFree);
			});
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorAftermathTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.Aftermath",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorAftermathTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorHitReactionAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;
	auto ExpectHPLost = [this, &Catalog](const FScenario& Scenario, const int32 Divisor)
		{
			Check(*this, Catalog, Scenario, [Divisor](FAutomationTestBase& T, const FOutcome& O)
				{
					return T.TestEqual(TEXT("HP the attacker lost"), O.PlayerHPBefore - O.PlayerHPAfter,
						Divisor == 0 ? 0 : O.PlayerMaxHP / Divisor);
				});
		};

	FScenario Knockout{TEXT("Tackle knocks out Aftermath"), TEXT("Move.Tackle")};
	Knockout.Player = FastSnorlax;
	Knockout.Opponent = {TEXT("Species.Electrode"), TEXT("Ability.Aftermath"), 50, 50, 1};
	Knockout.bOpponentReserve = true;
	ExpectHPLost(Knockout, 4);

	FScenario Ranged = Knockout;
	Ranged.Label = TEXT("Swift knocks out Aftermath");
	Ranged.Move = TEXT("Move.Swift");
	ExpectHPLost(Ranged, 0);

	FScenario Survived = Knockout;
	Survived.Label = TEXT("Tackle leaves Aftermath standing");
	Survived.Opponent.CurrentHP = INDEX_NONE;
	Survived.OpponentStartStages = {{EBattleStat::Defense, 6}};
	ExpectHPLost(Survived, 0);

	FScenario Guarded = Knockout;
	Guarded.Label = TEXT("Magic Guard Tackle knocks out Aftermath");
	Guarded.Player = MagicGuard;
	ExpectHPLost(Guarded, 0);

	FScenario Damp = Knockout;
	Damp.Label = TEXT("Damp Tackle knocks out Aftermath");
	Damp.Player = {TEXT("Species.Golduck"), TEXT("Ability.Damp"), 50, 100};
	ExpectHPLost(Damp, 0);

	// The engine's standing rule for a mutual last knockout: the player loses.
	FScenario Mutual = Knockout;
	Mutual.Label = TEXT("Aftermath knocks out the last attacker");
	Mutual.Player.CurrentHP = 1;
	Mutual.bOpponentReserve = false;
	Check(*this, Catalog, Mutual, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("The attacker fainted"), O.PlayerHPAfter, 0)
				&& T.TestEqual(TEXT("Battle outcome"), O.BattleOutcome, EBattleOutcome::Defeat)
				&& T.TestEqual(TEXT("Outcome cause"), O.OutcomeCause, EBattleOutcomeCause::SimultaneousFaint);
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorLiquidOozeTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.LiquidOoze",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorLiquidOozeTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorHitReactionAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	auto ExpectHalfDrainLost = [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("The drain dealt damage"), O.TargetDamageDealt > 0)
				&& T.TestEqual(TEXT("The drainer loses what it would have healed"),
					O.PlayerHPBefore - O.PlayerHPAfter, FMath::Max(1, (O.TargetDamageDealt + 1) / 2));
		};
	FScenario Drain{TEXT("Giga Drain into Liquid Ooze at full HP"), TEXT("Move.GigaDrain")};
	Drain.Player = FastVenusaur;
	Drain.Opponent = {TEXT("Species.Tentacruel"), TEXT("Ability.LiquidOoze"), 50, 50};
	Check(*this, Catalog, Drain, ExpectHalfDrainLost);

	FScenario Damaged = Drain;
	Damaged.Label = TEXT("Giga Drain into Liquid Ooze at half HP");
	Damaged.PlayerHPDivisor = 2;
	Check(*this, Catalog, Damaged, ExpectHalfDrainLost);

	FScenario Knockout = Damaged;
	Knockout.Label = TEXT("Giga Drain knocks out Liquid Ooze");
	Knockout.Opponent.CurrentHP = 1;
	Knockout.bOpponentReserve = true;
	Check(*this, Catalog, Knockout, ExpectHalfDrainLost);

	FScenario Neutral = Damaged;
	Neutral.Label = TEXT("Giga Drain into Clear Body");
	Neutral.Opponent.Ability = TEXT("Ability.ClearBody");
	Check(*this, Catalog, Neutral, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("The drain heals"), O.PlayerHPAfter > O.PlayerHPBefore);
		});

	FScenario Guarded = Damaged;
	Guarded.Label = TEXT("Magic Guard Giga Drain into Liquid Ooze");
	Guarded.Player = MagicGuard;
	Check(*this, Catalog, Guarded, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Magic Guard neither heals nor loses HP"), O.PlayerHPAfter, O.PlayerHPBefore);
		});

	FScenario Seed{TEXT("Leech Seed on Liquid Ooze"), TEXT("Move.LeechSeed")};
	Seed.Player = FastVenusaur;
	Seed.Opponent = Drain.Opponent;
	Seed.bResolveLastEndTurn = true;
	Check(*this, Catalog, Seed, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("The seed drains the holder"), O.TargetHPLost > 0)
				&& T.TestEqual(TEXT("The seeder loses the same HP"),
					O.PlayerHPBefore - O.PlayerHPAfter, O.TargetHPLost);
		});

	FScenario SeedKnockout = Seed;
	SeedKnockout.Label = TEXT("Leech Seed knocks out Liquid Ooze");
	SeedKnockout.Opponent.CurrentHP = 1;
	SeedKnockout.bOpponentReserve = true;
	Check(*this, Catalog, SeedKnockout, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("The seeder loses the HP actually drained"),
				O.PlayerHPBefore - O.PlayerHPAfter, 1);
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorStenchTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.Stench",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorStenchTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorHitReactionAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;
	auto Expect = [this, &Catalog](const FScenario& Scenario, const bool bFlinched, const int32 Draws)
		{
			Check(*this, Catalog, Scenario, [bFlinched, Draws](FAutomationTestBase& T, const FOutcome& O)
				{
					return T.TestEqual(TEXT("The target flinches"), O.bTargetFlinched, bFlinched)
						&& T.TestEqual(TEXT("Secondary rolls"), O.SecondaryDraws, Draws);
				});
		};

	FScenario Stench{TEXT("Stench Tackle, roll 9"), TEXT("Move.Tackle")};
	Stench.Player = {TEXT("Species.Muk"), TEXT("Ability.Stench"), 50, 100};
	Stench.Dice.Secondary = 9;
	Expect(Stench, true, 1);

	FScenario Missed = Stench;
	Missed.Label = TEXT("Stench Tackle, roll 10");
	Missed.Dice.Secondary = 10;
	Expect(Missed, false, 1);

	FScenario Neutral = Stench;
	Neutral.Label = TEXT("Sticky Hold Tackle");
	Neutral.Player.Ability = TEXT("Ability.StickyHold");
	Expect(Neutral, false, 0);

	FScenario Bite = Stench;
	Bite.Label = TEXT("Stench Bite keeps its own 30%");
	Bite.Move = TEXT("Move.Bite");
	Bite.Dice.Secondary = 29;
	Expect(Bite, true, 1);

	FScenario TwoHits = Stench;
	TwoHits.Label = TEXT("Stench Double Kick rolls for each hit");
	TwoHits.Move = TEXT("Move.DoubleKick");
	TwoHits.Dice.SecondaryDraws = {10, 9};
	Expect(TwoHits, true, 2);

	FScenario Blocked = Stench;
	Blocked.Label = TEXT("Stench Tackle into Inner Focus");
	Blocked.Opponent = InnerFocus;
	Expect(Blocked, false, 1);

	FScenario Status = Stench;
	Status.Label = TEXT("Stench Thunder Wave");
	Status.Move = TEXT("Move.ThunderWave");
	Expect(Status, false, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorSynchronizeTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.Synchronize",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorSynchronizeTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorHitReactionAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;
	const FConditionId None;
	const FConditionId Burn = FBattleMajorStatusRules::GetBurnId();
	const FConditionId Toxic = FBattleMajorStatusRules::GetToxicId();
	const FConditionId Paralysis = FBattleMajorStatusRules::GetParalysisId();
	const FConditionId Sleep = FBattleMajorStatusRules::GetSleepId();
	const FSide Blastoise = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 100};

	FScenario PassedBurn{TEXT("Will-O-Wisp on Synchronize"), TEXT("Move.WillOWisp")};
	PassedBurn.Player = Blastoise;
	PassedBurn.Opponent = {TEXT("Species.Alakazam"), TEXT("Ability.Synchronize"), 50, 50};
	CheckStatuses(*this, Catalog, PassedBurn, Burn, Burn);

	FScenario Neutral = PassedBurn;
	Neutral.Label = TEXT("Will-O-Wisp on Inner Focus");
	Neutral.Opponent.Ability = TEXT("Ability.InnerFocus");
	CheckStatuses(*this, Catalog, Neutral, None, Burn);

	FScenario PassedToxic = PassedBurn;
	PassedToxic.Label = TEXT("Toxic on Synchronize");
	PassedToxic.Move = TEXT("Move.Toxic");
	CheckStatuses(*this, Catalog, PassedToxic, Toxic, Toxic);

	FScenario SleepStays = PassedBurn;
	SleepStays.Label = TEXT("Spore on Synchronize");
	SleepStays.Move = TEXT("Move.Spore");
	CheckStatuses(*this, Catalog, SleepStays, None, Sleep);

	FScenario FireType = PassedBurn;
	FireType.Label = TEXT("Fire-type Will-O-Wisp on Synchronize");
	FireType.Player = {TEXT("Species.Charizard"), TEXT("Ability.Blaze"), 50, 100};
	CheckStatuses(*this, Catalog, FireType, None, Burn);

	FScenario AlreadyBurned = PassedToxic;
	AlreadyBurned.Label = TEXT("Burned attacker's Toxic on Synchronize");
	AlreadyBurned.PlayerStatus = Burn;
	CheckStatuses(*this, Catalog, AlreadyBurned, Burn, Toxic);

	FScenario Secondary = PassedBurn;
	Secondary.Label = TEXT("Thunder Punch paralyzes Synchronize");
	Secondary.Move = TEXT("Move.ThunderPunch");
	Secondary.OpponentStartStages = {{EBattleStat::Defense, 6}};
	CheckStatuses(*this, Catalog, Secondary, Paralysis, Paralysis);

	// The attacker holds Synchronize: the ability that statused it gets the status back.
	FScenario Contact{TEXT("Synchronize attacker into Effect Spore"), TEXT("Move.Tackle")};
	Contact.Player = {TEXT("Species.Alakazam"), TEXT("Ability.Synchronize"), 50, 100};
	Contact.Opponent = {TEXT("Species.Parasect"), TEXT("Ability.EffectSpore"), 50, 50};
	Contact.Dice.OtherDraws = {{TEXT("Rule.Ability.EffectSpore.Contact"), 11}};
	CheckStatuses(*this, Catalog, Contact, Paralysis, Paralysis);
	return true;
}

#endif
