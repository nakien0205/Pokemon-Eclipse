#if WITH_DEV_AUTOMATION_TESTS

// Batch 24b MoveBehavior rows, Gen VII rules: Counter and Mirror Coat return twice the HP that the
// last Physical or Special hit of an opponent took from the user this turn.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorReturnDamagePrivate
{
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;

	const TCHAR* const Counter = TEXT("Move.Counter");
	const TCHAR* const MirrorCoat = TEXT("Move.MirrorCoat");
	const TCHAR* const Tackle = TEXT("Move.Tackle");
	const TCHAR* const WaterGun = TEXT("Move.WaterGun");
	const TCHAR* const Harden = TEXT("Move.Harden");

	/** A sturdy user, faster than its target, so only the negative priority makes it act last. */
	FScenario MakeReturn(const TCHAR* Label, const TCHAR* Move, const TCHAR* TargetMove)
	{
		FScenario S{Label, Move, TargetMove};
		S.Player = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 100};
		return S;
	}

	int32 PlayerHPLost(const FOutcome& O)
	{
		return O.PlayerHPBefore - O.PlayerHPAfter;
	}

	bool ExpectDouble(FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("The user was hit"), PlayerHPLost(O) > 0)
			&& T.TestEqual(TEXT("It returns twice the damage"), O.TargetDamageDealt, 2 * PlayerHPLost(O))
			&& T.TestEqual(TEXT("It never fails"), O.PlayerMoveFailures, 0);
	}

	bool ExpectFailure(FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("No damage"), O.DamageEvents, 0)
			&& T.TestEqual(TEXT("It fails once"), O.PlayerMoveFailures, 1)
			&& T.TestEqual(TEXT("PP is spent"), O.PlayerMovePPSpent, 1);
	}

	/** A Double battle whose user, a Snorlax, acts last of all. */
	FSpreadScenario MakeDouble(const TCHAR* Label, const TArray<FSpreadAction>& Actions)
	{
		FSpreadScenario S{Label, Counter};
		S.User = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 200};
		S.Actions = Actions;
		return S;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorReturnDamageSingleTest,
	"PokemonSolarus.Battle.MoveBehavior.ReturnDamage.Single",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorReturnDamageSingleTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorReturnDamagePrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	Check(*this, Catalog, MakeReturn(TEXT("Counter after a Physical hit"), Counter, Tackle), ExpectDouble);
	Check(*this, Catalog, MakeReturn(TEXT("Mirror Coat after a Special hit"), MirrorCoat, WaterGun), ExpectDouble);
	Check(*this, Catalog, MakeReturn(TEXT("Counter after a Special hit"), Counter, WaterGun), ExpectFailure);
	Check(*this, Catalog, MakeReturn(TEXT("Mirror Coat after a Physical hit"), MirrorCoat, Tackle), ExpectFailure);
	Check(*this, Catalog, MakeReturn(TEXT("Counter without a hit"), Counter, Harden), ExpectFailure);
	FScenario Weak = MakeReturn(TEXT("Counter ignores effectiveness"), Counter, Tackle);
	Weak.Opponent = NormalType;
	Check(*this, Catalog, Weak, ExpectDouble);

	FScenario MultiHit = MakeReturn(TEXT("Counter after three hits"), Counter, TEXT("Move.FuryAttack"));
	MultiHit.Dice.MultiHit = 7;
	Check(*this, Catalog, MultiHit, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("The user was hit"), PlayerHPLost(O) > 0)
				&& T.TestEqual(TEXT("Only the last of three equal hits counts"),
					O.TargetDamageDealt * 3, 2 * PlayerHPLost(O));
		});
	Check(*this, Catalog, MakeReturn(TEXT("Counter after Seismic Toss"), Counter, TEXT("Move.SeismicToss")),
		[](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("Twice the user's level"), O.TargetDamageDealt, 100); });
	// Taunt leaves the target with nothing but Struggle.
	FScenario Struggle = MakeReturn(TEXT("Counter after Struggle"), Counter, Harden);
	Struggle.Turns = 2;
	Struggle.PlayerFirstTurnMove = TEXT("Move.Taunt");
	Struggle.OpponentTurnMoves = {Harden, TEXT("Move.BuiltIn.Struggle")};
	Check(*this, Catalog, Struggle, ExpectDouble);
	FScenario Shielded = MakeReturn(TEXT("Counter behind a Substitute"), Counter, Tackle);
	Shielded.Turns = 2;
	Shielded.PlayerFirstTurnMove = TEXT("Move.Substitute");
	Check(*this, Catalog, Shielded, ExpectFailure);
	FScenario Haunted = MakeReturn(TEXT("Counter against a Ghost"), Counter, TEXT("Move.SuckerPunch"));
	Haunted.Opponent = Ghost;
	Check(*this, Catalog, Haunted, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("The user was hit"), PlayerHPLost(O) > 0)
				&& T.TestTrue(TEXT("The Ghost is immune"), O.bImmune)
				&& T.TestEqual(TEXT("No damage"), O.DamageEvents, 0);
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorReturnDamageDoubleTest,
	"PokemonSolarus.Battle.MoveBehavior.ReturnDamage.Double",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorReturnDamageDoubleTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorReturnDamagePrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	CheckSpread(*this, Catalog, MakeDouble(TEXT("Right attacks last"),
			{{OpponentBattler, Tackle, 90}, {OpponentRightBattler, Tackle, 80}}),
		[](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return T.TestEqual(TEXT("Left is not hit"), O.OpponentLeft.DamageEvents, 0)
				&& T.TestEqual(TEXT("Right is hit"), O.OpponentRight.DamageEvents, 1);
		});
	CheckSpread(*this, Catalog, MakeDouble(TEXT("Left attacks last"),
			{{OpponentBattler, Tackle, 80}, {OpponentRightBattler, Tackle, 90}}),
		[](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return T.TestEqual(TEXT("Left is hit"), O.OpponentLeft.DamageEvents, 1)
				&& T.TestEqual(TEXT("Right is not hit"), O.OpponentRight.DamageEvents, 0);
		});
	CheckSpread(*this, Catalog, MakeDouble(TEXT("Follow Me draws it"),
			{{OpponentBattler, Tackle, 90}, {OpponentRightBattler, TEXT("Move.FollowMe"), 80}}),
		[](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return T.TestEqual(TEXT("The attacker is not hit"), O.OpponentLeft.DamageEvents, 0)
				&& T.TestEqual(TEXT("Follow Me's user is hit"), O.OpponentRight.DamageEvents, 1);
		});

	const auto ExpectNothing = [](FAutomationTestBase& T, const FSpreadOutcome& O)
	{
		return T.TestEqual(TEXT("It fails"), O.UserMoveFailures, 1)
			&& T.TestEqual(TEXT("Left is not hit"), O.OpponentLeft.DamageEvents, 0)
			&& T.TestEqual(TEXT("Right is not hit"), O.OpponentRight.DamageEvents, 0);
	};
	CheckSpread(*this, Catalog, MakeDouble(TEXT("Only the ally's Earthquake hit"),
		{{AllyBattler, TEXT("Move.Earthquake"), 90}}), ExpectNothing);
	FSpreadScenario Gone = MakeDouble(TEXT("The attacker fainted"),
		{{OpponentRightBattler, Tackle, 90}, {AllyBattler, Tackle, 80, EBattlePosition::Right}});
	Gone.OpponentRight = Gone.Others;
	Gone.OpponentRight->CurrentHP = 1;
	CheckSpread(*this, Catalog, Gone, ExpectNothing);
	return true;
}

#endif
