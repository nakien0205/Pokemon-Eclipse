#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleDataTableRuntimeSource.h"
#include "Battle/BattleEvent.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "UI/BattleGameMode.h"

class FBattlePokemonSwitchRuntimeFlowTestFixture
{
public:
	static bool SwapPresentationOrder(
		ABattleGameMode& GameMode,
		const TArray<FBattlerId>& InitialOrder,
		const FBattlerId Outgoing,
		const FBattlerId Incoming,
		TArray<FBattlerId>& OutOrder,
		FString& OutError)
	{
		GameMode.PlayerBattleDisplayOrder = InitialOrder;
		const bool bResult = GameMode.TryApplyPlayerBattleDisplaySwap(
			Outgoing, Incoming, OutError);
		OutOrder = GameMode.PlayerBattleDisplayOrder;
		return bResult;
	}
};

namespace BattlePokemonSwitchRuntimeFlowTests
{
	bool TryFindMoveDecision(
		const FBattleDecisionRequest& Request,
		const FName MoveName,
		FBattleDecision& OutDecision)
	{
		const FMoveId* Move = Request.GetLegalMoveIds().FindByPredicate(
			[MoveName](const FMoveId Candidate)
			{
				return Candidate.GetDefinitionId().GetName() == MoveName;
			});
		if (Move == nullptr)
		{
			return false;
		}
		if (Request.GetAutomaticallyTargetedMoveIds().Contains(*Move))
		{
			return FBattleDecision::TryCreateAutomaticallyTargetedFight(
				Request.GetStateVersion(), Request.GetDecisionOwnerTrainerId(),
				Request.GetActingBattlerId(), *Move, OutDecision);
		}
		const FBattleMoveTargetOption* Target = Request.GetLegalMoveTargets().FindByPredicate(
			[Move](const FBattleMoveTargetOption& Option)
			{
				return Option.MoveId == *Move;
			});
		return Target != nullptr && FBattleDecision::TryCreateFight(
			Request.GetStateVersion(), Request.GetDecisionOwnerTrainerId(),
			Request.GetActingBattlerId(), *Move, Target->ActiveSlotId, OutDecision);
	}

	bool ResolveCurrentFight(FBattleEngine& Engine)
	{
		const FBattleResolution Start = Engine.BeginNextLockedAction();
		const TOptional<FBattleLockedAction> Action = Engine.GetCurrentLockedAction();
		if (!Start.WasAccepted())
		{
			return false;
		}
		if (!Action.IsSet())
		{
			return true;
		}
		if (Action->Decision.GetActionKind() != EBattleActionKind::Fight
			|| !Engine.CommitCurrentMoveAfterPreMoveGates().WasAccepted())
		{
			return false;
		}
		if (!Engine.GetCurrentLockedAction().IsSet())
		{
			return true;
		}
		if (!Engine.ResolveCurrentMoveTargets().WasAccepted())
		{
			return false;
		}
		return !Engine.GetCurrentLockedAction().IsSet()
			|| Engine.ExecuteCurrentMoveEffects().WasAccepted();
	}

	bool ResolveFightTurn(FBattleEngine& Engine)
	{
		while (Engine.GetSnapshot().GetPhase() == EBattlePhase::Locked
			|| Engine.GetSnapshot().GetPhase() == EBattlePhase::Resolving)
		{
			if (!ResolveCurrentFight(Engine))
			{
				return false;
			}
		}
		return Engine.GetSnapshot().GetPhase() != EBattlePhase::EndOfTurn
			|| Engine.ResolveEndTurn().WasAccepted();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattlePokemonSwitchRuntimeFlowTest,
	"PokemonSolarus.Battle.Step4.PokemonSwitch.RuntimeFlow.VoluntaryAndFixedReplacementOrder",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattlePokemonSwitchRuntimeFlowTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattlePokemonSwitchRuntimeFlowTests;
	FBattleRuntimeBundle Bundle;
	FBattleSelectionError SourceError;
	FBattleDataTableRuntimeSource Source{TSoftObjectPtr<UDataTable>(
		FSoftObjectPath(TEXT("/Game/Data/Battle/Initial/DT_BattleRuntimeScenario.DT_BattleRuntimeScenario")))};
	if (!TestTrue(TEXT("The Step 4 runtime loads"),
		Source.TryCreateInitialBattle(Bundle, SourceError)))
	{
		AddError(SourceError.Diagnostic);
		return false;
	}
	FBattleRejection Rejection;
	if (!TestTrue(TEXT("The Trainer battle begins selection"),
		Bundle.Engine->TryBeginActionDecisionSequence(Rejection)))
	{
		return false;
	}
	const TArray<FBattleDecisionRequest> Requests =
		Bundle.Engine->GetPendingDecisionRequests();
	FPartySlotId BlastoiseSlot;
	check(FPartySlotId::TryCreate(2, BlastoiseSlot));
	FBattleDecision SwitchDecision;
	if (!TestTrue(TEXT("The exact request allows switching to Blastoise"),
		Requests.Num() == 1
		&& FBattleDecision::TryCreateSwitch(
			Requests[0].GetStateVersion(), Requests[0].GetRequestKind(),
			Requests[0].GetDecisionOwnerTrainerId(), Requests[0].GetActingBattlerId(),
			BlastoiseSlot, Requests[0].GetActingSlotId(), SwitchDecision)
		&& Requests[0].Allows(SwitchDecision, Rejection)
		&& Bundle.Engine->SubmitDecision(SwitchDecision).WasAccepted()
		&& Bundle.Engine->RunSingleOpponentStrategicPolicy().WasAccepted()))
	{
		return false;
	}
	TestTrue(TEXT("Voluntary Switch is locked before Jack's Fight"),
		Bundle.Engine->BeginNextLockedAction().WasAccepted()
		&& Bundle.Engine->GetCurrentLockedAction().IsSet()
		&& Bundle.Engine->GetCurrentLockedAction()->Decision.GetActionKind()
			== EBattleActionKind::Switch);
	const FBattleResolution SwitchResolution = Bundle.Engine->ExecuteCurrentSwitch();
	FBattlerId Charizard;
	FBattlerId Blastoise;
	FBattlerId Venusaur;
	check(FBattlerId::TryCreate(11, Charizard));
	check(FBattlerId::TryCreate(13, Blastoise));
	check(FBattlerId::TryCreate(12, Venusaur));
	TestTrue(TEXT("The atomic switch publishes its transition"),
		SwitchResolution.WasAccepted()
		&& SwitchResolution.GetEvents().ContainsByPredicate(
			[Blastoise](const FBattleEvent& Event)
			{
				return Event.GetType() == EBattleEventType::Switched
					&& Event.GetTargets().ContainsByPredicate(
						[Blastoise](const FBattleEventTarget& Target)
						{
							return Target.BattlerId == Blastoise;
						});
			}));
	const FBattleSnapshot SwitchedSnapshot = Bundle.Engine->GetSnapshot();
	TestEqual(TEXT("Blastoise keeps canonical party slot three"),
		SwitchedSnapshot.FindObservedBattler(Blastoise)->PartySlotId.GetIndex(), 2);

	TArray<FBattlerId> Reordered;
	FString SwapError;
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("A test world is created for GameMode presentation order"),
		WorldWrapper.CreateTestWorld(EWorldType::Game));
	ABattleGameMode* GameMode = WorldWrapper.GetTestWorld()
		? WorldWrapper.GetTestWorld()->SpawnActor<ABattleGameMode>() : nullptr;
	TestTrue(TEXT("Only presentation order swaps"),
		GameMode && FBattlePokemonSwitchRuntimeFlowTestFixture::SwapPresentationOrder(
			*GameMode, {Charizard, Venusaur, Blastoise},
			Charizard, Blastoise, Reordered, SwapError));
	TestEqual(TEXT("Blastoise becomes visual slot one"), Reordered[0], Blastoise);
	TestEqual(TEXT("Charizard moves to visual slot three"), Reordered[2], Charizard);

	if (!TestTrue(TEXT("Jack's already locked real Fight completes"),
		ResolveCurrentFight(*Bundle.Engine)))
	{
		return false;
	}
	if (Bundle.Engine->GetSnapshot().GetPhase() == EBattlePhase::EndOfTurn)
	{
		TestTrue(TEXT("The switched turn reaches the next selection"),
			Bundle.Engine->ResolveEndTurn().WasAccepted());
	}
	if (Bundle.Engine->GetSnapshot().GetPhase() == EBattlePhase::Selecting)
	{
		const TArray<FBattleDecisionRequest> ReturnRequests =
			Bundle.Engine->GetPendingDecisionRequests();
		FPartySlotId CharizardSlot;
		check(FPartySlotId::TryCreate(0, CharizardSlot));
		FBattleDecision ReturnSwitch;
		if (!TestTrue(TEXT("Charizard can return before the fainting proof"),
			ReturnRequests.Num() == 1
			&& FBattleDecision::TryCreateSwitch(
				ReturnRequests[0].GetStateVersion(), ReturnRequests[0].GetRequestKind(),
				ReturnRequests[0].GetDecisionOwnerTrainerId(),
				ReturnRequests[0].GetActingBattlerId(), CharizardSlot,
				ReturnRequests[0].GetActingSlotId(), ReturnSwitch)
			&& Bundle.Engine->SubmitDecision(ReturnSwitch).WasAccepted()
			&& Bundle.Engine->RunSingleOpponentStrategicPolicy().WasAccepted()
			&& Bundle.Engine->BeginNextLockedAction().WasAccepted()
			&& Bundle.Engine->ExecuteCurrentSwitch().WasAccepted()
			&& ResolveCurrentFight(*Bundle.Engine)))
		{
			return false;
		}
		if (Bundle.Engine->GetSnapshot().GetPhase() == EBattlePhase::EndOfTurn)
		{
			TestTrue(TEXT("The return turn reaches selection"),
				Bundle.Engine->ResolveEndTurn().WasAccepted());
		}
	}

	for (int32 Turn = 0;
		Turn < 20 && Bundle.Engine->GetSnapshot().GetPhase() != EBattlePhase::MandatoryReplacement;
		++Turn)
	{
		if (Bundle.Engine->GetSnapshot().GetPhase() != EBattlePhase::Selecting)
		{
			break;
		}
		const TArray<FBattleDecisionRequest> TurnRequests =
			Bundle.Engine->GetPendingDecisionRequests();
		FBattleDecision Attack;
		if (TurnRequests.Num() != 1
			|| !TryFindMoveDecision(TurnRequests[0], FName(TEXT("Move.Flamethrower")), Attack)
			|| !Bundle.Engine->SubmitDecision(Attack).WasAccepted()
			|| !Bundle.Engine->RunSingleOpponentStrategicPolicy().WasAccepted()
			|| !ResolveFightTurn(*Bundle.Engine))
		{
			AddError(TEXT("The deterministic damage loop failed before replacement."));
			return false;
		}
	}
	if (!TestEqual(TEXT("Venusaur fainting requests Jack's replacement"),
		Bundle.Engine->GetSnapshot().GetPhase(), EBattlePhase::MandatoryReplacement))
	{
		return false;
	}
	const TArray<FBattleDecisionRequest> ReplacementRequests =
		Bundle.Engine->GetPendingDecisionRequests();
	const FBattleSnapshot LocalReplacementSnapshot =
		Bundle.Engine->GetSnapshotForObserver(Bundle.LocalTrainerId);
	TestTrue(TEXT("Jack's replacement remains hidden from the valid player snapshot"),
		LocalReplacementSnapshot.IsValid()
		&& LocalReplacementSnapshot.IsObserverFiltered()
		&& LocalReplacementSnapshot.GetPhase() == EBattlePhase::MandatoryReplacement
		&& LocalReplacementSnapshot.GetPendingDecisionRequests().IsEmpty());
	FPartySlotId GyaradosSlot;
	check(FPartySlotId::TryCreate(1, GyaradosSlot));
	TestTrue(TEXT("Jack's first legal canonical replacement is Gyarados"),
		ReplacementRequests.Num() == 1
		&& ReplacementRequests[0].GetDecisionOwnerTrainerId() != Bundle.LocalTrainerId
		&& !ReplacementRequests[0].GetLegalSwitchPartySlots().IsEmpty()
		&& ReplacementRequests[0].GetLegalSwitchPartySlots()[0] == GyaradosSlot);
	FBattleDecision Replacement;
	TestTrue(TEXT("The fixed first-slot replacement is accepted"),
		ReplacementRequests.Num() == 1
		&& FBattleDecision::TryCreateReplacement(
			ReplacementRequests[0].GetStateVersion(),
			ReplacementRequests[0].GetDecisionOwnerTrainerId(),
			GyaradosSlot, ReplacementRequests[0].GetActingSlotId(), Replacement)
		&& ReplacementRequests[0].Allows(Replacement, Rejection)
		&& Bundle.Engine->SubmitDecision(Replacement).WasAccepted());
	return true;
}

#endif
