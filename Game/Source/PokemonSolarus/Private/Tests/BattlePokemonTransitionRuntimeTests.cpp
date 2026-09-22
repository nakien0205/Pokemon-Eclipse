#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleDataTableRuntimeSource.h"
#include "Battle/BattleEvent.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "UI/BattleGameMode.h"
#include "UI/BattlePokemonTransitionCoordinator.h"

class FBattlePokemonTransitionRuntimeTestFixture
{
public:
	static void SetPresentationDependencies(
		ABattleGameMode& GameMode,
		const FBattleRuntimeBundle& Bundle,
		const FTrainerId LocalTrainerId)
	{
		GameMode.LocalTrainerId = LocalTrainerId;
		GameMode.BattleDisplayNames = Bundle.DisplayNames;
	}

	static bool BuildSwitchRequest(
		const ABattleGameMode& GameMode,
		const FBattleSnapshot& Before,
		const FBattleSnapshot& After,
		const TConstArrayView<FBattleEvent> Events,
		const FBattlerId Outgoing,
		const FBattlerId Incoming,
		const bool bIncludeRecall,
		FBattlePokemonTransitionRequest& OutRequest,
		FString& OutError)
	{
		return GameMode.TryBuildPokemonTransitionRequest(
			Before, After, Events, Outgoing, Incoming, bIncludeRecall,
			OutRequest, OutError);
	}

	static bool BuildInitialRequest(
		const ABattleGameMode& GameMode,
		const FBattleSnapshot& Snapshot,
		const FBattlerId Player,
		const FBattlerId Opponent,
		FBattlePokemonTransitionRequest& OutRequest,
		FString& OutError)
	{
		return GameMode.TryBuildInitialPokemonDeploymentRequest(
			Snapshot, Player, Opponent, OutRequest, OutError);
	}
};

namespace BattlePokemonTransitionRuntimeTests
{
	constexpr const TCHAR* RuntimeTablePath =
		TEXT("/Game/Data/Battle/Initial/DT_BattleRuntimeScenario.DT_BattleRuntimeScenario");

	struct FSwitchEvidence
	{
		FBattleRuntimeBundle Bundle;
		FBattleSnapshot Before;
		FBattleSnapshot After;
		TArray<FBattleEvent> Events;
		FBattlerId Outgoing;
		FBattlerId Incoming;
	};

	bool TryCreateStartedBundle(FBattleRuntimeBundle& OutBundle, FString& OutError)
	{
		FBattleSelectionError SourceError;
		FBattleDataTableRuntimeSource Source{TSoftObjectPtr<UDataTable>(
			FSoftObjectPath(RuntimeTablePath))};
		FBattleRejection Rejection;
		if (!Source.TryCreateInitialBattle(OutBundle, SourceError))
		{
			OutError = SourceError.Diagnostic;
			return false;
		}
		if (!OutBundle.Engine->TryBeginActionDecisionSequence(Rejection))
		{
			OutError = TEXT("The production Battle did not enter action selection.");
			return false;
		}
		return true;
	}

	bool TryExecutePlayerVoluntarySwitch(FSwitchEvidence& OutEvidence, FString& OutError)
	{
		if (!TryCreateStartedBundle(OutEvidence.Bundle, OutError))
		{
			return false;
		}
		const TArray<FBattleDecisionRequest> Requests =
			OutEvidence.Bundle.Engine->GetPendingDecisionRequests();
		FPartySlotId BlastoiseSlot;
		if (!FPartySlotId::TryCreate(2, BlastoiseSlot))
		{
			OutError = TEXT("The Blastoise party-slot test identity is invalid.");
			return false;
		}
		FBattleDecision Decision;
		FBattleRejection Rejection;
		if (Requests.Num() != 1
			|| !FBattleDecision::TryCreateSwitch(
				Requests[0].GetStateVersion(),
				Requests[0].GetRequestKind(),
				Requests[0].GetDecisionOwnerTrainerId(),
				Requests[0].GetActingBattlerId(),
				BlastoiseSlot,
				Requests[0].GetActingSlotId(),
				Decision)
			|| !Requests[0].Allows(Decision, Rejection)
			|| !OutEvidence.Bundle.Engine->SubmitDecision(Decision).WasAccepted()
			|| !OutEvidence.Bundle.Engine->RunSingleOpponentStrategicPolicy().WasAccepted()
			|| !OutEvidence.Bundle.Engine->BeginNextLockedAction().WasAccepted())
		{
			OutError = TEXT("The production Battle could not lock the player voluntary switch.");
			return false;
		}
		const TOptional<FBattleLockedAction> Action =
			OutEvidence.Bundle.Engine->GetCurrentLockedAction();
		if (!Action.IsSet()
			|| Action->Decision.GetActionKind() != EBattleActionKind::Switch)
		{
			OutError = TEXT("The player voluntary switch was not the first locked action.");
			return false;
		}
		OutEvidence.Outgoing = Action->Decision.GetActingBattlerId();
		const FBattleSnapshot CompleteBefore = OutEvidence.Bundle.Engine->GetSnapshot();
		const FBattleObservedBattler* Incoming =
			CompleteBefore.GetObservedBattlers().FindByPredicate(
				[&Action](const FBattleObservedBattler& Battler)
				{
					return Battler.TrainerId
						== Action->Decision.GetDecisionOwnerTrainerId()
						&& Battler.bPartySlotVisible
						&& Battler.PartySlotId
							== Action->Decision.GetSwitchPartySlotId();
				});
		if (!Incoming)
		{
			OutError = TEXT("The incoming reserve is absent from the complete pre-switch snapshot.");
			return false;
		}
		OutEvidence.Incoming = Incoming->BattlerId;
		OutEvidence.Before = OutEvidence.Bundle.Engine->GetSnapshotForObserver(
			OutEvidence.Bundle.LocalTrainerId);
		const FBattleResolution Resolution =
			OutEvidence.Bundle.Engine->ExecuteCurrentSwitch();
		OutEvidence.After = OutEvidence.Bundle.Engine->GetSnapshotForObserver(
			OutEvidence.Bundle.LocalTrainerId);
		OutEvidence.Events.Append(
			Resolution.GetEvents().GetData(), Resolution.GetEvents().Num());
		if (!Resolution.WasAccepted() || !OutEvidence.Before.IsValid()
			|| !OutEvidence.After.IsValid())
		{
			OutError = TEXT("The production voluntary switch did not resolve.");
			return false;
		}
		return true;
	}

	ABattleGameMode* SpawnGameMode(FTestWorldWrapper& World)
	{
		return World.GetTestWorld()
			? World.GetTestWorld()->SpawnActor<ABattleGameMode>() : nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattlePokemonTransitionInitialRuntimeTest,
	"PokemonSolarus.UI.Battle.PokemonTransition.Runtime.InitialDeploymentLockAndOrder",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattlePokemonTransitionInitialRuntimeTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattlePokemonTransitionRuntimeTests;
	FBattleRuntimeBundle Bundle;
	FString Error;
	if (!TestTrue(TEXT("The production initial Battle starts"),
		TryCreateStartedBundle(Bundle, Error)))
	{
		AddError(Error);
		return false;
	}
	const FBattleSnapshot Snapshot = Bundle.Engine->GetSnapshotForObserver(
		Bundle.LocalTrainerId);
	FBattlerId Player;
	FBattlerId Opponent;
	for (const FBattleObservedActiveSlot& Slot : Snapshot.GetObservedActiveSlots())
	{
		if (!Slot.bAvailable) continue;
		if (Slot.ActiveSlotId.GetSide() == EBattleSide::Player) Player = Slot.BattlerId;
		else Opponent = Slot.BattlerId;
	}
	FTestWorldWrapper World;
	if (!TestTrue(TEXT("A runtime presentation world is created"),
		World.CreateTestWorld(EWorldType::Game))) return false;
	ABattleGameMode* GameMode = SpawnGameMode(World);
	if (!TestNotNull(TEXT("The transition GameMode exists"), GameMode)) return false;
	FBattlePokemonTransitionRuntimeTestFixture::SetPresentationDependencies(
		*GameMode, Bundle, Bundle.LocalTrainerId);
	FBattlePokemonTransitionRequest Request;
	if (!TestTrue(TEXT("The validated starting snapshot composes deployment"),
		FBattlePokemonTransitionRuntimeTestFixture::BuildInitialRequest(
			*GameMode, Snapshot, Player, Opponent, Request, Error)))
	{
		AddError(Error);
		return false;
	}
	TestTrue(TEXT("Initial deployment is marked separately from a switch"),
		Request.bInitialDeployment);
	TestEqual(TEXT("Initial deployment has exactly two legs"), Request.Legs.Num(), 2);
	TestEqual(TEXT("Opponent reveal is first"), Request.Legs[0].Side, EBattleSide::Opponent);
	TestEqual(TEXT("Player reveal is second"), Request.Legs[1].Side, EBattleSide::Player);
	TestFalse(TEXT("Initial deployment invents no Recall"),
		Request.Legs[0].bIncludeRecall || Request.Legs[1].bIncludeRecall);
	TestEqual(TEXT("The first real command request already exists but is not part of deployment"),
		Snapshot.GetPendingDecisionRequests().Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattlePokemonTransitionEventGatingRuntimeTest,
	"PokemonSolarus.UI.Battle.PokemonTransition.Runtime.VoluntaryAndReplacementEventGating",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattlePokemonTransitionEventGatingRuntimeTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattlePokemonTransitionRuntimeTests;
	FSwitchEvidence Evidence;
	FString Error;
	if (!TestTrue(TEXT("A real voluntary switch resolves"),
		TryExecutePlayerVoluntarySwitch(Evidence, Error)))
	{
		AddError(Error);
		return false;
	}
	FTestWorldWrapper World;
	if (!TestTrue(TEXT("A runtime presentation world is created"),
		World.CreateTestWorld(EWorldType::Game))) return false;
	ABattleGameMode* GameMode = SpawnGameMode(World);
	if (!TestNotNull(TEXT("The transition GameMode exists"), GameMode)) return false;
	FBattlePokemonTransitionRuntimeTestFixture::SetPresentationDependencies(
		*GameMode, Evidence.Bundle, Evidence.Bundle.LocalTrainerId);
	FBattlePokemonTransitionRequest Request;
	TestTrue(TEXT("Left, Entered, and Switched gate voluntary Recall plus Send-Out"),
		FBattlePokemonTransitionRuntimeTestFixture::BuildSwitchRequest(
			*GameMode, Evidence.Before, Evidence.After, Evidence.Events,
			Evidence.Outgoing, Evidence.Incoming, true, Request, Error));
	TestTrue(TEXT("The voluntary request includes Recall"),
		Request.Legs.Num() == 1 && Request.Legs[0].bIncludeRecall);

	for (const EBattleEventType MissingType : {
		EBattleEventType::LeftActiveSlot,
		EBattleEventType::EnteredActiveSlot,
		EBattleEventType::Switched})
	{
		TArray<FBattleEvent> Missing = Evidence.Events.FilterByPredicate(
			[MissingType](const FBattleEvent& Event)
			{
				return Event.GetType() != MissingType;
			});
		TestFalse(TEXT("A voluntary request fails when one required event type is absent"),
			FBattlePokemonTransitionRuntimeTestFixture::BuildSwitchRequest(
				*GameMode, Evidence.Before, Evidence.After, Missing,
				Evidence.Outgoing, Evidence.Incoming, true, Request, Error));
	}

	TArray<FBattleEvent> ReplacementEvents = Evidence.Events.FilterByPredicate(
		[](const FBattleEvent& Event)
		{
			return Event.GetType() != EBattleEventType::LeftActiveSlot;
		});
	TestTrue(TEXT("Entered and Switched compose replacement Send-Out only"),
		FBattlePokemonTransitionRuntimeTestFixture::BuildSwitchRequest(
			*GameMode, Evidence.Before, Evidence.After, ReplacementEvents,
			FBattlerId(), Evidence.Incoming, false, Request, Error));
	TestTrue(TEXT("Replacement invents no outgoing identity or Recall text"),
		Request.Legs.Num() == 1 && !Request.Legs[0].bIncludeRecall
		&& Request.Legs[0].RecallText.IsEmptyOrWhitespace());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattlePokemonTransitionOpponentRuntimeTest,
	"PokemonSolarus.UI.Battle.PokemonTransition.Runtime.OpponentVoluntaryContract",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattlePokemonTransitionOpponentRuntimeTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattlePokemonTransitionRuntimeTests;
	FSwitchEvidence Evidence;
	FString Error;
	if (!TestTrue(TEXT("A real voluntary switch resolves"),
		TryExecutePlayerVoluntarySwitch(Evidence, Error)))
	{
		AddError(Error);
		return false;
	}
	const FBattleObservedBattler* Incoming =
		Evidence.After.FindObservedBattler(Evidence.Incoming);
	if (!TestNotNull(TEXT("The real incoming battler is observable"), Incoming)) return false;
	FTrainerId OppositeObserver;
	for (const FBattleObservedBattler& Battler : Evidence.Before.GetObservedBattlers())
	{
		if (Battler.TrainerId != Incoming->TrainerId)
		{
			OppositeObserver = Battler.TrainerId;
			break;
		}
	}
	FTestWorldWrapper World;
	if (!TestTrue(TEXT("A runtime presentation world is created"),
		World.CreateTestWorld(EWorldType::Game))) return false;
	ABattleGameMode* GameMode = SpawnGameMode(World);
	if (!TestNotNull(TEXT("The transition GameMode exists"), GameMode)) return false;
	FBattlePokemonTransitionRuntimeTestFixture::SetPresentationDependencies(
		*GameMode, Evidence.Bundle, OppositeObserver);
	FBattlePokemonTransitionRequest Request;
	if (!TestTrue(TEXT("Confirmed opponent facts compose through the same contract"),
		FBattlePokemonTransitionRuntimeTestFixture::BuildSwitchRequest(
			*GameMode, Evidence.Before, Evidence.After, Evidence.Events,
			Evidence.Outgoing, Evidence.Incoming, true, Request, Error)))
	{
		AddError(Error);
		return false;
	}
	TestTrue(TEXT("The opposing side uses the opponent field presenter"),
		Request.Legs.Num() == 1 && Request.Legs[0].Side == EBattleSide::Opponent);
	TestTrue(TEXT("Opponent voluntary switching retains Recall then Send-Out"),
		Request.Legs[0].bIncludeRecall
		&& !Request.Legs[0].RecallText.IsEmptyOrWhitespace()
		&& !Request.Legs[0].SendOutText.IsEmptyOrWhitespace());
	return true;
}

#endif
