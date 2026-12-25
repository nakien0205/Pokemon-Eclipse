#if WITH_DEV_AUTOMATION_TESTS

// Batch 23a MoveBehavior rows, Gen VII rules: Magnitude's random power, one roll per use for every
// target. The harnesses are BattleMoveBehaviorPowerTestSupport and BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorPowerTestSupport.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorMagnitudePrivate
{
	using namespace BattleMoveBehaviorPowerPrivate;
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;

	const TCHAR* const Magnitude = TEXT("Move.Magnitude");
	const TCHAR* const RollPurpose = TEXT("Rule.MovePower.Magnitude");

	TFunction<void(FScenario&)> Rolls(const TArray<uint32>& Draws, const TCHAR* FasterOpponentMove = nullptr)
	{
		return [Draws, FasterOpponentMove](FScenario& S)
		{
			for (const uint32 Draw : Draws)
			{
				S.Dice.OtherDraws.Add({RollPurpose, Draw});
			}
			if (FasterOpponentMove != nullptr)
			{
				S.OpponentMove = FasterOpponentMove;
				S.Opponent.Speed = 200;
			}
		};
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorMagnitudePowerTest,
	"PokemonSolarus.Battle.MoveBehavior.Magnitude.Power",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorMagnitudePowerTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorMagnitudePrivate;
	struct FBand
	{
		const TCHAR* Label;
		uint32 First;
		uint32 Last;
		int32 Power;
	};
	const FBand Bands[] = {
		{TEXT("Magnitude 4"), 0, 4, 10}, {TEXT("Magnitude 5"), 5, 14, 30}, {TEXT("Magnitude 6"), 15, 34, 50},
		{TEXT("Magnitude 7"), 35, 64, 70}, {TEXT("Magnitude 8"), 65, 84, 90}, {TEXT("Magnitude 9"), 85, 94, 110},
		{TEXT("Magnitude 10"), 95, 99, 150}};
	TArray<FPowerCase> Cases;
	for (const FBand& Band : Bands)
	{
		Cases.Add({Band.Label, Magnitude, Band.Power, Rolls({Band.First})});
		Cases.Add({Band.Label, Magnitude, Band.Power, Rolls({Band.Last})});
	}
	Cases.Add({TEXT("underground target"), Magnitude, 140, Rolls({50}, TEXT("Move.Dig"))});
	Cases.Add({TEXT("Grassy Terrain"), Magnitude, 35, Rolls({50}, TEXT("Move.GrassyTerrain"))});
	// Protect stops the hit, not the roll: turn 2 gets the second draw.
	Cases.Add({TEXT("after a protected turn"), Magnitude, 150, [](FScenario& S)
		{
			Rolls({0, 99})(S);
			S.OpponentTurnMoves = {TEXT("Move.Protect"), TEXT("Move.SwordsDance")};
			S.Turns = 2;
		}});
	return CheckPowers(*this, Cases);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorMagnitudeTargetsTest,
	"PokemonSolarus.Battle.MoveBehavior.Magnitude.Targets",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorMagnitudeTargetsTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorMagnitudePrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	// The weakest roll comes first; a second roll would hit some target fifteen times harder.
	FSpreadScenario Spread{TEXT("One roll for three targets"), Magnitude};
	Spread.OtherDraws = {{RollPurpose, 0}, {RollPurpose, 99}};
	Check(*this, Catalog, [] { FScenario S{TEXT("Levitate"), Magnitude};
			S.Opponent = {TEXT("Species.Weezing"), TEXT("Ability.Levitate"), 50, 50};
			return S; }(), [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestTrue(TEXT("Not affected"), O.bImmune) && T.TestEqual(TEXT("HP lost"), O.TargetHPLost, 0); });
	return CheckSpread(*this, Catalog, Spread, [](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			bool bOK = true;
			for (const uint64 Battler : OtherBattlers)
			{
				bOK &= T.TestTrue(TEXT("Every target is hit"), O.For(Battler).DamageDealt > 0);
				bOK &= T.TestTrue(TEXT("Every target is hit weakly"), O.For(Battler).DamageDealt < 15);
			}
			return bOK;
		});
}

#endif
