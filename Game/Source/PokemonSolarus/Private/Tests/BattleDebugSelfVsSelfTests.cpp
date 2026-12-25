#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleDataTableRuntimeSource.h"
#include "Battle/BattleDebugNextBattleSelection.h"
#include "Battle/BattleDecision.h"
#include "Battle/BattleEngine.h"
#include "Battle/BattleRuntimeDataTableRows.h"
#include "Battle/BattleSnapshot.h"
#include "Engine/DataTable.h"
#include "Misc/AutomationTest.h"

namespace BattleDebugSelfVsSelfTestsPrivate
{
	const TCHAR* ScenarioPath =
		TEXT("/Game/Data/Battle/Initial/DT_BattleRuntimeScenario.DT_BattleRuntimeScenario");

	FBattleDebugNextBattleSelection Selection()
	{
		FBattleDebugNextBattleSelection Result;
		Result.OpponentControl = EBattleDebugOpponentControl::Player;
		FBattleDebugPokemonChoice Player;
		Player.SpeciesFormId = FName(TEXT("Species.Dugtrio"));
		Player.Level = 50;
		Player.AbilityId = FName(TEXT("Ability.ArenaTrap"));
		Player.MoveSlot1 = FName(TEXT("Move.Scratch"));
		Result.Player.Members.Add(Player);
		FBattleDebugPokemonChoice Opponent;
		Opponent.SpeciesFormId = FName(TEXT("Species.Bulbasaur"));
		Opponent.Level = 50;
		Opponent.AbilityId = FName(TEXT("Ability.Overgrow"));
		Opponent.MoveSlot1 = FName(TEXT("Move.Tackle"));
		Result.Opponent.Members.Add(Opponent);
		return Result;
	}

	bool TryCreateFirstFight(const FBattleDecisionRequest& Request,
		FBattleDecision& OutDecision)
	{
		if (Request.GetLegalMoveIds().IsEmpty()) return false;
		const FMoveId MoveId = Request.GetLegalMoveIds()[0];
		if (Request.GetAutomaticallyTargetedMoveIds().Contains(MoveId))
		{
			return FBattleDecision::TryCreateAutomaticallyTargetedFight(
				Request.GetStateVersion(), Request.GetDecisionOwnerTrainerId(),
				Request.GetActingBattlerId(), MoveId, OutDecision);
		}
		const FBattleMoveTargetOption* Target =
			Request.GetLegalMoveTargets().FindByPredicate(
				[MoveId](const FBattleMoveTargetOption& Option)
				{
					return Option.MoveId == MoveId;
				});
		return Target && FBattleDecision::TryCreateFight(
			Request.GetStateVersion(), Request.GetDecisionOwnerTrainerId(),
			Request.GetActingBattlerId(), MoveId, Target->ActiveSlotId, OutDecision);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleDebugSelfVsSelfDecisionsTest,
	"PokemonSolarus.Battle.DebugNextBattle.SelfVsSelfDecisions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBattleDebugSelfVsSelfDecisionsTest::RunTest(const FString&)
{
	using namespace BattleDebugSelfVsSelfTestsPrivate;
	UDataTable* Table = LoadObject<UDataTable>(nullptr, ScenarioPath);
	if (!TestNotNull(TEXT("The authored scenario loads"), Table)) return false;
	const FBattleRuntimeScenarioTableRow* Authored =
		Table->FindRow<FBattleRuntimeScenarioTableRow>(
			FName(TEXT("InitialBattle")), TEXT("SvS debug test"), false);
	if (!TestNotNull(TEXT("The authored scenario row exists"), Authored)) return false;
	FBattleRuntimeScenarioTableRow Scenario = *Authored;
	FString Error;
	const FBattleDebugNextBattleSelection Debug = Selection();
	if (!TestTrue(TEXT("SvS applies to a copy of the scenario"),
		BattleDebugNextBattleSelection::TryApplyToScenario(Debug, Scenario, Error)))
	{
		AddError(Error);
		return false;
	}
	const FBattleRuntimeTrainerTableEntry* Opponent =
		Scenario.Trainers.FindByPredicate(
			[](const FBattleRuntimeTrainerTableEntry& Trainer)
			{
				return Trainer.Side == FName(TEXT("Opponent"));
			});
	if (!TestNotNull(TEXT("The opponent trainer exists"), Opponent)) return false;
	TestEqual(TEXT("SvS opponent is human controlled"),
		Opponent->Controller, FName(TEXT("Human")));
	TestTrue(TEXT("SvS opponent has Bag choices"), !Opponent->Bag.IsEmpty());

	FBattleRuntimeBundle Bundle;
	const TSoftObjectPtr<UDataTable> ScenarioTable{FSoftObjectPath(ScenarioPath)};
	FBattleDataTableRuntimeSource Source(ScenarioTable, Debug);
	if (!TestTrue(TEXT("The SvS runtime starts"),
		Source.TryCreateInitialBattle(Bundle, Error)))
	{
		AddError(Error);
		return false;
	}
	FBattleRejection Rejection;
	if (!TestTrue(TEXT("The decision sequence begins"),
		Bundle.Engine->TryBeginActionDecisionSequence(Rejection))) return false;
	for (int32 SideIndex = 0; SideIndex < 2; ++SideIndex)
	{
		const TArray<FBattleDecisionRequest> Requests =
			Bundle.Engine->GetPendingDecisionRequests();
		if (!TestTrue(TEXT("A manual decision is pending"), !Requests.IsEmpty()))
		{
			return false;
		}
		const FBattleDecisionRequest& Request = Requests[0];
		TestTrue(TEXT("The expected trainer owns this choice"),
			SideIndex == 0
				? Request.GetDecisionOwnerTrainerId() == Bundle.LocalTrainerId
				: Request.GetDecisionOwnerTrainerId() != Bundle.LocalTrainerId);
		const FBattleSnapshot Observer = Bundle.Engine->GetSnapshotForObserver(
			Request.GetDecisionOwnerTrainerId());
		TestTrue(TEXT("The acting trainer sees its own move"),
			Observer.IsValid() && Observer.FindObservedBattler(
				Request.GetActingBattlerId()) != nullptr
			&& !Observer.FindObservedBattler(Request.GetActingBattlerId())->Moves.IsEmpty());
		FBattleDecision Decision;
		if (!TestTrue(TEXT("A legal manual Fight is constructed"),
			TryCreateFirstFight(Request, Decision))) return false;
		if (!TestTrue(TEXT("The manual Fight is accepted"),
			Bundle.Engine->SubmitDecision(Decision).WasAccepted())) return false;
	}
	TestEqual(TEXT("Both manual choices lock the turn"),
		Bundle.Engine->GetSnapshot().GetPhase(), EBattlePhase::Locked);
	TestTrue(TEXT("No opponent decision remains"),
		Bundle.Engine->GetPendingDecisionRequests().IsEmpty());

	FBattleDebugNextBattleSelection Switching = Selection();
	// Arena Trap would keep the grounded opponent from switching.
	Switching.Player.Members[0].AbilityId = FName(TEXT("Ability.SandVeil"));
	const FBattleDebugPokemonChoice ExtraPlayer = Switching.Player.Members[0];
	const FBattleDebugPokemonChoice ExtraOpponent = Switching.Opponent.Members[0];
	Switching.Player.Members.Add(ExtraPlayer);
	Switching.Opponent.Members.Add(ExtraOpponent);
	FBattleDataTableRuntimeSource SwitchSource(ScenarioTable, Switching);
	FBattleRuntimeBundle SwitchBundle;
	if (!TestTrue(TEXT("The two-party SvS runtime starts"),
		SwitchSource.TryCreateInitialBattle(SwitchBundle, Error)))
	{
		AddError(Error);
		return false;
	}
	if (!TestTrue(TEXT("The switching decision sequence begins"),
		SwitchBundle.Engine->TryBeginActionDecisionSequence(Rejection))) return false;
	for (int32 SideIndex = 0; SideIndex < 2; ++SideIndex)
	{
		const TArray<FBattleDecisionRequest> Requests =
			SwitchBundle.Engine->GetPendingDecisionRequests();
		if (!TestTrue(TEXT("The next trainer can switch"),
			!Requests.IsEmpty() && !Requests[0].GetLegalSwitchPartySlots().IsEmpty()))
		{
			return false;
		}
		const FBattleDecisionRequest& Request = Requests[0];
		FBattleDecision Decision;
		if (!TestTrue(TEXT("A manual switch is constructed"),
			FBattleDecision::TryCreateSwitch(
				Request.GetStateVersion(), Request.GetRequestKind(),
				Request.GetDecisionOwnerTrainerId(), Request.GetActingBattlerId(),
				Request.GetLegalSwitchPartySlots()[0], Request.GetActingSlotId(), Decision)))
		{
			return false;
		}
		if (!TestTrue(TEXT("A manual switch is accepted"),
			SwitchBundle.Engine->SubmitDecision(Decision).WasAccepted())) return false;
	}
	TestEqual(TEXT("Two manual switches lock the turn"),
		SwitchBundle.Engine->GetSnapshot().GetPhase(), EBattlePhase::Locked);
	return true;
}

#endif
