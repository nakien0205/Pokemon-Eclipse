#if WITH_DEV_AUTOMATION_TESTS

// MoveBehavior scenarios for Psych Up, Power Swap, and Guard Swap.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorStageTransferTestsPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	FConditionId FocusEnergyId()
	{
		FConditionId Id;
		const bool bCreated = FConditionId::TryCreate(FName(TEXT("Condition.FocusEnergy")), Id);
		check(bCreated);
		return Id;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorPsychUpTest,
	"PokemonSolarus.Battle.MoveBehavior.StageTransfer.PsychUp",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorPsychUpTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorStageTransferTestsPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture))
	{
		return false;
	}

	// Copies all 7 stages (positive, negative, accuracy, evasion) and ignores Clear Body / Mist.
	FScenario CopyAll{TEXT("Psych Up copies all 7 stages"), TEXT("Move.PsychUp")};
	CopyAll.Player = {TEXT("Species.Tentacruel"), TEXT("Ability.ClearBody"), 50, 200};
	CopyAll.Opponent = {TEXT("Species.Primeape"), TEXT("Ability.Defiant"), 50, 50};
	CopyAll.PlayerStartStages = {{EBattleStat::Attack, 3}, {EBattleStat::Defense, 2}};
	CopyAll.OpponentStartStages = {
		{EBattleStat::Attack, -2}, {EBattleStat::Defense, 1},
		{EBattleStat::SpecialAttack, 4}, {EBattleStat::SpecialDefense, -3},
		{EBattleStat::Speed, 2}, {EBattleStat::Accuracy, -1}, {EBattleStat::Evasion, 3}};
	Check(*this, Fixture.Catalog, CopyAll, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("copied event emitted"), O.StageCopyEvents, 1)
			&& T.TestEqual(TEXT("no failure"), O.PlayerMoveFailures, 0)
			&& T.TestEqual(TEXT("Atk"), Stage(O.PlayerStages, EBattleStat::Attack), -2)
			&& T.TestEqual(TEXT("Def"), Stage(O.PlayerStages, EBattleStat::Defense), 1)
			&& T.TestEqual(TEXT("SpA"), Stage(O.PlayerStages, EBattleStat::SpecialAttack), 4)
			&& T.TestEqual(TEXT("SpD"), Stage(O.PlayerStages, EBattleStat::SpecialDefense), -3)
			&& T.TestEqual(TEXT("Spe"), Stage(O.PlayerStages, EBattleStat::Speed), 2)
			&& T.TestEqual(TEXT("Acc"), Stage(O.PlayerStages, EBattleStat::Accuracy), -1)
			&& T.TestEqual(TEXT("Eva"), Stage(O.PlayerStages, EBattleStat::Evasion), 3);
	});

	// Copies Focus Energy from target on turn 2, and removes it on turn 3? Here test gaining it.
	FScenario GainFocus{TEXT("Psych Up copies Focus Energy"), TEXT("Move.PsychUp"), TEXT("Move.FocusEnergy")};
	GainFocus.Player = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	GainFocus.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 200};
	Check(*this, Fixture.Catalog, GainFocus, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("target has Focus Energy"), O.TargetVolatiles.Contains(FocusEnergyId()))
			&& T.TestTrue(TEXT("user copied Focus Energy"), O.PlayerVolatiles.Contains(FocusEnergyId()));
	});

	// Removes user's Focus Energy when target lacks it.
	FScenario LoseFocus{TEXT("Psych Up clears Focus Energy when target lacks it"), TEXT("Move.PsychUp"), TEXT("Move.Harden")};
	LoseFocus.Player = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 100};
	LoseFocus.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	LoseFocus.Turns = 2;
	LoseFocus.PlayerFirstTurnMove = TEXT("Move.FocusEnergy");
	Check(*this, Fixture.Catalog, LoseFocus, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("target lacks Focus Energy"), O.TargetVolatiles.Contains(FocusEnergyId()))
			&& T.TestFalse(TEXT("user lost Focus Energy"), O.PlayerVolatiles.Contains(FocusEnergyId()))
			&& T.TestEqual(TEXT("Def copied"), Stage(O.PlayerStages, EBattleStat::Defense), 1);
	});

	// Bypasses Protect and Substitute, and succeeds on neutral stages.
	FScenario BypassProtect{TEXT("Psych Up bypasses Protect"), TEXT("Move.PsychUp"), TEXT("Move.Protect")};
	BypassProtect.Player = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	BypassProtect.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 200};
	BypassProtect.OpponentStartStages = {{EBattleStat::Attack, 2}};
	Check(*this, Fixture.Catalog, BypassProtect, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("copied through Protect"), Stage(O.PlayerStages, EBattleStat::Attack), 2);
	});

	FScenario BypassSub{TEXT("Psych Up bypasses Substitute"), TEXT("Move.PsychUp"), TEXT("Move.Substitute")};
	BypassSub.Player = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	BypassSub.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 200};
	BypassSub.OpponentStartStages = {{EBattleStat::Speed, 3}};
	Check(*this, Fixture.Catalog, BypassSub, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("copied through Substitute"), Stage(O.PlayerStages, EBattleStat::Speed), 3);
	});

	FScenario Neutral{TEXT("Psych Up succeeds on neutral stages"), TEXT("Move.PsychUp"), TEXT("Move.Mist")};
	Neutral.Player = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	Neutral.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 200};
	Check(*this, Fixture.Catalog, Neutral, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("emitted event"), O.StageCopyEvents, 1)
			&& T.TestEqual(TEXT("no failure"), O.PlayerMoveFailures, 0);
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorPowerAndGuardSwapTest,
	"PokemonSolarus.Battle.MoveBehavior.StageTransfer.PowerAndGuardSwap",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorPowerAndGuardSwapTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorStageTransferTestsPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture))
	{
		return false;
	}

	// Power Swap swaps only Atk/SpA, ignores Clear Body / Defiant / Competitive, leaves Def/SpD.
	FScenario PowerSwap{TEXT("Power Swap swaps Atk and SpA only"), TEXT("Move.PowerSwap"), TEXT("Move.Splash")};
	PowerSwap.Player = {TEXT("Species.Tentacruel"), TEXT("Ability.ClearBody"), 50, 200};
	PowerSwap.Opponent = {TEXT("Species.Primeape"), TEXT("Ability.Defiant"), 50, 50};
	PowerSwap.PlayerStartStages = {
		{EBattleStat::Attack, 3}, {EBattleStat::SpecialAttack, -1},
		{EBattleStat::Defense, 2}, {EBattleStat::SpecialDefense, 1}};
	PowerSwap.OpponentStartStages = {
		{EBattleStat::Attack, -2}, {EBattleStat::SpecialAttack, 4},
		{EBattleStat::Defense, -1}, {EBattleStat::SpecialDefense, -3}};
	Check(*this, Fixture.Catalog, PowerSwap, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("swap event"), O.StageSwapEvents, 1)
			&& T.TestEqual(TEXT("user Atk"), Stage(O.PlayerStages, EBattleStat::Attack), -2)
			&& T.TestEqual(TEXT("user SpA"), Stage(O.PlayerStages, EBattleStat::SpecialAttack), 4)
			&& T.TestEqual(TEXT("foe Atk"), Stage(O.TargetStages, EBattleStat::Attack), 3)
			&& T.TestEqual(TEXT("foe SpA"), Stage(O.TargetStages, EBattleStat::SpecialAttack), -1)
			&& T.TestEqual(TEXT("user Def untouched"), Stage(O.PlayerStages, EBattleStat::Defense), 2)
			&& T.TestEqual(TEXT("foe Def untouched"), Stage(O.TargetStages, EBattleStat::Defense), -1);
	});

	// Guard Swap swaps only Def/SpD, bypasses Substitute, ignores Competitive.
	FScenario GuardSwap{TEXT("Guard Swap swaps Def and SpD through Substitute"), TEXT("Move.GuardSwap"), TEXT("Move.Substitute")};
	GuardSwap.Player = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	GuardSwap.Opponent = {TEXT("Species.Jigglypuff"), TEXT("Ability.Competitive"), 50, 200};
	GuardSwap.PlayerStartStages = {
		{EBattleStat::Defense, 4}, {EBattleStat::SpecialDefense, -2}, {EBattleStat::Attack, 1}};
	GuardSwap.OpponentStartStages = {
		{EBattleStat::Defense, -1}, {EBattleStat::SpecialDefense, 3}, {EBattleStat::SpecialAttack, 0}};
	Check(*this, Fixture.Catalog, GuardSwap, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("swap event"), O.StageSwapEvents, 1)
			&& T.TestEqual(TEXT("user Def"), Stage(O.PlayerStages, EBattleStat::Defense), -1)
			&& T.TestEqual(TEXT("user SpD"), Stage(O.PlayerStages, EBattleStat::SpecialDefense), 3)
			&& T.TestEqual(TEXT("foe Def"), Stage(O.TargetStages, EBattleStat::Defense), 4)
			&& T.TestEqual(TEXT("foe SpD"), Stage(O.TargetStages, EBattleStat::SpecialDefense), -2)
			&& T.TestEqual(TEXT("Competitive did not trigger"), Stage(O.TargetStages, EBattleStat::SpecialAttack), 0)
			&& T.TestEqual(TEXT("user Atk untouched"), Stage(O.PlayerStages, EBattleStat::Attack), 1);
	});

	// Both are blocked by Protect.
	for (const TCHAR* MoveName : {TEXT("Move.PowerSwap"), TEXT("Move.GuardSwap")})
	{
		FScenario Blocked{MoveName, MoveName, TEXT("Move.Protect")};
		Blocked.Player = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
		Blocked.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 200};
		Blocked.PlayerStartStages = {{EBattleStat::Attack, 2}, {EBattleStat::Defense, 2}};
		Check(*this, Fixture.Catalog, Blocked, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("no swap through Protect"), O.StageSwapEvents, 0)
				&& T.TestEqual(TEXT("user Atk kept"), Stage(O.PlayerStages, EBattleStat::Attack), 2)
				&& T.TestEqual(TEXT("user Def kept"), Stage(O.PlayerStages, EBattleStat::Defense), 2);
		});
	}
	return true;
}

#endif
