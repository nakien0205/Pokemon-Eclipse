#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleRandom.h"
#include "BattleTestRandom.h"
#include "Misc/AutomationTest.h"

namespace BattleDecisionSelectionRandomTests
{
	FBattleRandomContext MakeContext(const uint64 ResolutionValue, const uint64 ActionValue)
	{
		FBattleRandomContext Context;
		check(FBattleId::TryCreate(1, Context.BattleId));
		check(FTurnId::TryCreate(1, Context.TurnId));
		check(FResolutionId::TryCreate(ResolutionValue, Context.ResolutionId));
		if (ActionValue > 0)
		{
			check(FActionId::TryCreate(ActionValue, Context.ActionId));
		}
		check(FDefinitionId::TryCreate(
			FName(TEXT("Rule.Step7.OpponentStrategicTieSelection")),
			Context.RulePurpose));
		return Context;
	}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleDecisionSelectionRandomCommitTest,
	"PokemonSolarus.Battle.Step1.Random.DecisionSelectionCommit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleDecisionSelectionRandomCommitTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	const FBattleRandomContext SelectionContext = MakeContext(7, 0);
	const FBattleRandomContext QueueContext = MakeContext(7, 23);
	FSeededBattleRandom Parent(1234ULL);
	FSeededBattleRandom Reference(1234ULL);

	TUniquePtr<IBattleDecisionSelectionRandomTransaction> Transaction;
	if (!TestTrue(
		TEXT("A resolution-scoped decision transaction is created"),
		Parent.TryCreateDecisionSelectionTransaction(
			SelectionContext.ResolutionId,
			Transaction)))
	{
		return false;
	}

	TUniquePtr<IBattleRandomTransaction> NestedAction;
	TestFalse(
		TEXT("A decision transaction rejects nested action transactions"),
		Transaction->TryCreateTransaction(
			QueueContext.ResolutionId,
			QueueContext.ActionId,
			NestedAction));
	TUniquePtr<IBattleDecisionSelectionRandomTransaction> NestedSelection;
	TestFalse(
		TEXT("A decision transaction rejects nested decision transactions"),
		Transaction->TryCreateDecisionSelectionTransaction(
			SelectionContext.ResolutionId,
			NestedSelection));

	FBattleRandomDraw SelectionDraw;
	FBattleRandomDraw QueueDraw;
	TestTrue(
		TEXT("The transaction accepts an actionless selection draw"),
		Transaction->TryDrawUniform(0, 3, SelectionContext, SelectionDraw));
	TestTrue(
		TEXT("The same transaction accepts a later real queue action identity"),
		Transaction->TryDrawUniform(0, 99, QueueContext, QueueDraw));
	TestEqual(TEXT("Staged draws remain private"), Parent.GetTrace().Num(), 0);
	TestEqual(TEXT("Both staged draws are visible inside the transaction"), Transaction->GetTrace().Num(), 2);

	EBattleRandomTransactionCommitError Error =
		EBattleRandomTransactionCommitError::AlreadyFinalized;
	TestTrue(
		TEXT("The exact resolution commits all staged draws"),
		Transaction->TryCommit(Parent, SelectionContext.ResolutionId, Error));
	TestEqual(TEXT("A successful commit has no error"), Error,
		EBattleRandomTransactionCommitError::None);
	TestEqual(TEXT("Both staged draws publish exactly once"), Parent.GetTrace().Num(), 2);

	FBattleRandomDraw ReferenceSelection;
	FBattleRandomDraw ReferenceQueue;
	TestTrue(TEXT("The reference performs the selection draw"),
		Reference.TryDrawUniform(0, 3, SelectionContext, ReferenceSelection));
	TestTrue(TEXT("The reference performs the queue draw"),
		Reference.TryDrawUniform(0, 99, QueueContext, ReferenceQueue));
	TestTrue(TEXT("Committed selection draw matches direct seeded behavior"),
		Parent.GetTrace()[0] == ReferenceSelection);
	TestTrue(TEXT("Committed queue draw matches direct seeded behavior"),
		Parent.GetTrace()[1] == ReferenceQueue);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleDecisionSelectionRandomRollbackTest,
	"PokemonSolarus.Battle.Step1.Random.DecisionSelectionRollback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleDecisionSelectionRandomRollbackTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	const FBattleRandomContext Context = MakeContext(8, 0);
	BattleTest::FSequenceBattleRandom Parent({2});
	TUniquePtr<IBattleDecisionSelectionRandomTransaction> Transaction;
	if (!Parent.TryCreateDecisionSelectionTransaction(Context.ResolutionId, Transaction))
	{
		AddError(TEXT("The scripted decision transaction was not created"));
		return false;
	}

	FBattleRandomDraw Draw;
	TestTrue(TEXT("The scripted result is staged"),
		Transaction->TryDrawUniform(0, 3, Context, Draw));
	TestEqual(TEXT("The staged result is the supplied index"), Draw.Result, static_cast<uint32>(2));
	Transaction->Rollback();
	TestEqual(TEXT("Rollback publishes no trace"), Parent.GetTrace().Num(), 0);
	TestTrue(TEXT("Rollback leaves the scripted result available"),
		Parent.TryDrawUniform(0, 3, Context, Draw));
	TestEqual(TEXT("The retained result is unchanged"), Draw.Result, static_cast<uint32>(2));
	TestTrue(TEXT("The scripted source is exact after direct consumption"), Parent.IsExact());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleDecisionSelectionRandomTypedFailureTest,
	"PokemonSolarus.Battle.Step1.Random.DecisionSelectionTypedFailures",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleDecisionSelectionRandomTypedFailureTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	const FBattleRandomContext Context = MakeContext(9, 0);
	const FBattleRandomContext OtherResolutionContext = MakeContext(10, 0);

	FSeededBattleRandom Parent(99ULL);
	FSeededBattleRandom WrongParent(99ULL);
	TUniquePtr<IBattleDecisionSelectionRandomTransaction> Transaction;
	if (!Parent.TryCreateDecisionSelectionTransaction(Context.ResolutionId, Transaction))
	{
		AddError(TEXT("The typed-failure transaction was not created"));
		return false;
	}
	FBattleRandomDraw Draw;
	TestTrue(TEXT("One valid draw is staged"),
		Transaction->TryDrawUniform(0, 1, Context, Draw));
	EBattleRandomTransactionCommitError Error = EBattleRandomTransactionCommitError::None;
	TestFalse(TEXT("A different parent is rejected"),
		Transaction->TryCommit(WrongParent, Context.ResolutionId, Error));
	TestEqual(TEXT("The parent failure is typed"), Error,
		EBattleRandomTransactionCommitError::ParentIdentityMismatch);
	TestEqual(TEXT("Neither parent receives staged draws"), Parent.GetTrace().Num(), 0);
	TestEqual(TEXT("The wrong parent remains unchanged"), WrongParent.GetTrace().Num(), 0);

	TUniquePtr<IBattleDecisionSelectionRandomTransaction> WrongResolution;
	if (!Parent.TryCreateDecisionSelectionTransaction(Context.ResolutionId, WrongResolution))
	{
		AddError(TEXT("The resolution-failure transaction was not created"));
		return false;
	}
	TestFalse(TEXT("A draw for another resolution is rejected while staged"),
		WrongResolution->TryDrawUniform(0, 1, OtherResolutionContext, Draw));
	TestFalse(TEXT("A rejected staged draw cannot commit"),
		WrongResolution->TryCommit(Parent, Context.ResolutionId, Error));
	TestEqual(TEXT("The staged failure is typed"), Error,
		EBattleRandomTransactionCommitError::ResolutionIdentityMismatch);
	TestEqual(TEXT("A staged failure leaves the parent unchanged"), Parent.GetTrace().Num(), 0);
	return true;
}
}

#endif // WITH_DEV_AUTOMATION_TESTS
