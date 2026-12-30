#if WITH_DEV_AUTOMATION_TESTS

// Batch 29 MoveBehavior rows, Gen VII rules: Perish Song.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorPerishSongPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;

	const TCHAR* const PerishSong = TEXT("Move.PerishSong");
	const TCHAR* const Substitute = TEXT("Move.Substitute");
	const TCHAR* const Protect = TEXT("Move.Protect");
	const TCHAR* const Harden = TEXT("Move.Harden");

	inline const FSide NormalUser = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 100};
	inline const FSide SoundproofUser = {TEXT("Species.Electrode"), TEXT("Ability.Soundproof"), 50, 100};
	inline const FSide SoundproofTarget = {TEXT("Species.Electrode"), TEXT("Ability.Soundproof"), 50, 50};
	inline const FSide MagicGuardTarget = {TEXT("Species.Clefable"), TEXT("Ability.MagicGuard"), 50, 50};
	inline const FSide MoldBreakerUser = {TEXT("Species.Excadrill"), TEXT("Ability.MoldBreaker"), 50, 100};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorPerishSongTest,
	"PokemonSolarus.Battle.MoveBehavior.SleepAndCountdowns.PerishSong",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorPerishSongTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorPerishSongPrivate;
	(void)Parameters;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	// Still alive after 3 turns.
	FScenario After3{TEXT("Perish Song leaves both alive after 3 turns"), PerishSong, Harden};
	After3.Player = NormalUser;
	After3.PlayerTurnMoves = {PerishSong, Harden};
	After3.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	After3.Turns = 3;
	After3.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, After3, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Player alive"), O.PlayerHPAfter > 0)
			&& T.TestTrue(TEXT("Target alive"), O.TargetHPAfter > 0)
			&& T.TestTrue(TEXT("Player still has PerishSong"), O.PlayerVolatiles.Contains(FBattleVolatileRules::GetPerishSongId()))
			&& T.TestTrue(TEXT("Target still has PerishSong"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetPerishSongId()));
	});

	// Both last Pokemon faint simultaneously at EndTurn of turn 4 -> Defeat / SimultaneousFaint (player faster).
	FScenario BothFaintFastPlayer{TEXT("Perish Song simultaneous faint player faster"), PerishSong, Harden};
	BothFaintFastPlayer.Player = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 200};
	BothFaintFastPlayer.PlayerTurnMoves = {PerishSong, Harden};
	BothFaintFastPlayer.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	BothFaintFastPlayer.Turns = 4;
	BothFaintFastPlayer.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, BothFaintFastPlayer, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Player fainted"), O.PlayerHPAfter, 0)
			&& T.TestEqual(TEXT("Target fainted"), O.TargetHPAfter, 0)
			&& T.TestEqual(TEXT("Defeat"), O.BattleOutcome, EBattleOutcome::Defeat)
			&& T.TestEqual(TEXT("SimultaneousFaint"), O.OutcomeCause, EBattleOutcomeCause::SimultaneousFaint);
	});

	// Same when opponent is faster.
	FScenario BothFaintFastOpp{TEXT("Perish Song simultaneous faint opponent faster"), PerishSong, Harden};
	BothFaintFastOpp.Player = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
	BothFaintFastOpp.PlayerTurnMoves = {PerishSong, Harden};
	BothFaintFastOpp.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 200};
	BothFaintFastOpp.Turns = 4;
	BothFaintFastOpp.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, BothFaintFastOpp, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Player fainted"), O.PlayerHPAfter, 0)
			&& T.TestEqual(TEXT("Target fainted"), O.TargetHPAfter, 0)
			&& T.TestEqual(TEXT("Defeat"), O.BattleOutcome, EBattleOutcome::Defeat)
			&& T.TestEqual(TEXT("SimultaneousFaint"), O.OutcomeCause, EBattleOutcomeCause::SimultaneousFaint);
	});

	// Gen VII: Soundproof user is immune to its own Perish Song while opponent gets it.
	FScenario SelfSoundproof{TEXT("Gen VII Soundproof blocks own Perish Song"), PerishSong, Harden};
	SelfSoundproof.Player = SoundproofUser;
	SelfSoundproof.PlayerTurnMoves = {PerishSong, Harden};
	SelfSoundproof.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	Check(*this, Fixture.Catalog, SelfSoundproof, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Soundproof user immune"), O.PlayerVolatiles.Contains(FBattleVolatileRules::GetPerishSongId()))
			&& T.TestTrue(TEXT("Opponent got Perish Song"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetPerishSongId()));
	});

	// Soundproof opponent is immune while user still gets it.
	FScenario OppSoundproof{TEXT("Soundproof opponent immune to Perish Song"), PerishSong, Harden};
	OppSoundproof.Player = NormalUser;
	OppSoundproof.Opponent = SoundproofTarget;
	Check(*this, Fixture.Catalog, OppSoundproof, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("User got Perish Song"), O.PlayerVolatiles.Contains(FBattleVolatileRules::GetPerishSongId()))
			&& T.TestFalse(TEXT("Soundproof opponent immune"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetPerishSongId()));
	});

	// Mold Breaker bypasses opposing Soundproof.
	FScenario MoldBreaker{TEXT("Mold Breaker bypasses Soundproof on Perish Song"), PerishSong, Harden};
	MoldBreaker.Player = MoldBreakerUser;
	MoldBreaker.Opponent = SoundproofTarget;
	Check(*this, Fixture.Catalog, MoldBreaker, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Soundproof opponent got Perish Song"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetPerishSongId()));
	});

	// Repeat Perish Song fails when all active battlers already have it.
	FScenario RepeatFail{TEXT("Repeat Perish Song fails"), PerishSong, Harden};
	RepeatFail.Player = NormalUser;
	RepeatFail.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	RepeatFail.Turns = 2;
	Check(*this, Fixture.Catalog, RepeatFail, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Second Perish Song failed"), O.PlayerMoveFailures, 1);
	});

	// Bypasses Protect and Substitute.
	FScenario BypassSub{TEXT("Perish Song bypasses Substitute"), PerishSong, Substitute};
	BypassSub.Player = NormalUser;
	BypassSub.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 200};
	Check(*this, Fixture.Catalog, BypassSub, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Target got Perish Song behind Sub"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetPerishSongId()));
	});

	FScenario BypassProtect{TEXT("Perish Song bypasses Protect"), PerishSong, Protect};
	BypassProtect.Player = NormalUser;
	BypassProtect.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 200};
	Check(*this, Fixture.Catalog, BypassProtect, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Target got Perish Song through Protect"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetPerishSongId()));
	});

	// Switching out clears Perish Song; Magic Guard does NOT block it.
	FScenario MagicGuardAndSwitch{TEXT("Magic Guard still faints to Perish Song"), PerishSong, Harden};
	MagicGuardAndSwitch.Player = NormalUser;
	MagicGuardAndSwitch.bPlayerReserve = true;
	MagicGuardAndSwitch.PlayerTurnMoves = {PerishSong, Harden};
	MagicGuardAndSwitch.PlayerSwitchTurn = 1;
	MagicGuardAndSwitch.Opponent = MagicGuardTarget;
	MagicGuardAndSwitch.Turns = 4;
	MagicGuardAndSwitch.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, MagicGuardAndSwitch, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Magic Guard target fainted"), O.TargetHPAfter, 0)
			&& T.TestEqual(TEXT("Victory because player switched"), O.BattleOutcome, EBattleOutcome::Victory);
	});

	// Doubles: hits all 4 active battlers except Soundproof.
	FSpreadScenario Doubles{TEXT("Perish Song in Doubles skips Soundproof"), PerishSong};
	Doubles.User = NormalUser;
	Doubles.Ally = SoundproofUser;
	Doubles.Others = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	CheckSpread(*this, Fixture.Catalog, Doubles, [](FAutomationTestBase& T, const FSpreadOutcome& O)
	{
		return T.TestTrue(TEXT("User cursed"), O.Forms.Get(PlayerBattler).Volatiles.ContainsByPredicate(
				[](const FBattleConditionState& C) { return C.ConditionId == FBattleVolatileRules::GetPerishSongId(); }))
			&& T.TestFalse(TEXT("Soundproof ally immune"), O.Forms.Get(AllyBattler).Volatiles.ContainsByPredicate(
				[](const FBattleConditionState& C) { return C.ConditionId == FBattleVolatileRules::GetPerishSongId(); }))
			&& T.TestTrue(TEXT("Left opp affected"), O.Forms.Get(OpponentBattler).Volatiles.ContainsByPredicate(
				[](const FBattleConditionState& C) { return C.ConditionId == FBattleVolatileRules::GetPerishSongId(); }))
			&& T.TestTrue(TEXT("Right opp affected"), O.Forms.Get(OpponentRightBattler).Volatiles.ContainsByPredicate(
				[](const FBattleConditionState& C) { return C.ConditionId == FBattleVolatileRules::GetPerishSongId(); }));
	});

	return true;
}

#endif
