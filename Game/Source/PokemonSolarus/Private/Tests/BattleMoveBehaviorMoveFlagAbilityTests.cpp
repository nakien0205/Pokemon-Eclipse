#if WITH_DEV_AUTOMATION_TESTS

// Ability Batch 8 MoveBehavior rows: abilities that read a move flag, Gen VII rules. Soundproof
// makes its holder immune to Sound moves; Iron Fist gives the holder's Punch moves 1.2x power.
// The harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleMajorStatus.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorMoveFlagAbilityPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	inline const FSide Soundproof = {TEXT("Species.Electrode"), TEXT("Ability.Soundproof"), 50, 50};
	inline const FSide StaticHolder = {TEXT("Species.Electrode"), TEXT("Ability.Static"), 50, 50};
	inline const FSide MoldBreaker = {TEXT("Species.Excadrill"), TEXT("Ability.MoldBreaker"), 50, 100};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorSoundproofTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.Soundproof",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorSoundproofTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorMoveFlagAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const auto Affected = [](const FOutcome& O)
	{
		return O.TargetDamageDealt > 0 || O.TargetMajorStatus.IsValid() || O.bTargetConfused
			|| O.SwitchEvents > 0 || Stage(O.TargetStages, EBattleStat::Attack) != 0
			|| Stage(O.TargetStages, EBattleStat::Defense) != 0
			|| Stage(O.TargetStages, EBattleStat::SpecialDefense) != 0;
	};
	const auto CheckMove = [this, &Catalog, &Affected](const TCHAR* Move, const FSide& Player, const FSide& Opponent, const bool bImmune)
	{
		FScenario Scenario{Move, Move};
		Scenario.Player = Player;
		Scenario.Opponent = Opponent;
		Scenario.OpponentMove = TEXT("Move.Tackle");
		Scenario.bOpponentReserve = true;
		const FString Matchup = FString::Printf(TEXT("%s from %s into %s"), Move, Player.Ability, Opponent.Ability);
		Check(*this, Catalog, Scenario, [&Affected, &Matchup, bImmune](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(Matchup + TEXT(": immune"), O.bImmune, bImmune)
					&& T.TestEqual(Matchup + TEXT(": the move takes effect"), Affected(O), !bImmune)
					&& T.TestEqual(Matchup + TEXT(": Soundproof activations"),
						O.Abilities.CountActivations(OpponentBattler, TEXT("Ability.Soundproof")), bImmune ? 1 : 0);
			});
	};
	const FSide Charizard;
	for (const TCHAR* Move : {TEXT("Move.HyperVoice"), TEXT("Move.BugBuzz"), TEXT("Move.DisarmingVoice"), TEXT("Move.Growl"),
		TEXT("Move.Screech"), TEXT("Move.MetalSound"), TEXT("Move.Sing"), TEXT("Move.Supersonic"), TEXT("Move.Roar")})
	{
		CheckMove(Move, Charizard, Soundproof, true);
		CheckMove(Move, Charizard, StaticHolder, false);
		CheckMove(Move, MoldBreaker, Soundproof, false);
	}
	// Moves without the flag pass, including other moves that go through a Substitute.
	CheckMove(TEXT("Move.Tackle"), Charizard, Soundproof, false);
	CheckMove(TEXT("Move.Leer"), Charizard, Soundproof, false);
	CheckMove(TEXT("Move.Whirlwind"), Charizard, Soundproof, false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorIronFistTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.IronFist",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorIronFistTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorMoveFlagAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	/** Expected damage with Iron Fist, in percent of the same Hitmonchan with Keen Eye. */
	struct FRow
	{
		const TCHAR* Move;
		int32 MinimumPercent;
		int32 MaximumPercent;
	};
	const FRow Rows[] = {
		{TEXT("Move.MachPunch"), 112, 126},
		{TEXT("Move.FirePunch"), 112, 126},
		{TEXT("Move.ShadowPunch"), 112, 126},
		{TEXT("Move.Tackle"), 100, 100},
		{TEXT("Move.Earthquake"), 100, 100},
	};
	for (const FRow& Row : Rows)
	{
		int32 Damage[2] = {0, 0};
		const TCHAR* Abilities[2] = {TEXT("Ability.IronFist"), TEXT("Ability.KeenEye")};
		for (int32 Index = 0; Index < 2; ++Index)
		{
			FScenario Scenario{Row.Move, Row.Move};
			Scenario.Player = {TEXT("Species.Hitmonchan"), Abilities[Index], 50, 100};
			Scenario.Dice.Secondary = 99;
			Check(*this, Catalog, Scenario, [&Damage, Index](FAutomationTestBase& T, const FOutcome& O)
				{
					Damage[Index] = O.TargetDamageDealt;
					return T.TestTrue(TEXT("The move deals damage"), O.TargetDamageDealt > 0);
				});
		}
		if (!TestTrue(FString::Printf(TEXT("%s with Iron Fist"), Row.Move),
			Damage[0] * 100 >= Damage[1] * Row.MinimumPercent && Damage[0] * 100 <= Damage[1] * Row.MaximumPercent))
		{
			AddInfo(FString::Printf(TEXT("%d damage with Iron Fist, %d without"), Damage[0], Damage[1]));
		}
	}
	return true;
}

#endif
