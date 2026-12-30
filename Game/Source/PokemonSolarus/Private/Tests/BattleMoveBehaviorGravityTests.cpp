#if WITH_DEV_AUTOMATION_TESTS

// Batch 27 MoveBehavior rows, Gen VII rules: Gravity boosts accuracy by 6840/4096 (leaving OHKO
// unaffected), grounds Flying/Levitate/AirBalloon for Ground moves, hazards, Arena Trap, and
// terrains, lands Fly/Bounce without touching Dig/Dive/SolarBeam, removes MagnetRise/Telekinesis,
// blocks GravityBanned moves with GravityBlocked (offering Struggle if all blocked), cancels a
// same-turn slower GravityBanned move without spending PP, fails if already active, and expires
// after 5 turns.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleActionQueue.h"
#include "Battle/BattleFieldSideConditions.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorGravityPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	const TCHAR* const Gravity = TEXT("Move.Gravity");
	const TCHAR* const ZapCannon = TEXT("Move.ZapCannon");
	const TCHAR* const SheerCold = TEXT("Move.SheerCold");
	const TCHAR* const Earthquake = TEXT("Move.Earthquake");
	const TCHAR* const Fly = TEXT("Move.Fly");
	const TCHAR* const Bounce = TEXT("Move.Bounce");
	const TCHAR* const Dig = TEXT("Move.Dig");
	const TCHAR* const Dive = TEXT("Move.Dive");
	const TCHAR* const SolarBeam = TEXT("Move.SolarBeam");
	const TCHAR* const MagnetRise = TEXT("Move.MagnetRise");
	const TCHAR* const Telekinesis = TEXT("Move.Telekinesis");
	const TCHAR* const Spikes = TEXT("Move.Spikes");
	const TCHAR* const GrassyTerrain = TEXT("Move.GrassyTerrain");
	const TCHAR* const Harden = TEXT("Move.Harden");

	inline const FSide User = {TEXT("Species.Alakazam"), TEXT("Ability.InnerFocus"), 50, 200};
	inline const FSide Flying = {TEXT("Species.Charizard"), TEXT("Ability.Blaze"), 50, 50};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorGravityAccuracyAndGroundingTest,
	"PokemonSolarus.Battle.MoveBehavior.Gravity.AccuracyAndGrounding",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorGravityAccuracyAndGroundingTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorGravityPrivate;
	(void)Parameters;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	// 50% accuracy * 6840 / 4096 = 83%: draw 82 hits, draw 83 misses.
	FScenario AccHit{TEXT("Gravity boosts 50 accuracy to 83 (draw 82 hits)"), ZapCannon};
	AccHit.Player = User;
	AccHit.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
	AccHit.PlayerFirstTurnMove = Gravity;
	AccHit.Turns = 2;
	AccHit.Dice.Accuracy = 82;
	Check(*this, Fixture.Catalog, AccHit, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Condition.Gravity active"), O.FieldEffects.Contains(FBattleFieldSideConditionRules::GetGravityId()))
			&& T.TestFalse(TEXT("Draw 82 hits under Gravity"), O.bMissed);
	});

	FScenario AccMiss = AccHit;
	AccMiss.Label = TEXT("Gravity boosts 50 accuracy to 83 (draw 83 misses)");
	AccMiss.Dice.Accuracy = 83;
	Check(*this, Fixture.Catalog, AccMiss, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Draw 83 misses under Gravity"), O.bMissed);
	});

	// OHKO accuracy is NOT boosted by Gravity (30% at equal level: draw 30 misses).
	FScenario OhkoUnchanged{TEXT("Gravity does not boost OHKO accuracy"), SheerCold};
	OhkoUnchanged.Player = User;
	OhkoUnchanged.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
	OhkoUnchanged.PlayerFirstTurnMove = Gravity;
	OhkoUnchanged.Turns = 2;
	OhkoUnchanged.Dice.Accuracy = 30;
	Check(*this, Fixture.Catalog, OhkoUnchanged, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Sheer Cold draw 30 still misses under Gravity"), O.bMissed);
	});

	// Grounds Flying, Levitate, and Air Balloon for Earthquake.
	FSide Balloon = Flying;
	Balloon.HeldItem = TEXT("Item.AirBalloon");
	const FSide AirborneTargets[] = {
		Flying,
		{TEXT("Species.Weezing"), TEXT("Ability.Levitate"), 50, 50},
		Balloon,
	};
	for (const FSide& Airborne : AirborneTargets)
	{
		FScenario GroundEq{TEXT("Gravity grounds airborne target for Earthquake"), Earthquake};
		GroundEq.Player = User;
		GroundEq.Opponent = Airborne;
		GroundEq.PlayerFirstTurnMove = Gravity;
		GroundEq.Turns = 2;
		GroundEq.Dice.DamageRoll = 0;
		Check(*this, Fixture.Catalog, GroundEq, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestFalse(TEXT("Earthquake is not immune under Gravity"), O.bImmune)
				&& T.TestTrue(TEXT("Earthquake deals damage under Gravity"), O.LastUseDamage > 0);
		});
	}

	// Grounds Flying target for Spikes switch-in damage.
	FScenario SpikesHit{TEXT("Gravity grounds Flying switch-in for Spikes"), Gravity};
	SpikesHit.Player = User;
	SpikesHit.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
	SpikesHit.bOpponentReserve = true;
	SpikesHit.OpponentReserve = Flying;
	SpikesHit.PlayerTurnMoves = {Spikes, Gravity, Harden};
	SpikesHit.OpponentSwitchTurn = 2;
	SpikesHit.Turns = 3;
	Check(*this, Fixture.Catalog, SpikesHit, [](FAutomationTestBase& T, const FOutcome& O)
	{
		const FBattleBattlerState& Reserve = O.Forms.Get(OpponentReserveBattler);
		return T.TestTrue(TEXT("Flying reserve took Spikes damage under Gravity"),
			Reserve.CurrentHP < Reserve.PermanentStats.MaxHP);
	});

	// Grounds Flying target for Arena Trap and Grassy Terrain healing.
	FScenario ArenaTrap{TEXT("Gravity lets Arena Trap hold Flying opponent"), Gravity};
	ArenaTrap.Player = {TEXT("Species.Dugtrio"), TEXT("Ability.ArenaTrap"), 50, 200};
	ArenaTrap.Opponent = Flying;
	ArenaTrap.bOpponentReserve = true;
	ArenaTrap.bReadTargetSwitchLegality = true;
	Check(*this, Fixture.Catalog, ArenaTrap, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Flying target cannot switch out of Arena Trap under Gravity"),
			O.bTargetCanSwitchNextTurn);
	});

	FScenario Terrain{TEXT("Gravity lets Grassy Terrain heal Flying battler"), Gravity};
	Terrain.Player = Flying;
	Terrain.Player.Speed = 200;
	Terrain.PlayerHPDivisor = 2;
	Terrain.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
	Terrain.OpponentMove = GrassyTerrain;
	Terrain.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, Terrain, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Flying user heals from Grassy Terrain under Gravity"),
			O.PlayerHPAfter > O.PlayerHPBefore);
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorGravityStartAndBansTest,
	"PokemonSolarus.Battle.MoveBehavior.Gravity.StartBansAndExpiry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorGravityStartAndBansTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorGravityPrivate;
	(void)Parameters;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	// Lands Fly and Bounce on start (and clears charge) without touching Dig, Dive, or SolarBeam.
	for (const TCHAR* AirMove : {Fly, Bounce})
	{
		FScenario Land{TEXT("Gravity lands airborne charge move"), Gravity};
		Land.Player = User;
		Land.Player.Speed = 50;
		Land.Opponent = {TEXT("Species.Charizard"), TEXT("Ability.Blaze"), 50, 200};
		Land.OpponentMove = AirMove;
		Land.Turns = 1;
		Check(*this, Fixture.Catalog, Land, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestFalse(TEXT("FlySemiInvulnerable cleared"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetFlySemiInvulnerableId()))
				&& T.TestFalse(TEXT("Charging cleared"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetChargingId()));
		});
	}
	for (const TCHAR* OtherCharge : {Dig, Dive, SolarBeam})
	{
		FScenario Keep{TEXT("Gravity preserves non-airborne charge move"), Gravity};
		Keep.Player = User;
		Keep.Player.Speed = 50;
		Keep.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 200};
		Keep.OpponentMove = OtherCharge;
		Keep.Turns = 1;
		Check(*this, Fixture.Catalog, Keep, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Non-airborne Charging stays active"),
				O.TargetVolatiles.Contains(FBattleVolatileRules::GetChargingId()));
		});
	}

	// Removes Magnet Rise and Telekinesis immediately on start.
	FScenario RemoveMR{TEXT("Gravity removes Magnet Rise on start"), Gravity};
	RemoveMR.Player = User;
	RemoveMR.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 200};
	RemoveMR.OpponentMove = MagnetRise;
	Check(*this, Fixture.Catalog, RemoveMR, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("MagnetRise removed by Gravity"),
			O.TargetVolatiles.Contains(FBattleVolatileRules::GetMagnetRiseId()));
	});

	FScenario RemoveTK{TEXT("Gravity removes Telekinesis on start"), Gravity};
	RemoveTK.Player = User;
	RemoveTK.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
	RemoveTK.PlayerTurnMoves = {Telekinesis, Gravity};
	RemoveTK.Turns = 2;
	Check(*this, Fixture.Catalog, RemoveTK, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Telekinesis removed by Gravity"),
			O.TargetVolatiles.Contains(FBattleVolatileRules::GetTelekinesisId()));
	});

	// All 7 GravityBanned moves marked GravityBlocked; SkyAttack stays legal.
	const TCHAR* const BannedMoves[] = {
		TEXT("Move.Fly"), TEXT("Move.Bounce"), TEXT("Move.Splash"),
		TEXT("Move.JumpKick"), TEXT("Move.HighJumpKick"),
		TEXT("Move.MagnetRise"), TEXT("Move.Telekinesis"),
	};
	for (const TCHAR* Banned : BannedMoves)
	{
		FScenario BanCheck{Banned, Gravity};
		BanCheck.Player = User;
		BanCheck.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
		BanCheck.PlayerSpareMove = Banned;
		BanCheck.bReadPlayerNextTurn = true;
		Check(*this, Fixture.Catalog, BanCheck, [Banned](FAutomationTestBase& T, const FOutcome& O)
		{
			const FMoveId BannedId = MakeDefinitionId<FMoveId>(Banned);
			return T.TestTrue(TEXT("Banned move is marked GravityBlocked"),
				O.PlayerNextGravityBlockedMoves.Contains(BannedId))
				&& T.TestFalse(TEXT("Banned move is not legal"),
					O.PlayerNextLegalMoves.Contains(BannedId));
		});
	}

	FScenario SkyAttackOk{TEXT("Sky Attack stays legal under Gravity"), Gravity};
	SkyAttackOk.Player = User;
	SkyAttackOk.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
	SkyAttackOk.PlayerSpareMove = TEXT("Move.SkyAttack");
	SkyAttackOk.bReadPlayerNextTurn = true;
	Check(*this, Fixture.Catalog, SkyAttackOk, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Sky Attack stays legal under Gravity"),
			O.PlayerNextLegalMoves.Contains(MakeDefinitionId<FMoveId>(TEXT("Move.SkyAttack"))));
	});

	// Struggle is offered when the only move is GravityBanned.
	FScenario StruggleOnly{TEXT("Only GravityBanned move offers Struggle"), TEXT("Move.Splash")};
	StruggleOnly.Player = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
	StruggleOnly.Opponent = {TEXT("Species.Alakazam"), TEXT("Ability.InnerFocus"), 50, 200};
	StruggleOnly.OpponentMove = Gravity;
	StruggleOnly.bReadPlayerNextTurn = true;
	Check(*this, Fixture.Catalog, StruggleOnly, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Struggle offered when only move is GravityBlocked"),
			O.PlayerNextLegalMoves.Contains(FBattleBuiltInMoveDefinitions::GetStruggleMoveId()))
			&& T.TestTrue(TEXT("Splash marked GravityBlocked"),
				O.PlayerNextGravityBlockedMoves.Contains(MakeDefinitionId<FMoveId>(TEXT("Move.Splash"))));
	});

	// Same-turn slower GravityBanned move canceled in PreMove without spending PP.
	FScenario SameTurnCancel{TEXT("Same-turn slower GravityBanned move canceled without PP spend"), TEXT("Move.Splash")};
	SameTurnCancel.Player = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
	SameTurnCancel.Opponent = {TEXT("Species.Alakazam"), TEXT("Ability.InnerFocus"), 50, 200};
	SameTurnCancel.OpponentMove = Gravity;
	Check(*this, Fixture.Catalog, SameTurnCancel, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Action was canceled"), O.PlayerCanceledActions, 1)
			&& T.TestEqual(TEXT("No PP was spent"), O.PlayerMovePPSpent, 0);
	});

	// Fails if already active; expires at end of turn 5.
	FScenario Repeat{TEXT("Repeating Gravity fails"), Gravity};
	Repeat.Player = User;
	Repeat.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
	Repeat.Turns = 2;
	Check(*this, Fixture.Catalog, Repeat, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Second Gravity fails"), O.PlayerMoveFailures, 1);
	});

	FScenario Expiry4{TEXT("Gravity active through end of turn 4"), Gravity};
	Expiry4.Player = User;
	Expiry4.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
	Expiry4.PlayerTurnMoves = {Gravity, Harden};
	Expiry4.Turns = 4;
	Expiry4.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, Expiry4, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Gravity persists through end of turn 4"),
			O.FieldEffects.Contains(FBattleFieldSideConditionRules::GetGravityId()));
	});

	FScenario Expiry5 = Expiry4;
	Expiry5.Label = TEXT("Gravity expires at end of turn 5");
	Expiry5.Turns = 5;
	Check(*this, Fixture.Catalog, Expiry5, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Gravity expired at end of turn 5"),
			O.FieldEffects.Contains(FBattleFieldSideConditionRules::GetGravityId()));
	});
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
