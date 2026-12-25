#if WITH_DEV_AUTOMATION_TESTS

// Batch 22b MoveBehavior rows, Gen VII rules: Aqua Ring and Ingrain heal 1/16 at the end of each
// turn, and Ingrain roots its user in place. The harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorResidualHealingPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	const TCHAR* const AquaRing = TEXT("Move.AquaRing");
	const TCHAR* const Ingrain = TEXT("Move.Ingrain");
	const TCHAR* const SwordsDance = TEXT("Move.SwordsDance");

	/** One turn of Move from a fraction of maximum HP, end-of-turn effects included. */
	FScenario MakeHealing(const TCHAR* Label, const TCHAR* Move, const int32 HPDivisor)
	{
		FScenario S{Label, Move};
		S.PlayerHPDivisor = HPDivisor;
		S.bResolveLastEndTurn = true;
		return S;
	}

	int32 Sixteenth(const FOutcome& O) { return FMath::Max(1, O.PlayerMaxHP / 16); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorAquaRingTest,
	"PokemonSolarus.Battle.MoveBehavior.ResidualHealing.AquaRing",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorAquaRingTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorResidualHealingPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const auto ExpectHealed = [](const int32 Times)
	{
		return [Times](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("HP healed"),
					O.PlayerHPAfter - O.PlayerMaxHP / 4, Times * Sixteenth(O));
			};
	};
	for (const TCHAR* Move : {AquaRing, Ingrain})
	{
		Check(*this, Catalog, MakeHealing(Move, Move, 4), ExpectHealed(1));
	}
	FScenario Control = MakeHealing(TEXT("Nothing heals without either move"), SwordsDance, 4);
	Check(*this, Catalog, Control, ExpectHealed(0));

	FScenario Tiny = MakeHealing(TEXT("At least 1 HP"), AquaRing, 0);
	Tiny.Player.Level = 1;
	Tiny.Player.CurrentHP = 1;
	Check(*this, Catalog, Tiny, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("A sixteenth rounds down to 0"), O.PlayerMaxHP < 16)
				&& T.TestEqual(TEXT("HP after"), O.PlayerHPAfter, 2);
		});
	Check(*this, Catalog, MakeHealing(TEXT("Full HP"), AquaRing, 0), [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("HP after"), O.PlayerHPAfter, O.PlayerMaxHP)
				&& T.TestTrue(TEXT("The ring is active"),
					O.PlayerVolatiles.Contains(FBattleVolatileRules::GetAquaRingId()));
		});

	for (const TCHAR* Move : {AquaRing, Ingrain})
	{
		FScenario Repeat = MakeHealing(TEXT("A second use fails"), Move, 4);
		Repeat.Turns = 2;
		Check(*this, Catalog, Repeat, [&ExpectHealed](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("Failures"), O.PlayerMoveFailures, 1) && ExpectHealed(2)(T, O);
			});
	}

	FScenario Both = MakeHealing(TEXT("Both effects heal"), AquaRing, 4);
	Both.PlayerSpareMove = Ingrain;
	Both.PlayerTurnMoves = {AquaRing, Ingrain};
	Both.Turns = 2;
	Check(*this, Catalog, Both, ExpectHealed(3));

	FScenario Switched = MakeHealing(TEXT("Switching out ends the ring"), AquaRing, 4);
	Switched.PlayerSpareMove = SwordsDance;
	Switched.PlayerTurnMoves = {AquaRing, AquaRing, AquaRing, SwordsDance};
	Switched.bPlayerReserve = true;
	Switched.PlayerSwitchTurn = 1;
	Switched.PlayerSwitchBackTurn = 2;
	Switched.Turns = 4;
	Check(*this, Catalog, Switched, ExpectHealed(1));

	// At a tenth of maximum HP, 1/8 damage knocks out a user that is not healed first.
	FScenario Poisoned = MakeHealing(TEXT("Healed before poison"), AquaRing, 10);
	Poisoned.PlayerStatus = FBattleMajorStatusRules::GetPoisonId();
	FScenario Seeded = MakeHealing(TEXT("Healed before Leech Seed"), AquaRing, 10);
	Seeded.OpponentMove = TEXT("Move.LeechSeed");
	for (FScenario& Damaged : TArray<FScenario>{Poisoned, Seeded})
	{
		Check(*this, Catalog, Damaged, [](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("HP after"), O.PlayerHPAfter,
					O.PlayerHPBefore + Sixteenth(O) - O.PlayerMaxHP / 8);
			});
		FScenario Unhealed = Damaged;
		Unhealed.Move = SwordsDance;
		Check(*this, Catalog, Unhealed, [](FAutomationTestBase& T, const FOutcome& O)
			{ return T.TestEqual(TEXT("The control faints"), O.PlayerHPAfter, 0); });
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorIngrainTest,
	"PokemonSolarus.Battle.MoveBehavior.ResidualHealing.Ingrain",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorIngrainTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorResidualHealingPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	// Voluntary switching: refused while rooted, except for a Ghost type.
	struct FSwitchCase
	{
		const TCHAR* Label;
		const TCHAR* Move;
		FSide Side;
		bool bMaySwitch;
	};
	const FSide Gengar = {TEXT("Species.Gengar"), TEXT("Ability.CursedBody"), 50, 100};
	const FSwitchCase SwitchCases[] = {
		{TEXT("Rooted"), Ingrain, FSide(), false},
		{TEXT("Not rooted"), SwordsDance, FSide(), true},
		{TEXT("Rooted Ghost type"), Ingrain, Gengar, true}};
	for (const FSwitchCase& Case : SwitchCases)
	{
		FScenario S{Case.Label, Case.Move};
		S.Player = Case.Side;
		S.bPlayerReserve = true;
		S.bReadPlayerNextTurn = true;
		Check(*this, Catalog, S, [&Case](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("Switch is offered"),
					O.PlayerNextLegalKinds.Contains(EBattleActionKind::Switch), Case.bMaySwitch);
			});
	}

	// Drags: no switch and no draw while rooted; Dragon Tail still deals its damage.
	for (const TCHAR* Drag : {TEXT("Move.Roar"), TEXT("Move.DragonTail")})
	{
		for (const bool bRooted : {true, false})
		{
			FScenario S{Drag, bRooted ? Ingrain : SwordsDance};
			S.OpponentMove = Drag;
			S.bPlayerReserve = true;
			const bool bDamages = FCString::Strcmp(Drag, TEXT("Move.DragonTail")) == 0;
			Check(*this, Catalog, S, [bRooted, bDamages](FAutomationTestBase& T, const FOutcome& O)
				{
					return T.TestEqual(TEXT("Switches"), O.SwitchEvents, bRooted ? 0 : 1)
						&& T.TestEqual(TEXT("Replacement draws"), O.ForcedSwitchDraws, bRooted ? 0 : 1)
						&& T.TestEqual(TEXT("The drag deals damage"),
							O.Forms.Get(PlayerBattler).CurrentHP < O.PlayerMaxHP, bDamages);
				});
		}
	}

	// Ground moves reach a rooted battler that would otherwise float.
	const FSide Floating[] = {
		{TEXT("Species.Tangela"), TEXT("Ability.Chlorophyll"), 50, 100, INDEX_NONE, TEXT("Item.AirBalloon")},
		{TEXT("Species.Weezing"), TEXT("Ability.Levitate"), 50, 100}};
	for (const FSide& Side : Floating)
	{
		for (const bool bRooted : {true, false})
		{
			FScenario S{Side.Species, bRooted ? Ingrain : SwordsDance};
			S.Player = Side;
			S.Opponent.Level = 30;
			S.OpponentMove = TEXT("Move.Earthquake");
			Check(*this, Catalog, S, [bRooted](FAutomationTestBase& T, const FOutcome& O)
				{ return T.TestEqual(TEXT("Earthquake hits"), O.PlayerHPAfter < O.PlayerMaxHP, bRooted); });
		}
	}
	return true;
}

#endif
