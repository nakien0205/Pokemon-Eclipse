#if WITH_DEV_AUTOMATION_TESTS

// Batch 24b MoveBehavior rows, Gen VII rules: a damaging move that hits the user before it acts
// stops Focus Punch, and no PP is spent.

#include "BattleMoveBehaviorPowerTestSupport.h"
#include "Battle/BattleMajorStatus.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorFocusPunchPrivate
{
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;

	const TCHAR* const FocusPunch = TEXT("Move.FocusPunch");
	const TCHAR* const Tackle = TEXT("Move.Tackle");

	FScenario MakePunch(const TCHAR* Label, const TCHAR* TargetMove, const int32 Turns = 1)
	{
		FScenario S{Label, FocusPunch, TargetMove};
		S.Player = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 100};
		S.Turns = Turns;
		return S;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorFocusPunchTest,
	"PokemonSolarus.Battle.MoveBehavior.UseRule.FocusPunch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorFocusPunchTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorFocusPunchPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const auto ExpectHit = [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("It hits"), O.DamageEvents, 1)
			&& T.TestEqual(TEXT("PP is spent"), O.PlayerMovePPSpent, 1)
			&& T.TestEqual(TEXT("Nothing is cancelled"), O.PlayerCanceledActions, 0);
	};
	Check(*this, Catalog, MakePunch(TEXT("Untouched"), TEXT("Move.Harden")), ExpectHit);
	Check(*this, Catalog, MakePunch(TEXT("After a status move"), TEXT("Move.Growl")), ExpectHit);
	Check(*this, Catalog, MakePunch(TEXT("After a hit"), Tackle), [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("The user was hit"), O.PlayerHPAfter < O.PlayerHPBefore)
				&& T.TestEqual(TEXT("No damage"), O.DamageEvents, 0)
				&& T.TestFalse(TEXT("The move is never used"), O.PlayerUsedMoveByTurn[0])
				&& T.TestEqual(TEXT("The action is cancelled once"), O.PlayerCanceledActions, 1)
				&& T.TestEqual(TEXT("PP is kept"), O.PlayerMovePPSpent, 0);
		});
	FScenario Poisoned = MakePunch(TEXT("Poison damage last turn"), TEXT("Move.Growl"), 2);
	Poisoned.PlayerStatus = FBattleMajorStatusRules::GetPoisonId();
	Poisoned.Player.Ability = TEXT("Ability.ThickFat");
	Check(*this, Catalog, Poisoned, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestTrue(TEXT("It hits on both turns"), O.DamageEventsByTurn == TArray<int32>({1, 1})); });
	FScenario Shielded = MakePunch(TEXT("Behind a Substitute"), Tackle, 2);
	Shielded.PlayerFirstTurnMove = TEXT("Move.Substitute");
	Check(*this, Catalog, Shielded, ExpectHit);

	FSpreadScenario Quake{TEXT("Hit by the ally's Earthquake"), FocusPunch};
	Quake.User = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 200};
	Quake.Actions = {{AllyBattler, TEXT("Move.Earthquake"), 90}};
	CheckSpread(*this, Catalog, Quake, [](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return T.TestEqual(TEXT("No damage"), O.OpponentLeft.DamageEvents, 0)
				&& T.TestEqual(TEXT("PP is kept"), O.UserMovePPSpent, 0);
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorFocusPunchPowerTest,
	"PokemonSolarus.Battle.MoveBehavior.UseRule.FocusPunchPower",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorFocusPunchPowerTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorPowerPrivate;
	return CheckPowers(*this, {
		{TEXT("Iron Fist"), TEXT("Move.FocusPunch"), 180, [](FScenario& S)
			{ S.Player = {TEXT("Species.Hitmonchan"), TEXT("Ability.IronFist"), 50, 100}; }},
		{TEXT("after a lost focus"), TEXT("Move.StompingTantrum"), 150, [](FScenario& S)
			{
				S.Turns = 2;
				S.PlayerFirstTurnMove = TEXT("Move.FocusPunch");
				S.OpponentTurnMoves = {TEXT("Move.Tackle"), TEXT("Move.SwordsDance")};
			}}});
}

#endif
