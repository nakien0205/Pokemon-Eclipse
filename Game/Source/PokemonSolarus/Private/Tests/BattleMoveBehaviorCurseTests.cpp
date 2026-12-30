#if WITH_DEV_AUTOMATION_TESTS

// Batch 29 MoveBehavior rows, Gen VII rules: Curse (non-Ghost and Ghost forms).

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorCursePrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	const TCHAR* const Curse = TEXT("Move.Curse");
	const TCHAR* const Protect = TEXT("Move.Protect");
	const TCHAR* const Substitute = TEXT("Move.Substitute");
	const TCHAR* const Harden = TEXT("Move.Harden");

	inline const FSide GhostUser = {TEXT("Species.Gengar"), TEXT("Ability.CursedBody"), 50, 100};
	inline const FSide NonGhostUser = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 100};
	inline const FSide MagicGuardTarget = {TEXT("Species.Clefable"), TEXT("Ability.MagicGuard"), 50, 50};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorCurseTest,
	"PokemonSolarus.Battle.MoveBehavior.SleepAndCountdowns.Curse",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorCurseTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorCursePrivate;
	(void)Parameters;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	// Non-Ghost user boosts Atk/Def and lowers Spe even through opponent Protect.
	FScenario NonGhost{TEXT("Non-Ghost Curse boosts user"), Curse, Protect};
	NonGhost.Player = NonGhostUser;
	NonGhost.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 200};
	Check(*this, Fixture.Catalog, NonGhost, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Attack +1"), Stage(O.PlayerStages, EBattleStat::Attack), 1)
			&& T.TestEqual(TEXT("Defense +1"), Stage(O.PlayerStages, EBattleStat::Defense), 1)
			&& T.TestEqual(TEXT("Speed -1"), Stage(O.PlayerStages, EBattleStat::Speed), -1)
			&& T.TestEqual(TEXT("Player HP unchanged"), O.PlayerHPAfter, O.PlayerMaxHP)
			&& T.TestFalse(TEXT("Target not cursed"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetCurseId()));
	});

	// Ghost user pays half max HP, goes through Protect, deals 1/4 max HP at EndTurn.
	FScenario GhostProtect{TEXT("Ghost Curse pierces Protect and deals residual"), Curse, Protect};
	GhostProtect.Player = GhostUser;
	GhostProtect.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 200};
	GhostProtect.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, GhostProtect, [](FAutomationTestBase& T, const FOutcome& O)
	{
		const int32 Cost = O.PlayerMaxHP / 2;
		const int32 Residual = O.TargetMaxHP / 4;
		return T.TestEqual(TEXT("Ghost paid half max HP"), O.PlayerHPBefore - O.PlayerHPAfter, Cost)
			&& T.TestTrue(TEXT("Target has Curse volatile"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetCurseId()))
			&& T.TestEqual(TEXT("Target lost 1/4 max HP"), O.TargetHPLost, Residual);
	});

	// Ghost Curse bypasses Substitute.
	FScenario GhostSub{TEXT("Ghost Curse bypasses Substitute"), Curse, Substitute};
	GhostSub.Player = GhostUser;
	GhostSub.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 200};
	GhostSub.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, GhostSub, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Target cursed behind Sub"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetCurseId()));
	});

	// Ghost Curse fails before paying HP if target is already cursed.
	FScenario RepeatCurse{TEXT("Repeat Ghost Curse fails without paying HP"), Curse, Harden};
	RepeatCurse.Player = GhostUser;
	RepeatCurse.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
	RepeatCurse.Turns = 2;
	Check(*this, Fixture.Catalog, RepeatCurse, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Repeat failed"), O.PlayerMoveFailures, 1)
			&& T.TestEqual(TEXT("Ghost only paid HP once"), O.PlayerHPBefore - O.PlayerHPAfter, O.PlayerMaxHP / 2);
	});

	// Ghost Curse persists after user switches out.
	FScenario UserSwitches{TEXT("Ghost Curse persists after user switches out"), Curse, Harden};
	UserSwitches.Player = GhostUser;
	UserSwitches.bPlayerReserve = true;
	UserSwitches.PlayerSwitchTurn = 1;
	UserSwitches.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
	UserSwitches.Turns = 2;
	UserSwitches.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, UserSwitches, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Target took 2 Curse ticks"), O.TargetHPLost, 2 * (O.TargetMaxHP / 4));
	});

	// Switching out clears Curse from target.
	FScenario TargetSwitches{TEXT("Target switch clears Curse"), Curse, Harden};
	TargetSwitches.Player = GhostUser;
	TargetSwitches.PlayerTurnMoves = {Curse, Harden};
	TargetSwitches.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
	TargetSwitches.bOpponentReserve = true;
	TargetSwitches.OpponentSwitchTurn = 1;
	TargetSwitches.Turns = 2;
	TargetSwitches.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, TargetSwitches, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Incoming reserve not cursed"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetCurseId()));
	});

	// Magic Guard prevents Curse residual damage.
	FScenario MagicGuard{TEXT("Magic Guard blocks Curse residual"), Curse, Harden};
	MagicGuard.Player = GhostUser;
	MagicGuard.Opponent = MagicGuardTarget;
	MagicGuard.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, MagicGuard, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Curse volatile still held"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetCurseId()))
			&& T.TestEqual(TEXT("No HP lost to Curse"), O.TargetHPLost, 0);
	});

	// The HP cost can trigger the user's Berry at once.
	FScenario CostBerry{TEXT("Sitrus Berry heals after the Ghost Curse cost"), Curse, Harden};
	CostBerry.Player = GhostUser;
	CostBerry.Player.CurrentHP = 100;
	CostBerry.Player.HeldItem = TEXT("Item.SitrusBerry");
	CostBerry.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
	Check(*this, Fixture.Catalog, CostBerry, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Berry eaten"), O.bPlayerHoldsItem)
			&& T.TestEqual(TEXT("Paid half, healed a quarter"),
				O.PlayerHPAfter, 100 - O.PlayerMaxHP / 2 + O.PlayerMaxHP / 4);
	});

	// Ghost user at low HP faints from paying Curse cost (Defeat if last Pokemon).
	FScenario SelfKO{TEXT("Ghost Curse HP cost faints last user"), Curse, Harden};
	SelfKO.Player = GhostUser;
	SelfKO.PlayerHPDivisor = 3;
	SelfKO.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
	Check(*this, Fixture.Catalog, SelfKO, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Ghost fainted"), O.PlayerHPAfter, 0)
			&& T.TestTrue(TEXT("Target still got cursed"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetCurseId()))
			&& T.TestEqual(TEXT("Defeat on self-KO"), O.BattleOutcome, EBattleOutcome::Defeat);
	});

	return true;
}

#endif
