#if WITH_DEV_AUTOMATION_TESTS

// Ability Batch 8 MoveBehavior rows: Trace, Gen VII rules. The holder copies an opponent's Ability
// on entry, the copy acts like its own Ability, and leaving the field restores Trace. A holder with
// nothing to copy waits for a copyable Ability. The harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleAbility.h"
#include "Battle/BattleMajorStatus.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorTraceAbilityPrivate
{
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;

	inline const FSide Tracer = {TEXT("Species.Porygon"), TEXT("Ability.Trace"), 50, 100};
	inline const FSide SlowTracer = {TEXT("Species.Porygon"), TEXT("Ability.Trace"), 50, 50};
	const TCHAR* const Trace = TEXT("Ability.Trace");

	/** How often the player's Trace copied and published the given Ability. */
	int32 CountCopies(const FAbilityObservations& Abilities, const TCHAR* Ability)
	{
		return Abilities.CountReveals(PlayerBattler, Ability);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorTraceCopyTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.TraceCopy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorTraceCopyTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorTraceAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	FScenario Plain{TEXT("Trace copies Torrent"), TEXT("Move.Tackle")};
	Plain.Player = Tracer;
	Check(*this, Catalog, Plain, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Trace activates once"), O.Abilities.CountActivations(PlayerBattler, Trace), 1)
				&& T.TestEqual(TEXT("The opponent's Ability is revealed"),
					O.Abilities.CountReveals(OpponentBattler, TEXT("Ability.Torrent")), 1)
				&& T.TestEqual(TEXT("The holder's copy is revealed"), CountCopies(O.Abilities, TEXT("Ability.Torrent")), 1);
		});

	// The copied Ability enters too: both Attack stats drop.
	FScenario Intimidate{TEXT("Trace copies Intimidate"), TEXT("Move.Harden")};
	Intimidate.Player = Tracer;
	Intimidate.Opponent = {TEXT("Species.Gyarados"), TEXT("Ability.Intimidate"), 50, 50};
	Check(*this, Catalog, Intimidate, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("The opponent's Intimidate"), Stage(O.PlayerStages, EBattleStat::Attack), -1)
				&& T.TestEqual(TEXT("The copied Intimidate"), Stage(O.TargetStages, EBattleStat::Attack), -1);
		});

	// The copy works in move execution: a traced Water Absorb stops Water Gun; Download does not.
	for (const TCHAR* Ability : {Trace, TEXT("Ability.Download")})
	{
		const bool bTrace = FCString::Strcmp(Ability, Trace) == 0;
		FScenario Absorb{Ability, TEXT("Move.Harden"), TEXT("Move.WaterGun")};
		Absorb.Player = {TEXT("Species.Porygon"), Ability, 50, 100};
		Absorb.Opponent = {TEXT("Species.Lapras"), TEXT("Ability.WaterAbsorb"), 50, 50};
		Check(*this, Catalog, Absorb, [bTrace](FAutomationTestBase& T, const FOutcome& O)
			{ return T.TestEqual(TEXT("Water Gun damages Porygon"), O.PlayerHPAfter < O.PlayerHPBefore, !bTrace); });
	}

	// Two Trace holders have nothing to copy.
	FScenario Mirror{TEXT("Trace against Trace"), TEXT("Move.Tackle")};
	Mirror.Player = Tracer;
	Mirror.Opponent = SlowTracer;
	Check(*this, Catalog, Mirror, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("No activation"), O.Abilities.CountActivations(PlayerBattler, Trace)
					+ O.Abilities.CountActivations(OpponentBattler, Trace), 0)
				&& T.TestEqual(TEXT("Nothing is revealed"), O.Abilities.RevealedAbilities.Num(), 0);
		});

	TestFalse(TEXT("Trace cannot copy Trace"), FBattleAbilityRules::CanTraceCopy(FBattleAbilityRules::GetTraceId()));
	TestFalse(TEXT("Trace cannot copy an invalid Ability"), FBattleAbilityRules::CanTraceCopy(FAbilityId()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorTraceSwitchingTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.TraceSwitching",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorTraceSwitchingTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorTraceAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	// Leaving the field restores Trace, so the second entry copies again.
	FScenario Returns{TEXT("Trace after switching out and back"), TEXT("Move.Tackle")};
	Returns.Player = Tracer;
	Returns.bPlayerReserve = true;
	Returns.Turns = 3;
	Returns.PlayerSwitchTurn = 0;
	Returns.PlayerSwitchBackTurn = 1;
	Check(*this, Catalog, Returns, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Trace activates on both entries"), O.Abilities.CountActivations(PlayerBattler, Trace), 2)
				&& T.TestEqual(TEXT("Both entries copy Torrent"), CountCopies(O.Abilities, TEXT("Ability.Torrent")), 2);
		});

	FScenario FromBench{TEXT("Trace enters from the bench"), TEXT("Move.Tackle")};
	FromBench.bPlayerReserve = true;
	FromBench.PlayerReserve = Tracer;
	FromBench.PlayerSwitchTurn = 0;
	Check(*this, Catalog, FromBench, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("The reserve copies Torrent"),
				O.Abilities.CountReveals(PlayerReserveBattler, TEXT("Ability.Torrent")), 1);
		});

	// The waiting holder copies the Ability of the next opponent, and the copy cures its poison.
	FScenario Waits{TEXT("A waiting Trace copies the opponent Roar drags in"), TEXT("Move.Roar")};
	Waits.Player = Tracer;
	Waits.Opponent = SlowTracer;
	Waits.PlayerStatus = FBattleMajorStatusRules::GetPoisonId();
	Waits.bOpponentReserve = true;
	Waits.OpponentReserve = NormalType;
	Check(*this, Catalog, Waits, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Trace activates once"), O.Abilities.CountActivations(PlayerBattler, Trace), 1)
				&& T.TestEqual(TEXT("The holder copies Immunity"), CountCopies(O.Abilities, TEXT("Ability.Immunity")), 1)
				&& T.TestFalse(TEXT("Immunity cures the poison"), O.PlayerMajorStatus.IsValid());
		});

	FScenario Replaced = Waits;
	Replaced.Label = TEXT("A waiting Trace copies the replacement of a fainted opponent");
	Replaced.Move = TEXT("Move.Tackle");
	Replaced.PlayerStatus = FConditionId();
	Replaced.Opponent.CurrentHP = 1;
	Replaced.Turns = 2;
	Check(*this, Catalog, Replaced, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("The holder copies Immunity"), CountCopies(O.Abilities, TEXT("Ability.Immunity")), 1); });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorTraceDoubleTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.TraceDouble",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorTraceDoubleTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorTraceAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const auto CheckDraw = [this, &Catalog](const TCHAR* Label, const FSide& Right, const uint32 Draw, const TCHAR* Copied,
		const int32 Reveals = 1)
	{
		FSpreadScenario Scenario{Label, TEXT("Move.Discharge")};
		Scenario.User = Tracer;
		Scenario.OpponentRight = Right;
		Scenario.OtherDraws = {{TEXT("Rule.Ability.Trace"), Draw}};
		CheckSpread(*this, Catalog, Scenario, [Copied, Reveals](FAutomationTestBase& T, const FSpreadOutcome& O)
			{
				return T.TestEqual(TEXT("Trace activates once"), O.Abilities.CountActivations(PlayerBattler, Trace), 1)
					&& T.TestEqual(TEXT("The holder's copy"), CountCopies(O.Abilities, Copied), Reveals);
			});
	};
	CheckDraw(TEXT("The draw picks the left opponent"), NormalType, 0, TEXT("Ability.Torrent"));
	CheckDraw(TEXT("The draw picks the right opponent"), NormalType, 1, TEXT("Ability.Immunity"));
	// The right opponent's own Trace then copies the holder's Torrent, which reveals it again.
	CheckDraw(TEXT("Only the left opponent can be copied"), SlowTracer, 0, TEXT("Ability.Torrent"), 2);
	return true;
}

#endif
