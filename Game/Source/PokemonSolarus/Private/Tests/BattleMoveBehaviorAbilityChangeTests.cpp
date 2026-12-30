#if WITH_DEV_AUTOMATION_TESTS

// Batch 30 MoveBehavior rows, Gen VII rules: Worry Seed, Gastro Acid, and Role Play.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleAbility.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorAbilityChangePrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	const TCHAR* const WorrySeed = TEXT("Move.WorrySeed");
	const TCHAR* const GastroAcid = TEXT("Move.GastroAcid");
	const TCHAR* const RolePlay = TEXT("Move.RolePlay");
	const TCHAR* const Protect = TEXT("Move.Protect");
	const TCHAR* const Substitute = TEXT("Move.Substitute");
	const TCHAR* const Harden = TEXT("Move.Harden");
	const TCHAR* const Earthquake = TEXT("Move.Earthquake");
	const TCHAR* const RainDance = TEXT("Move.RainDance");

	inline const FSide Bulbasaur = {TEXT("Species.Bulbasaur"), TEXT("Ability.Overgrow"), 50, 100};
	inline const FSide Arbok = {TEXT("Species.Arbok"), TEXT("Ability.Intimidate"), 50, 100};
	inline const FSide Kadabra = {TEXT("Species.Kadabra"), TEXT("Ability.InnerFocus"), 50, 100};
	inline const FSide Blastoise = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	inline const FSide BlastoiseRain = {TEXT("Species.Blastoise"), TEXT("Ability.RainDish"), 50, 50};
	inline const FSide Weezing = {TEXT("Species.Weezing"), TEXT("Ability.Levitate"), 50, 50};
	inline const FSide Drowzee = {TEXT("Species.Drowzee"), TEXT("Ability.Insomnia"), 50, 50};
	inline const FSide Gyarados = {TEXT("Species.Gyarados"), TEXT("Ability.Intimidate"), 50, 50};
	inline const FSide Ditto = {TEXT("Species.Ditto"), TEXT("Ability.Imposter"), 50, 50};
	inline const FSide PorygonTrace = {TEXT("Species.Porygon"), TEXT("Ability.Trace"), 50, 50};
	inline const FSide PelipperDrizzle = {TEXT("Species.Pelipper"), TEXT("Ability.Drizzle"), 50, 50};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorAbilityChangesTest,
	"PokemonSolarus.Battle.MoveBehavior.TypesAndAbilities.AbilityChanges",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorAbilityChangesTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorAbilityChangePrivate;
	(void)Parameters;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	// Worry Seed: sets target Ability to Insomnia, wakes sleeping target, clears Nightmare, resets on switch.
	FScenario WorrySleep{TEXT("Worry Seed sets Insomnia and wakes sleeper"), WorrySeed, Harden};
	WorrySleep.Player = Bulbasaur;
	WorrySleep.Opponent = Blastoise;
	WorrySleep.OpponentStatus = FBattleMajorStatusRules::GetSleepId();
	Check(*this, Fixture.Catalog, WorrySleep, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("AbilityChanged emitted"), O.AbilityChangeEvents, 1)
			&& T.TestEqual(TEXT("Target has Insomnia"),
				O.Forms.Get(OpponentBattler).AbilityId, FBattleAbilityRules::GetInsomniaId())
			&& T.TestFalse(TEXT("Target woken from Sleep"), O.TargetMajorStatus.IsValid())
			&& T.TestEqual(TEXT("Ability revealed"),
				O.Abilities.CountReveals(OpponentBattler, TEXT("Ability.Insomnia")), 1);
	});

	FScenario WorryInsomnia{TEXT("Worry Seed fails on Insomnia"), WorrySeed, Harden};
	WorryInsomnia.Player = Bulbasaur;
	WorryInsomnia.Opponent = Drowzee;
	Check(*this, Fixture.Catalog, WorryInsomnia, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Failed"), O.PlayerMoveFailures, 1)
			&& T.TestEqual(TEXT("No AbilityChanged"), O.AbilityChangeEvents, 0);
	});

	FScenario WorryProtect{TEXT("Worry Seed blocked by Protect"), WorrySeed, Protect};
	WorryProtect.Player = Bulbasaur;
	WorryProtect.Opponent = Blastoise;
	Check(*this, Fixture.Catalog, WorryProtect, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Blocked"), O.AbilityChangeEvents, 0);
	});

	FScenario WorrySwitch{TEXT("Worry Seed resets on switch-out"), WorrySeed, Harden};
	WorrySwitch.Player = Bulbasaur;
	WorrySwitch.PlayerTurnMoves = {WorrySeed, Harden};
	WorrySwitch.Opponent = Blastoise;
	WorrySwitch.bOpponentReserve = true;
	WorrySwitch.OpponentSwitchTurn = 1;
	WorrySwitch.Turns = 2;
	Check(*this, Fixture.Catalog, WorrySwitch, [](FAutomationTestBase& T, const FOutcome& O)
	{
		FAbilityId Torrent;
		return T.TestTrue(TEXT("Torrent ID"), FAbilityId::TryCreate(FName(TEXT("Ability.Torrent")), Torrent))
			&& T.TestEqual(TEXT("Switched-out Blastoise restored to Torrent"),
				O.Forms.Get(OpponentBattler).AbilityId, Torrent);
	});

	// Worry Seed also clears Nightmare when waking a sleeping target.
	FScenario WorryNightmare{TEXT("Worry Seed wakes sleeper and clears Nightmare"), WorrySeed, Harden};
	WorryNightmare.Player = Bulbasaur;
	WorryNightmare.PlayerTurnMoves = {TEXT("Move.Nightmare"), WorrySeed};
	WorryNightmare.Opponent = Blastoise;
	WorryNightmare.OpponentStatus = FBattleMajorStatusRules::GetSleepId();
	WorryNightmare.Turns = 2;
	Check(*this, Fixture.Catalog, WorryNightmare, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Target woken"), O.TargetMajorStatus.IsValid())
			&& T.TestFalse(TEXT("Nightmare cleared"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetNightmareId()));
	});

	// Gastro Acid: suppresses Levitate (Earthquake hits), suppresses Rain Dish EndTurn heal, fails on repeat, resets on switch.
	FScenario GastroLevitate{TEXT("Gastro Acid suppresses Levitate so Earthquake hits"), GastroAcid, Harden};
	GastroLevitate.Player = Arbok;
	GastroLevitate.PlayerTurnMoves = {GastroAcid, Earthquake};
	GastroLevitate.Opponent = Weezing;
	GastroLevitate.Turns = 2;
	Check(*this, Fixture.Catalog, GastroLevitate, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("AbilitySuppressed emitted"), O.AbilitySuppressEvents, 1)
			&& T.TestTrue(TEXT("Suppressed flag set"), O.Forms.Get(OpponentBattler).bAbilitySuppressed)
			&& T.TestTrue(TEXT("Earthquake hit Levitate Weezing"), O.TargetHPLost > 0);
	});

	FScenario GastroRainDish{TEXT("Gastro Acid stops Rain Dish EndTurn heal"), GastroAcid, Harden};
	GastroRainDish.Player = Arbok;
	GastroRainDish.PlayerTurnMoves = {RainDance, GastroAcid};
	GastroRainDish.Opponent = BlastoiseRain;
	GastroRainDish.OpponentHPDivisor = 2;
	GastroRainDish.Turns = 2;
	GastroRainDish.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, GastroRainDish, [](FAutomationTestBase& T, const FOutcome& O)
	{
		// Only turn 1 healed (turn 2 was suppressed).
		const int32 OneTick = O.TargetMaxHP / 16;
		const int32 Expected = O.TargetMaxHP / 2 + OneTick;
		return T.TestTrue(TEXT("Suppressed flag set"), O.Forms.Get(OpponentBattler).bAbilitySuppressed)
			&& T.TestEqual(TEXT("Healed only before Gastro Acid"), O.TargetHPAfter, Expected);
	});

	FScenario GastroRepeat{TEXT("Repeat Gastro Acid fails"), GastroAcid, Harden};
	GastroRepeat.Player = Arbok;
	GastroRepeat.Opponent = Weezing;
	GastroRepeat.Turns = 2;
	Check(*this, Fixture.Catalog, GastroRepeat, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Second use failed"), O.PlayerMoveFailures, 1)
			&& T.TestEqual(TEXT("Suppressed once"), O.AbilitySuppressEvents, 1);
	});

	FScenario GastroSwitch{TEXT("Gastro Acid resets on switch-out"), GastroAcid, Harden};
	GastroSwitch.Player = Arbok;
	GastroSwitch.PlayerTurnMoves = {GastroAcid, Harden};
	GastroSwitch.Opponent = Weezing;
	GastroSwitch.bOpponentReserve = true;
	GastroSwitch.OpponentSwitchTurn = 1;
	GastroSwitch.Turns = 2;
	Check(*this, Fixture.Catalog, GastroSwitch, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Cleared on exit"), O.Forms.Get(OpponentBattler).bAbilitySuppressed);
	});

	// Gastro Acid suppresses Magic Guard so Toxic residual damage lands.
	FScenario GastroMagicGuard{TEXT("Gastro Acid suppresses Magic Guard"), GastroAcid, Harden};
	GastroMagicGuard.Player = Arbok;
	GastroMagicGuard.PlayerTurnMoves = {TEXT("Move.Toxic"), GastroAcid};
	GastroMagicGuard.Opponent = {TEXT("Species.Clefable"), TEXT("Ability.MagicGuard"), 50, 50};
	GastroMagicGuard.Turns = 2;
	GastroMagicGuard.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, GastroMagicGuard, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Suppressed"), O.Forms.Get(OpponentBattler).bAbilitySuppressed)
			&& T.TestTrue(TEXT("Toxic dealt indirect damage"), O.TargetHPLost > 0);
	});

	// Gastro Acid suppresses Unnerve so the player's held Sitrus Berry triggers right away.
	FScenario GastroUnnerve{TEXT("Gastro Acid suppresses Unnerve and triggers Berry"), GastroAcid, Harden};
	GastroUnnerve.Player = Arbok;
	GastroUnnerve.Player.HeldItem = TEXT("Item.SitrusBerry");
	GastroUnnerve.PlayerHPDivisor = 2;
	GastroUnnerve.Opponent = {TEXT("Species.Arbok"), TEXT("Ability.Unnerve"), 50, 50};
	Check(*this, Fixture.Catalog, GastroUnnerve, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Suppressed"), O.Forms.Get(OpponentBattler).bAbilitySuppressed)
			&& T.TestFalse(TEXT("Sitrus Berry consumed"), O.bPlayerHoldsItem)
			&& T.TestTrue(TEXT("Player healed above half HP"), O.PlayerHPAfter > O.PlayerHPBefore);
	});

	// Replacing Unnerve instead of suppressing it frees the Berry too.
	FScenario WorryUnnerve = GastroUnnerve;
	WorryUnnerve.Label = TEXT("Worry Seed replaces Unnerve and triggers Berry");
	WorryUnnerve.Move = WorrySeed;
	Check(*this, Fixture.Catalog, WorryUnnerve, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Unnerve replaced"),
				O.Forms.Get(OpponentBattler).AbilityId, FBattleAbilityRules::GetInsomniaId())
			&& T.TestFalse(TEXT("Sitrus Berry consumed"), O.bPlayerHoldsItem)
			&& T.TestTrue(TEXT("Player healed above half HP"), O.PlayerHPAfter > O.PlayerHPBefore);
	});

	FScenario RolePlayUnnerve{TEXT("An Unnerve holder's Role Play frees the opposing Berry"), RolePlay, Harden};
	RolePlayUnnerve.Player = {TEXT("Species.Persian"), TEXT("Ability.Unnerve"), 50, 100};
	RolePlayUnnerve.Opponent = Blastoise;
	RolePlayUnnerve.Opponent.HeldItem = TEXT("Item.SitrusBerry");
	RolePlayUnnerve.OpponentHPDivisor = 2;
	Check(*this, Fixture.Catalog, RolePlayUnnerve, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("AbilityChanged emitted"), O.AbilityChangeEvents, 1)
			&& T.TestEqual(TEXT("Sitrus Berry consumed"), O.TargetItem, FName());
	});

	// A battler that transformed on an earlier turn still reveals its new Ability.
	FScenario WorryTransformed{TEXT("Worry Seed reveals Insomnia on a transformed target"), WorrySeed, Harden};
	WorryTransformed.Player = Bulbasaur;
	WorryTransformed.PlayerTurnMoves = {Harden, WorrySeed};
	WorryTransformed.Opponent = {TEXT("Species.Ditto"), TEXT("Ability.Limber"), 50, 50};
	WorryTransformed.OpponentTurnMoves = {TEXT("Move.Transform"), Harden};
	WorryTransformed.Turns = 2;
	Check(*this, Fixture.Catalog, WorryTransformed, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Target is transformed"), O.Forms.Get(OpponentBattler).IsTransformed())
			&& T.TestEqual(TEXT("Target has Insomnia"),
				O.Forms.Get(OpponentBattler).AbilityId, FBattleAbilityRules::GetInsomniaId())
			&& T.TestEqual(TEXT("Insomnia revealed"),
				O.Abilities.CountReveals(OpponentBattler, TEXT("Ability.Insomnia")), 1);
	});

	// Role Play: copies Intimidate & fires entry effect, bypasses Protect/Sub, fails on same/Trace/Imposter, resets on exit.
	FScenario RolePlayIntim{TEXT("Role Play copies Intimidate and lowers opponent Attack"), RolePlay, Protect};
	RolePlayIntim.Player = Kadabra;
	RolePlayIntim.Opponent = Gyarados;
	Check(*this, Fixture.Catalog, RolePlayIntim, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("AbilityChanged emitted"), O.AbilityChangeEvents, 1)
			&& T.TestEqual(TEXT("User gained Intimidate"),
				O.Forms.Get(PlayerBattler).AbilityId, FBattleAbilityRules::GetIntimidateId())
			&& T.TestEqual(TEXT("Opponent Attack lowered"), Stage(O.TargetStages, EBattleStat::Attack), -1)
			&& T.TestEqual(TEXT("User Intimidate revealed"),
				O.Abilities.CountReveals(PlayerBattler, TEXT("Ability.Intimidate")), 1)
			&& T.TestEqual(TEXT("Target Intimidate revealed"),
				O.Abilities.CountReveals(OpponentBattler, TEXT("Ability.Intimidate")), 1);
	});

	FScenario RolePlaySame{TEXT("Role Play fails on identical ability"), RolePlay, Harden};
	RolePlaySame.Player = Kadabra;
	RolePlaySame.Opponent = {TEXT("Species.Drowzee"), TEXT("Ability.InnerFocus"), 50, 50};
	Check(*this, Fixture.Catalog, RolePlaySame, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Failed"), O.PlayerMoveFailures, 1)
			&& T.TestEqual(TEXT("No AbilityChanged"), O.AbilityChangeEvents, 0);
	});

	FScenario RolePlayTrace{TEXT("Role Play fails on Trace"), RolePlay, Harden};
	RolePlayTrace.Player = Kadabra;
	RolePlayTrace.Opponent = PorygonTrace;
	Check(*this, Fixture.Catalog, RolePlayTrace, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Failed on Trace"), O.PlayerMoveFailures, 1);
	});

	FScenario RolePlayImposter{TEXT("Role Play fails on Imposter"), RolePlay, RolePlay};
	RolePlayImposter.Player = Kadabra;
	RolePlayImposter.Opponent = Ditto;
	Check(*this, Fixture.Catalog, RolePlayImposter, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Failed on Imposter"), O.PlayerMoveFailures, 1);
	});

	FScenario RolePlaySub{TEXT("Role Play bypasses Substitute"), RolePlay, Substitute};
	RolePlaySub.Player = Kadabra;
	RolePlaySub.Opponent = PelipperDrizzle;
	RolePlaySub.Opponent.Speed = 200;
	Check(*this, Fixture.Catalog, RolePlaySub, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Copied Drizzle through Sub"),
			O.Forms.Get(PlayerBattler).AbilityId, FBattleAbilityRules::GetDrizzleId());
	});

	FScenario RolePlayReset{TEXT("Role Play resets on switch-out"), RolePlay, Harden};
	RolePlayReset.Player = Kadabra;
	RolePlayReset.PlayerTurnMoves = {RolePlay, Harden};
	RolePlayReset.bPlayerReserve = true;
	RolePlayReset.PlayerSwitchTurn = 1;
	RolePlayReset.Opponent = Gyarados;
	RolePlayReset.Turns = 2;
	Check(*this, Fixture.Catalog, RolePlayReset, [](FAutomationTestBase& T, const FOutcome& O)
	{
		FAbilityId InnerFocusId;
		return T.TestTrue(TEXT("InnerFocus ID"), FAbilityId::TryCreate(FName(TEXT("Ability.InnerFocus")), InnerFocusId))
			&& T.TestEqual(TEXT("Restored InnerFocus on switch-out"),
				O.Forms.Get(PlayerBattler).AbilityId, InnerFocusId);
	});

	// Role Play copying Limber cures Paralysis immediately.
	FScenario RolePlayLimber{TEXT("Role Play copying Limber cures Paralysis"), RolePlay, Harden};
	RolePlayLimber.Player = Kadabra;
	RolePlayLimber.PlayerStatus = FBattleMajorStatusRules::GetParalysisId();
	RolePlayLimber.Dice.OtherDraws.Add({TEXT("Rule.MajorStatus.Paralysis.ActionGate"), 3u});
	RolePlayLimber.Opponent = {TEXT("Species.Ditto"), TEXT("Ability.Limber"), 50, 50};
	Check(*this, Fixture.Catalog, RolePlayLimber, [](FAutomationTestBase& T, const FOutcome& O)
	{
		FAbilityId LimberId;
		return T.TestTrue(TEXT("Limber ID"), FAbilityId::TryCreate(FName(TEXT("Ability.Limber")), LimberId))
			&& T.TestEqual(TEXT("Copied Limber"), O.Forms.Get(PlayerBattler).AbilityId, LimberId)
			&& T.TestFalse(TEXT("Paralysis cured"), O.PlayerMajorStatus.IsValid());
	});

	// Role Play copying Own Tempo cures confusion immediately.
	FScenario RolePlayOwnTempo{TEXT("Role Play copying Own Tempo cures confusion"), RolePlay, Harden};
	RolePlayOwnTempo.Player = Kadabra;
	RolePlayOwnTempo.PlayerTurnMoves = {Harden, RolePlay};
	RolePlayOwnTempo.Opponent = {TEXT("Species.Slowbro"), TEXT("Ability.OwnTempo"), 50, 200};
	RolePlayOwnTempo.OpponentTurnMoves = {TEXT("Move.ConfuseRay"), Harden};
	RolePlayOwnTempo.Dice.OtherDraws = {
		{TEXT("Rule.Volatile.Confusion.Duration"), Maximum},
		{TEXT("Rule.Volatile.Confusion.ActionGate"), Maximum}};
	RolePlayOwnTempo.Turns = 2;
	Check(*this, Fixture.Catalog, RolePlayOwnTempo, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Copied Own Tempo"),
				O.Forms.Get(PlayerBattler).AbilityId, FBattleAbilityRules::GetOwnTempoId())
			&& T.TestEqual(TEXT("Own Tempo activated for the user"),
				O.Abilities.CountActivations(PlayerBattler, TEXT("Ability.OwnTempo")), 1)
			&& T.TestFalse(TEXT("Confusion cured"), O.bPlayerConfused);
	});

	// Role Play while user is Gastro-Acid-suppressed copies the Ability without firing its entry effect.
	FScenario RolePlaySuppressed{TEXT("Role Play while suppressed does not fire Intimidate"), RolePlay, GastroAcid};
	RolePlaySuppressed.Player = Kadabra;
	RolePlaySuppressed.PlayerTurnMoves = {Harden, RolePlay};
	RolePlaySuppressed.Opponent = Gyarados;
	RolePlaySuppressed.Opponent.Speed = 120;
	RolePlaySuppressed.OpponentTurnMoves = {GastroAcid, Harden};
	RolePlaySuppressed.Turns = 2;
	Check(*this, Fixture.Catalog, RolePlaySuppressed, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("User stays suppressed"), O.Forms.Get(PlayerBattler).bAbilitySuppressed)
			&& T.TestEqual(TEXT("User copied Intimidate"),
				O.Forms.Get(PlayerBattler).AbilityId, FBattleAbilityRules::GetIntimidateId())
			&& T.TestEqual(TEXT("Intimidate did not trigger"), Stage(O.TargetStages, EBattleStat::Attack), 0);
	});

	return true;
}

#endif
