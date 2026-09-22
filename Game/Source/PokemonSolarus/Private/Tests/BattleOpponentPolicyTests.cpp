#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleOpponentPolicy.h"
#include "BattleOpponentPolicyTestSupport.h"
#include "BattleTestRandom.h"
#include "Misc/AutomationTest.h"

namespace BattleOpponentPolicyTests
{
	using namespace BattleOpponentPolicyTestSupport;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleOpponentPolicyExactStrategicTieTest,
	"PokemonSolarus.Battle.Step7.OpponentPolicy.ExactStrategicTieSelection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleOpponentPolicyExactStrategicTieTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	for (int32 CandidateCount = 1; CandidateCount <= 4; ++CandidateCount)
	{
		for (int32 SelectedIndex = 0; SelectedIndex < CandidateCount; ++SelectedIndex)
		{
			TUniquePtr<IBattleRandom> Random = CandidateCount == 1
				? TUniquePtr<IBattleRandom>(MakeUnique<FSeededBattleRandom>(701ULL))
				: TUniquePtr<IBattleRandom>(
					MakeUnique<BattleTest::FSequenceBattleRandom>(
						TArray<uint32>{static_cast<uint32>(SelectedIndex)}));
			TUniquePtr<FBattleEngine> Engine = MakeEngineAwaitingOpponent(
				CandidateCount,
				MoveTemp(Random));

			const FBattleOpponentPolicyResult Result =
				Engine->RunSingleOpponentStrategicPolicy();
			if (!TestTrue(
				FString::Printf(TEXT("N=%d index=%d is accepted"), CandidateCount, SelectedIndex),
				Result.WasAccepted()))
			{
				continue;
			}
			TestTrue(TEXT("Accepted success exposes exactly one resolution"),
				Result.GetAcceptedResolution().IsSet());
			TestFalse(TEXT("Accepted success exposes no error"), Result.GetError().IsSet());

			const FBattleReplayInputs Inputs = Engine->ExportReplayInputs();
			TestEqual(TEXT("Player and opponent decisions are recorded exactly once"),
				Inputs.Decisions.Num(), 2);
			if (Inputs.Decisions.Num() == 2)
			{
				TestTrue(TEXT("The drawn authored candidate is selected"),
					Inputs.Decisions[1].GetMoveId() == GetOpponentMoveId(SelectedIndex));
			}

			const TArray<FBattleRandomDraw> Trace = Engine->ExportRandomTrace();
			TestEqual(TEXT("N=1 draws zero times and N=2..4 draws exactly once"),
				Trace.Num(), CandidateCount == 1 ? 0 : 1);
			if (!Trace.IsEmpty())
			{
				TestEqual(TEXT("The uniform range begins at zero"), Trace[0].InclusiveMinimum, 0U);
				TestEqual(TEXT("The uniform range ends at N-1"), Trace[0].InclusiveMaximum,
					static_cast<uint32>(CandidateCount - 1));
				TestEqual(TEXT("The semantic draw chose the supplied index"), Trace[0].Result,
					static_cast<uint32>(SelectedIndex));
				TestEqual(TEXT("Decision selection is not action-owned"),
					Trace[0].ActionId.IsValid(), false);
				TestEqual(TEXT("The draw uses the fixed Step 7 tie purpose"),
					Trace[0].RulePurpose.GetName(),
					FName(TEXT("Rule.Step7.OpponentStrategicTieSelection")));
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleOpponentPolicyPublicationOrderTest,
	"PokemonSolarus.Battle.Step1.OpponentPolicy.PublicationOrderAndHistory",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleOpponentPolicyPublicationOrderTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	TUniquePtr<FBattleEngine> Engine = MakeEngineAwaitingOpponent(
		2,
		MakeUnique<BattleTest::FSequenceBattleRandom>(TArray<uint32>{1}));
	const FBattleOpponentPolicyResult Result = Engine->RunSingleOpponentStrategicPolicy();
	if (!TestTrue(TEXT("The opponent operation succeeds"), Result.WasAccepted())
		|| !Result.GetAcceptedResolution().IsSet())
	{
		return false;
	}

	const TConstArrayView<FBattleEvent> Events =
		Result.GetAcceptedResolution().GetValue().GetEvents();
	TestEqual(TEXT("The bounded no-item Singles operation publishes four events"), Events.Num(), 4);
	if (Events.Num() == 4)
	{
		TestEqual(TEXT("Selection is published first"), Events[0].GetType(),
			EBattleEventType::OpponentDecisionSelected);
		TestEqual(TEXT("Acceptance is published second"), Events[1].GetType(),
			EBattleEventType::DecisionAccepted);
		TestEqual(TEXT("The first locked action follows acceptance"), Events[2].GetType(),
			EBattleEventType::ActionOrderLocked);
		TestEqual(TEXT("The second locked action is last"), Events[3].GetType(),
			EBattleEventType::ActionOrderLocked);
		for (int32 Index = 1; Index < Events.Num(); ++Index)
		{
			TestTrue(TEXT("Event ordinals are strictly increasing"),
				Events[Index - 1].GetEventOrdinal() < Events[Index].GetEventOrdinal());
		}
	}
	TestEqual(TEXT("Exactly two actions are locked"), Engine->GetLockedActions().Num(), 2);
	TestEqual(TEXT("Exactly two external decisions are retained"),
		Engine->ExportReplayInputs().Decisions.Num(), 2);
	TestEqual(TEXT("Replay schema remains at the canonical current version"),
		Engine->ExportReplayRecord().GetSchemaVersion(),
		FBattleReplayRecord::CurrentSchemaVersion);
	return true;
}

// Step 2 extends the bounded policy input from Fight to Run.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleOpponentPolicyRunSelectionTest,
	"PokemonSolarus.Battle.Step2.OpponentPolicy.RunAcceptedAndLockedFirst",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleOpponentPolicyRunSelectionTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	TUniquePtr<FBattleEngine> Engine = MakeEngine(
		2,
		MakeUnique<BattleTest::FSequenceBattleRandom>(TArray<uint32>{1}),
		20,
		true);
	FBattleRejection Rejection;
	if (!TestTrue(TEXT("Action selection begins"),
			Engine->TryBeginActionDecisionSequence(Rejection))
		|| !TestEqual(TEXT("The player request is current"),
			Engine->GetPendingDecisionRequests().Num(), 1))
	{
		return false;
	}

	const FBattleDecisionRequest PlayerRequest = Engine->GetPendingDecisionRequests()[0];
	FBattleDecision RunDecision;
	if (!TestTrue(TEXT("The typed Run decision is constructed"),
			FBattleDecision::TryCreateSimpleAction(
				PlayerRequest.GetStateVersion(),
				PlayerRequest.GetRequestKind(),
				PlayerRequest.GetDecisionOwnerTrainerId(),
				PlayerRequest.GetActingBattlerId(),
				EBattleActionKind::Run,
				RunDecision))
		|| !TestTrue(TEXT("The player Run decision is accepted"),
			Engine->SubmitDecisionBatch(
				MakeSingleDecisionBatch(PlayerRequest, RunDecision)).WasAccepted()))
	{
		return false;
	}

	const FBattleOpponentPolicyResult Result = Engine->RunSingleOpponentStrategicPolicy();
	if (!TestTrue(TEXT("The opponent policy accepts a legal player Run"), Result.WasAccepted()))
	{
		return false;
	}
	TestEqual(TEXT("The complete Singles queue is locked"),
		Engine->GetSnapshot().GetPhase(), EBattlePhase::Locked);
	const TConstArrayView<FBattleLockedAction> Actions = Engine->GetLockedActions();
	TestEqual(TEXT("Run and the opponent action are both retained"), Actions.Num(), 2);
	if (Actions.Num() == 2)
	{
		TestEqual(TEXT("Run is locked first"),
			Actions[0].Decision.GetActionKind(), EBattleActionKind::Run);
		TestEqual(TEXT("The opponent Fight remains second if Run fails"),
			Actions[1].Decision.GetActionKind(), EBattleActionKind::Fight);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleOpponentPolicyStruggleAndNoDecisionTest,
	"PokemonSolarus.Battle.Step1.OpponentPolicy.StruggleAndNoDecisionRequired",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleOpponentPolicyStruggleAndNoDecisionTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	TUniquePtr<FBattleEngine> Unstarted = MakeEngine(
		1,
		MakeUnique<FSeededBattleRandom>(702ULL));
	const FBattleOpponentPolicyResult NoDecision =
		Unstarted->RunSingleOpponentStrategicPolicy();
	TestTrue(TEXT("A battle with no pending opponent request reports no decision required"),
		NoDecision.IsNoDecisionRequired());
	TestFalse(TEXT("NoDecisionRequired exposes no resolution"),
		NoDecision.GetAcceptedResolution().IsSet());
	TestFalse(TEXT("NoDecisionRequired exposes no error"), NoDecision.GetError().IsSet());

	TUniquePtr<FBattleEngine> StruggleEngine = MakeEngineAwaitingOpponent(
		1,
		MakeUnique<FSeededBattleRandom>(703ULL),
		0);
	const FBattleDecisionRequest StruggleRequest =
		StruggleEngine->GetPendingDecisionRequests()[0];
	TestEqual(TEXT("The no-PP opponent request supplies one move"),
		StruggleRequest.GetLegalMoveIds().Num(), 1);
	TestTrue(TEXT("The supplied move is built-in Struggle"),
		StruggleRequest.GetLegalMoveIds()[0]
			== FBattleBuiltInMoveDefinitions::GetStruggleMoveId());

	const FBattleOpponentPolicyResult StruggleResult =
		StruggleEngine->RunSingleOpponentStrategicPolicy();
	TestTrue(TEXT("Sole Struggle is accepted"), StruggleResult.WasAccepted());
	const FBattleReplayInputs Inputs = StruggleEngine->ExportReplayInputs();
	if (Inputs.Decisions.Num() == 2)
	{
		TestTrue(TEXT("The opponent selected Struggle"),
			Inputs.Decisions[1].GetMoveId()
				== FBattleBuiltInMoveDefinitions::GetStruggleMoveId());
		TestTrue(TEXT("Struggle retains its explicit sole-opponent target"),
			Inputs.Decisions[1].GetActiveTargetId().IsValid());
	}
	TestEqual(TEXT("Sole Struggle consumes no selection draw"),
		StruggleEngine->ExportRandomTrace().Num(), 0);
	return true;
}
}

#endif // WITH_DEV_AUTOMATION_TESTS
