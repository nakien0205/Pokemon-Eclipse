#if WITH_DEV_AUTOMATION_TESTS

// Batch 25 MoveBehavior rows, Gen VII rules: Teleport ends a wild battle under the rules of Run and
// fails against a trainer; Splash works without doing anything. The harnesses are
// BattleMoveBehaviorScenarioTestSupport and BattleMoveBehaviorPowerTestSupport.

#include "BattleAbilityBatch3TestSupport.h"
#include "BattleAtomicCheckpointTestHarness.h"
#include "BattleMoveBehaviorPowerTestSupport.h"
#include "../Battle/BattleEngineMoveEscape.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorTeleportPrivate
{
	using namespace BattleMoveBehaviorPowerPrivate;

	const TCHAR* const Teleport = TEXT("Move.Teleport");
	const TCHAR* const Splash = TEXT("Move.Splash");
	inline const FSide ArenaTrap = {TEXT("Species.Dugtrio"), TEXT("Ability.ArenaTrap"), 50, 50};
	inline const FSide RunAway = {TEXT("Species.Raticate"), TEXT("Ability.RunAway"), 50, 100};

	/** Plays one turn and compares how the battle stands after it. */
	void CheckEnding(FAutomationTestBase& Test, const FBattleDefinitionCatalog& Catalog, const FScenario& Scenario,
		const EBattleOutcome Outcome, const EBattleOutcomeCause Cause, const int32 PlayerFailures)
	{
		Check(Test, Catalog, Scenario, [&](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(*FString::Printf(TEXT("%s: outcome"), Scenario.Label), O.BattleOutcome, Outcome)
					&& T.TestEqual(*FString::Printf(TEXT("%s: cause"), Scenario.Label), O.OutcomeCause, Cause)
					&& T.TestEqual(*FString::Printf(TEXT("%s: failures"), Scenario.Label),
						O.PlayerMoveFailures, PlayerFailures);
			});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorTeleportPlayerTest,
	"PokemonSolarus.Battle.MoveBehavior.Teleport.Player",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorTeleportPlayerTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorTeleportPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	constexpr EBattleOutcomeCause Ordinary = EBattleOutcomeCause::Ordinary;
	constexpr EBattleOutcomeCause None = EBattleOutcomeCause::None;

	FScenario Wild{TEXT("a wild battle"), Teleport};
	Wild.Player = User;
	Wild.bWild = true;
	Check(*this, Fixture.Catalog, Wild, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("The battle ends as an escape"), O.BattleOutcome, EBattleOutcome::Escape)
				&& T.TestFalse(TEXT("The wild Pokemon no longer acts"), O.bTargetUsedMove)
				&& T.TestEqual(TEXT("The move costs 1 PP"), O.PlayerMovePPSpent, 1);
		});
	CheckEnding(*this, Fixture.Catalog, Wild, EBattleOutcome::Escape, Ordinary, 0);
	FScenario Slower = Wild;
	Slower.Label = TEXT("a slower user");
	Slower.Opponent.Speed = 300;
	CheckEnding(*this, Fixture.Catalog, Slower, EBattleOutcome::Escape, Ordinary, 0);
	FScenario Trainer = Wild;
	Trainer.Label = TEXT("a trainer battle");
	Trainer.bWild = false;
	CheckEnding(*this, Fixture.Catalog, Trainer, EBattleOutcome::InProgress, None, 1);
	FScenario Trapped = Wild;
	Trapped.Label = TEXT("trapped by Arena Trap");
	Trapped.Opponent = ArenaTrap;
	CheckEnding(*this, Fixture.Catalog, Trapped, EBattleOutcome::InProgress, None, 1);
	Trapped.Label = TEXT("Run Away under Arena Trap");
	Trapped.Player = RunAway;
	CheckEnding(*this, Fixture.Catalog, Trapped, EBattleOutcome::Escape, Ordinary, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorTeleportWildTest,
	"PokemonSolarus.Battle.MoveBehavior.Teleport.Wild",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorTeleportWildTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorTeleportPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	FScenario Flees{TEXT("a wild user"), TEXT("Move.Harden")};
	Flees.Player = User;
	Flees.OpponentMove = Teleport;
	Flees.bWild = true;
	CheckEnding(*this, Fixture.Catalog, Flees, EBattleOutcome::Escape, EBattleOutcomeCause::OpponentFled, 0);
	FScenario Trapped = Flees;
	Trapped.Label = TEXT("a trapped wild user");
	Trapped.Player = ArenaTrap;
	Trapped.Opponent = Bulky;
	CheckEnding(*this, Fixture.Catalog, Trapped, EBattleOutcome::InProgress, EBattleOutcomeCause::None, 0);
	FScenario Trainer = Flees;
	Trainer.Label = TEXT("a trainer's user");
	Trainer.bWild = false;
	CheckEnding(*this, Fixture.Catalog, Trainer, EBattleOutcome::InProgress, EBattleOutcomeCause::None, 0);

	// A second living wild Pokemon keeps the battle going; a fainted one does not.
	namespace Support = BattleAbilityBatch3TestSupport;
	Support::FScenario Single;
	Single.bWild = true;
	Single.Moves = {Support::MakeDamageMove(TEXT("Move.Teleport.Probe"), EPokemonType::Normal)};
	const TUniquePtr<FBattleEngine> Engine = Support::MakeEngine(Single);
	FBattleEngineState& State = FBattleC09BWildFlowEngineFixture::GetMutableState(*Engine);
	const FBattlerId Wild = Support::OpponentBattlerId();
	TestTrue(TEXT("The last wild Pokemon may leave"),
		BattleEngineMoveEscape::FindCause(State, Wild) == EBattleOutcomeCause::OpponentFled);
	FBattleBattlerState Second = *State.FindBattler(Wild);
	Second.BattlerId = MakeNumericId<FBattlerId>(99);
	State.Battlers.Add(Second);
	TestFalse(TEXT("One of two wild Pokemon may not leave"),
		BattleEngineMoveEscape::FindCause(State, Wild).IsSet());
	State.Battlers.Last().CurrentHP = 0;
	State.Battlers.Last().bFainted = true;
	TestTrue(TEXT("A fainted partner does not hold it"),
		BattleEngineMoveEscape::FindCause(State, Wild).IsSet());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorSplashTest,
	"PokemonSolarus.Battle.MoveBehavior.Splash",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorSplashTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorTeleportPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	FScenario Plain{TEXT("Splash"), Splash};
	Plain.Player = User;
	Check(*this, Fixture.Catalog, Plain, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("The move is used"), O.PlayerUsedMoveByTurn[0])
				&& T.TestEqual(TEXT("It does not fail"), O.PlayerMoveFailures, 0)
				&& T.TestEqual(TEXT("It hurts nobody"), O.TargetHPLost + O.PlayerHPBefore - O.PlayerHPAfter, 0)
				&& T.TestEqual(TEXT("It costs 1 PP"), O.PlayerMovePPSpent, 1);
		});
	const auto After = [](const TCHAR* First)
	{
		return [First](FScenario& S)
		{
			S.PlayerFirstTurnMove = First;
			S.Turns = 2;
		};
	};
	const TCHAR* const Tantrum = TEXT("Move.StompingTantrum");
	return CheckPowers(*this, {
		{TEXT("after Splash, which did not fail"), Tantrum, 75, After(Splash)},
		{TEXT("after Teleport failed against a trainer"), Tantrum, 150, After(Teleport)}});
}

#endif
