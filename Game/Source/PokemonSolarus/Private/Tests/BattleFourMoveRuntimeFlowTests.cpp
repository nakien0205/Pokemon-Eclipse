#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleReplay.h"
#include "BattleOpponentPolicyTestSupport.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "UI/BattleGameMode.h"
#include "UI/BattleMoveSelectorState.h"

class FBattleFourMoveRuntimeFlowTestFixture
{
public:
	static void SetEngine(
		ABattleGameMode& GameMode,
		TUniquePtr<FBattleEngine>&& Engine)
	{
		GameMode.BattleEngine = MoveTemp(Engine);
	}

	static FBattleEngine* GetEngine(ABattleGameMode& GameMode)
	{
		return GameMode.BattleEngine.Get();
	}

	static bool TrySubmitPlayerAndOpponentDecisions(
		ABattleGameMode& GameMode,
		const FBattleMoveSelectionIntent& Intent,
		const FBattleDecisionRequest& CurrentRequest,
		FBattleSelectionError& OutSelectionError,
		FString& OutError)
	{
		return GameMode.TrySubmitPlayerAndOpponentDecisions(
			Intent,
			CurrentRequest,
			OutSelectionError,
			OutError);
	}
};

namespace BattleFourMoveRuntimeFlowTests
{
	using namespace BattleOpponentPolicyTestSupport;

	class FScopedNativeTestWorld
	{
	public:
		bool Initialize(FAutomationTestBase& Test)
		{
			if (!WorldWrapper.CreateTestWorld(EWorldType::Game))
			{
				WorldWrapper.ForwardErrorMessages(&Test);
				return false;
			}
			return WorldWrapper.GetTestWorld() != nullptr;
		}

		template <typename ActorType>
		ActorType* SpawnActor()
		{
			UWorld* World = WorldWrapper.GetTestWorld();
			return World ? World->SpawnActor<ActorType>() : nullptr;
		}

	private:
		FTestWorldWrapper WorldWrapper;
	};

	FBattleDecisionRequest MakeVersionChangedRequest(
		const FBattleDecisionRequest& Request)
	{
		FBattleDecisionRequestSpec Spec;
		Spec.StateVersion = Request.GetStateVersion() + 1;
		Spec.RequestKind = Request.GetRequestKind();
		Spec.DecisionOwnerTrainerId = Request.GetDecisionOwnerTrainerId();
		Spec.ActingBattlerId = Request.GetActingBattlerId();
		Spec.ActingSlotId = Request.GetActingSlotId();
		Spec.LegalActionKinds.Append(
			Request.GetLegalActionKinds().GetData(),
			Request.GetLegalActionKinds().Num());
		Spec.LegalMoveIds.Append(
			Request.GetLegalMoveIds().GetData(),
			Request.GetLegalMoveIds().Num());
		Spec.AutomaticallyTargetedMoveIds.Append(
			Request.GetAutomaticallyTargetedMoveIds().GetData(),
			Request.GetAutomaticallyTargetedMoveIds().Num());
		Spec.LegalSwitchPartySlots.Append(
			Request.GetLegalSwitchPartySlots().GetData(),
			Request.GetLegalSwitchPartySlots().Num());
		Spec.LegalItemIds.Append(
			Request.GetLegalItemIds().GetData(),
			Request.GetLegalItemIds().Num());
		Spec.LegalActiveTargets.Append(
			Request.GetLegalActiveTargets().GetData(),
			Request.GetLegalActiveTargets().Num());
		Spec.LegalPartyTargets.Append(
			Request.GetLegalPartyTargets().GetData(),
			Request.GetLegalPartyTargets().Num());
		Spec.LegalMoveTargets.Append(
			Request.GetLegalMoveTargets().GetData(),
			Request.GetLegalMoveTargets().Num());
		Spec.LegalItemPartyTargets.Append(
			Request.GetLegalItemPartyTargets().GetData(),
			Request.GetLegalItemPartyTargets().Num());
		Spec.LegalItemActiveTargets.Append(
			Request.GetLegalItemActiveTargets().GetData(),
			Request.GetLegalItemActiveTargets().Num());
		Spec.UnavailableOptions.Append(
			Request.GetUnavailableOptions().GetData(),
			Request.GetUnavailableOptions().Num());

		FBattleDecisionRequest Changed;
		FBattleRejection Rejection;
		check(FBattleDecisionRequest::TryCreate(Spec, Changed, Rejection));
		return Changed;
	}

	FBattleMoveSelectionIntent MakeIntent(
		const FBattleDecisionRequest& Request)
	{
		FBattleMoveSelectionIntent Intent;
		Intent.Request = Request;
		Intent.Decision = MakeFirstFightDecision(Request);
		Intent.MoveId = Intent.Decision.GetMoveId();
		Intent.CapturedMode = EBattleMoveSelectorMode::Selection;
		check(Intent.IsValid());
		return Intent;
	}

	int32 CountEventType(
		const FBattleReplayRecord& Replay,
		const EBattleEventType EventType)
	{
		int32 Count = 0;
		for (const FBattleResolution& Resolution : Replay.GetResolutions())
		{
			for (const FBattleEvent& Event : Resolution.GetEvents())
			{
				Count += Event.GetType() == EventType ? 1 : 0;
			}
		}
		return Count;
	}

	ABattleGameMode* MakeGameMode(
		FAutomationTestBase& Test,
		FScopedNativeTestWorld& World,
		const uint64 Seed)
	{
		if (!World.Initialize(Test))
		{
			return nullptr;
		}
		ABattleGameMode* GameMode = World.SpawnActor<ABattleGameMode>();
		if (!GameMode)
		{
			return nullptr;
		}
		FBattleFourMoveRuntimeFlowTestFixture::SetEngine(
			*GameMode,
			MakeEngine(2, MakeUnique<FSeededBattleRandom>(Seed)));
		FBattleRejection Rejection;
		if (!FBattleFourMoveRuntimeFlowTestFixture::GetEngine(*GameMode)
			->TryBeginActionDecisionSequence(Rejection))
		{
			return nullptr;
		}
		return GameMode;
	}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleFourMoveStaleIntentTest,
	"PokemonSolarus.Battle.Step1.RuntimeFlow.StaleIntentMakesZeroSubmissions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleFourMoveStaleIntentTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	FScopedNativeTestWorld World;
	ABattleGameMode* GameMode = MakeGameMode(*this, World, 901ULL);
	if (!TestNotNull(TEXT("A GameMode with a selecting engine is created"), GameMode))
	{
		return false;
	}
	FBattleEngine* Engine =
		FBattleFourMoveRuntimeFlowTestFixture::GetEngine(*GameMode);
	const TArray<FBattleDecisionRequest> Requests =
		Engine->GetPendingDecisionRequests();
	if (!TestEqual(TEXT("Exactly one player request is pending"), Requests.Num(), 1))
	{
		return false;
	}

	const FBattleDecisionRequest CurrentRequest = Requests[0];
	const FBattleMoveSelectionIntent StaleIntent =
		MakeIntent(MakeVersionChangedRequest(CurrentRequest));
	const uint64 BeforeVersion = Engine->GetSnapshot().GetStateVersion();
	const int32 BeforeDecisionCount =
		Engine->ExportReplayInputs().Decisions.Num();
	const int32 BeforeResolutionCount =
		Engine->ExportReplayRecord().GetResolutions().Num();
	FBattleSelectionError SelectionError;
	FString Error;
	TestFalse(TEXT("The stale exact-request identity is rejected before submission"),
		FBattleFourMoveRuntimeFlowTestFixture::TrySubmitPlayerAndOpponentDecisions(
			*GameMode,
			StaleIntent,
			CurrentRequest,
			SelectionError,
			Error));
	TestEqual(TEXT("The stale identity uses the typed contradiction code"),
		SelectionError.Code,
		EBattleSelectionErrorCode::ContradictoryMoveData);
	TestEqual(TEXT("No decision submission is recorded"),
		Engine->ExportReplayInputs().Decisions.Num(),
		BeforeDecisionCount);
	TestEqual(TEXT("No accepted or rejected resolution is recorded"),
		Engine->ExportReplayRecord().GetResolutions().Num(),
		BeforeResolutionCount);
	TestEqual(TEXT("The authoritative state version is unchanged"),
		Engine->GetSnapshot().GetStateVersion(),
		BeforeVersion);
	TestEqual(TEXT("No opponent-selection event is published"),
		CountEventType(
			Engine->ExportReplayRecord(),
			EBattleEventType::OpponentDecisionSelected),
		0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleFourMoveAcceptedIntentTest,
	"PokemonSolarus.Battle.Step1.RuntimeFlow.AcceptedIntentRunsOpponentOnce",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleFourMoveAcceptedIntentTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	FScopedNativeTestWorld World;
	ABattleGameMode* GameMode = MakeGameMode(*this, World, 902ULL);
	if (!TestNotNull(TEXT("A GameMode with a selecting engine is created"), GameMode))
	{
		return false;
	}
	FBattleEngine* Engine =
		FBattleFourMoveRuntimeFlowTestFixture::GetEngine(*GameMode);
	const TArray<FBattleDecisionRequest> Requests =
		Engine->GetPendingDecisionRequests();
	if (!TestEqual(TEXT("Exactly one player request is pending"), Requests.Num(), 1))
	{
		return false;
	}

	const FBattleMoveSelectionIntent Intent = MakeIntent(Requests[0]);
	FBattleSelectionError SelectionError;
	FString Error;
	if (!TestTrue(TEXT("The exact player intent and bounded opponent choice are accepted"),
		FBattleFourMoveRuntimeFlowTestFixture::TrySubmitPlayerAndOpponentDecisions(
			*GameMode,
			Intent,
			Requests[0],
			SelectionError,
			Error)))
	{
		if (!SelectionError.Diagnostic.IsEmpty())
		{
			AddError(SelectionError.Diagnostic);
		}
		if (!Error.IsEmpty())
		{
			AddError(Error);
		}
		return false;
	}
	TestFalse(TEXT("Successful coordination exposes no typed error"),
		SelectionError.IsSet());
	TestEqual(TEXT("The two authoritative decisions are recorded exactly once"),
		Engine->ExportReplayInputs().Decisions.Num(),
		2);
	TestEqual(TEXT("The bounded opponent operation publishes one selection event"),
		CountEventType(
			Engine->ExportReplayRecord(),
			EBattleEventType::OpponentDecisionSelected),
		1);
	TestTrue(TEXT("Both decisions atomically lock the existing action queue"),
		Engine->GetPendingDecisionRequests().IsEmpty()
			&& Engine->GetSnapshot().GetPhase() == EBattlePhase::Locked
			&& Engine->GetLockedActions().Num() == 2);
	return true;
}
}

#endif // WITH_DEV_AUTOMATION_TESTS
