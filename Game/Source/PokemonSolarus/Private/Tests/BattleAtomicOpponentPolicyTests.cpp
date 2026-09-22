#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleOpponentPolicy.h"
#include "Battle/BattleReplay.h"
#include "BattleOpponentPolicyTestSupport.h"
#include "Misc/AutomationTest.h"

namespace BattleAtomicOpponentPolicyTests
{
	using namespace BattleOpponentPolicyTestSupport;

	class FRejectingDecisionTransactionRandom final : public IBattleRandom
	{
	public:
		virtual bool TryDrawUniform(
			uint32,
			uint32,
			const FBattleRandomContext&,
			FBattleRandomDraw& OutDraw) override
		{
			OutDraw = FBattleRandomDraw();
			return false;
		}

		virtual TConstArrayView<FBattleRandomDraw> GetTrace() const override
		{
			return Trace;
		}

		virtual bool TryCreateTransaction(
			FResolutionId,
			FActionId,
			TUniquePtr<IBattleRandomTransaction>& OutTransaction) override
		{
			OutTransaction.Reset();
			return false;
		}

		virtual bool TryCreateDecisionSelectionTransaction(
			FResolutionId,
			TUniquePtr<IBattleDecisionSelectionRandomTransaction>& OutTransaction) override
		{
			OutTransaction.Reset();
			return false;
		}

	private:
		TArray<FBattleRandomDraw> Trace;
	};

	class FStaleDecisionSelectionRandom final : public IBattleRandom
	{
	public:
		FStaleDecisionSelectionRandom(
			const int32 InStaleCommitCount,
			const uint64 Seed)
			: Inner(Seed)
			, RemainingStaleCommitCount(InStaleCommitCount)
		{
			check(InStaleCommitCount >= 0);
		}

		virtual bool TryDrawUniform(
			const uint32 InclusiveMinimum,
			const uint32 InclusiveMaximum,
			const FBattleRandomContext& Context,
			FBattleRandomDraw& OutDraw) override
		{
			return Inner.TryDrawUniform(
				InclusiveMinimum,
				InclusiveMaximum,
				Context,
				OutDraw);
		}

		virtual TConstArrayView<FBattleRandomDraw> GetTrace() const override
		{
			return Inner.GetTrace();
		}

		virtual bool TryCreateTransaction(
			FResolutionId,
			FActionId,
			TUniquePtr<IBattleRandomTransaction>& OutTransaction) override
		{
			OutTransaction.Reset();
			return false;
		}

		virtual bool TryCreateDecisionSelectionTransaction(
			const FResolutionId ResolutionId,
			TUniquePtr<IBattleDecisionSelectionRandomTransaction>& OutTransaction) override
		{
			OutTransaction.Reset();
			TUniquePtr<IBattleDecisionSelectionRandomTransaction> InnerTransaction;
			if (!Inner.TryCreateDecisionSelectionTransaction(
				ResolutionId,
				InnerTransaction))
			{
				return false;
			}
			OutTransaction = MakeUnique<FTransaction>(
				*this,
				MoveTemp(InnerTransaction));
			return true;
		}

		[[nodiscard]] int32 GetCommitAttemptCount() const
		{
			return CommitAttemptCount;
		}

	private:
		class FTransaction final : public IBattleDecisionSelectionRandomTransaction
		{
		public:
			FTransaction(
				FStaleDecisionSelectionRandom& InOwner,
				TUniquePtr<IBattleDecisionSelectionRandomTransaction>&& InInner)
				: Owner(InOwner)
				, InnerTransaction(MoveTemp(InInner))
			{
			}

			virtual bool TryDrawUniform(
				const uint32 InclusiveMinimum,
				const uint32 InclusiveMaximum,
				const FBattleRandomContext& Context,
				FBattleRandomDraw& OutDraw) override
			{
				return !bFinalized
					&& InnerTransaction->TryDrawUniform(
						InclusiveMinimum,
						InclusiveMaximum,
						Context,
						OutDraw);
			}

			virtual TConstArrayView<FBattleRandomDraw> GetTrace() const override
			{
				return InnerTransaction->GetTrace();
			}

			virtual bool TryCommit(
				IBattleRandom& Parent,
				const FResolutionId ResolutionId,
				EBattleRandomTransactionCommitError& OutError) override
			{
				OutError = EBattleRandomTransactionCommitError::None;
				if (bFinalized)
				{
					OutError = EBattleRandomTransactionCommitError::AlreadyFinalized;
					return false;
				}
				bFinalized = true;
				if (&Parent != static_cast<IBattleRandom*>(&Owner))
				{
					InnerTransaction->Rollback();
					OutError = EBattleRandomTransactionCommitError::ParentIdentityMismatch;
					return false;
				}

				++Owner.CommitAttemptCount;
				if (Owner.RemainingStaleCommitCount > 0)
				{
					--Owner.RemainingStaleCommitCount;
					InnerTransaction->Rollback();
					OutError = EBattleRandomTransactionCommitError::ParentPositionMismatch;
					return false;
				}
				return InnerTransaction->TryCommit(
					Owner.Inner,
					ResolutionId,
					OutError);
			}

			virtual void Rollback() override
			{
				if (!bFinalized)
				{
					InnerTransaction->Rollback();
					bFinalized = true;
				}
			}

		private:
			FStaleDecisionSelectionRandom& Owner;
			TUniquePtr<IBattleDecisionSelectionRandomTransaction> InnerTransaction;
			bool bFinalized = false;
		};

		FSeededBattleRandom Inner;
		int32 RemainingStaleCommitCount = 0;
		int32 CommitAttemptCount = 0;
	};

	bool TrySerialize(const FBattleEngine& Engine, TArray<uint8>& OutBytes)
	{
		FBattleRejection Rejection;
		return FBattleReplaySerializer::TrySerializeCanonical(
			Engine.ExportReplayRecord(),
			OutBytes,
			Rejection);
	}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleOpponentPolicyBagDecisionTest,
	"PokemonSolarus.Battle.Step3.OpponentPolicy.AcceptsBagPlayerDecision",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleOpponentPolicyBagDecisionTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	TUniquePtr<FBattleEngine> Engine = MakeEngineAwaitingOpponentAfterBag(
		2,
		MakeUnique<FSeededBattleRandom>(803ULL));
	const FBattleOpponentPolicyResult Result =
		Engine->RunSingleOpponentStrategicPolicy();
	TestTrue(TEXT("A legal player Bag decision accepts one opponent Fight choice"),
		Result.WasAccepted());
	TestTrue(TEXT("The Bag turn locks exactly two actions with Bag first"),
		Engine->GetSnapshot().GetPhase() == EBattlePhase::Locked
			&& Engine->GetPendingDecisionRequests().IsEmpty()
			&& Engine->GetLockedActions().Num() == 2
			&& Engine->GetLockedActions()[0].Decision.GetActionKind()
				== EBattleActionKind::Bag
			&& Engine->GetLockedActions()[1].Decision.GetActionKind()
				== EBattleActionKind::Fight);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleOpponentPolicySwitchDecisionTest,
	"PokemonSolarus.Battle.Step4.OpponentPolicy.AcceptsSwitchPlayerDecision",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleOpponentPolicySwitchDecisionTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	TUniquePtr<FBattleEngine> Engine = MakeEngineAwaitingOpponentAfterSwitch(
		2,
		MakeUnique<FSeededBattleRandom>(804ULL));
	const FBattleOpponentPolicyResult Result =
		Engine->RunSingleOpponentStrategicPolicy();
	TestTrue(TEXT("A legal player Switch decision accepts one opponent Fight choice"),
		Result.WasAccepted());
	TestTrue(TEXT("The Switch turn locks exactly two actions with Switch first"),
		Engine->GetSnapshot().GetPhase() == EBattlePhase::Locked
			&& Engine->GetPendingDecisionRequests().IsEmpty()
			&& Engine->GetLockedActions().Num() == 2
			&& Engine->GetLockedActions()[0].Decision.GetActionKind()
				== EBattleActionKind::Switch
			&& Engine->GetLockedActions()[1].Decision.GetActionKind()
				== EBattleActionKind::Fight);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleOpponentPolicyRandomFailureRollbackTest,
	"PokemonSolarus.Battle.Step1.OpponentPolicy.Atomic.RandomFailureRollback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleOpponentPolicyRandomFailureRollbackTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	TUniquePtr<FBattleEngine> Engine = MakeEngineAwaitingOpponent(
		2,
		MakeUnique<FRejectingDecisionTransactionRandom>());
	const FBattleSnapshot Before = Engine->GetSnapshot();
	const FBattleReplayInputs BeforeInputs = Engine->ExportReplayInputs();
	const int32 BeforeResolutionCount = Engine->ExportReplayRecord().GetResolutions().Num();
	TArray<uint8> BeforeBytes;
	TestTrue(TEXT("The pre-failure replay record serializes"), TrySerialize(*Engine, BeforeBytes));

	const FBattleOpponentPolicyResult Result = Engine->RunSingleOpponentStrategicPolicy();
	TestEqual(TEXT("The unavailable transaction fails the operation"), Result.GetStatus(),
		EBattleOpponentPolicyStatus::Failed);
	TestTrue(TEXT("Failure exposes one typed error"), Result.GetError().IsSet());
	if (Result.GetError().IsSet())
	{
		TestEqual(TEXT("The failure is specifically RNG failure"),
			Result.GetError().GetValue().Code,
			EBattleSelectionErrorCode::OpponentPolicyRandomFailure);
	}
	TestFalse(TEXT("Failure exposes no accepted resolution"),
		Result.GetAcceptedResolution().IsSet());

	const FBattleSnapshot After = Engine->GetSnapshot();
	TestEqual(TEXT("State version is unchanged"), After.GetStateVersion(), Before.GetStateVersion());
	TestEqual(TEXT("Phase is unchanged"), After.GetPhase(), Before.GetPhase());
	TestEqual(TEXT("The opponent request remains pending"),
		After.GetPendingDecisionRequests().Num(), Before.GetPendingDecisionRequests().Num());
	TestEqual(TEXT("No decision is appended"),
		Engine->ExportReplayInputs().Decisions.Num(), BeforeInputs.Decisions.Num());
	TestEqual(TEXT("No resolution is appended"),
		Engine->ExportReplayRecord().GetResolutions().Num(), BeforeResolutionCount);
	TestEqual(TEXT("No action is locked"), Engine->GetLockedActions().Num(), 0);
	TestEqual(TEXT("No random draw is published"), Engine->ExportRandomTrace().Num(), 0);

	TArray<uint8> AfterBytes;
	TestTrue(TEXT("The post-failure replay record serializes"), TrySerialize(*Engine, AfterBytes));
	TestTrue(TEXT("The complete replay-visible state is byte-identical after failure"),
		BeforeBytes == AfterBytes);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleOpponentStrategicPolicyScoringFailureRollbackTest,
	"PokemonSolarus.Battle.Step7.OpponentPolicy.Atomic.ScoringFailureRollback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleOpponentStrategicPolicyScoringFailureRollbackTest::RunTest(
	const FString& Parameters)
{
	(void)Parameters;
	TUniquePtr<FBattleEngine> Engine = MakeEngineAwaitingOpponent(
		2,
		MakeUnique<FSeededBattleRandom>(806ULL));
	const FBattleSnapshot Before = Engine->GetSnapshot();
	const FBattleReplayInputs BeforeInputs = Engine->ExportReplayInputs();
	const int32 BeforeResolutionCount = Engine->ExportReplayRecord().GetResolutions().Num();
	TArray<uint8> BeforeBytes;
	TestTrue(TEXT("The pre-failure replay record serializes"), TrySerialize(*Engine, BeforeBytes));
	if (!TestTrue(TEXT("The impossible malformed scoring fixture is installed"),
		FBattleOpponentPolicyTestFixture::CorruptFirstOpponentMovePower(*Engine)))
	{
		return false;
	}

	const FBattleOpponentPolicyResult Result = Engine->RunSingleOpponentStrategicPolicy();
	TestEqual(TEXT("Malformed scoring input fails the operation"), Result.GetStatus(),
		EBattleOpponentPolicyStatus::Failed);
	TestTrue(TEXT("Failure exposes one typed error"), Result.GetError().IsSet());
	if (Result.GetError().IsSet())
	{
		TestEqual(TEXT("Malformed scoring input is an internal policy failure"),
			Result.GetError().GetValue().Code,
			EBattleSelectionErrorCode::OpponentPolicyInternalFailure);
	}
	TestFalse(TEXT("Failure exposes no accepted resolution"),
		Result.GetAcceptedResolution().IsSet());

	const FBattleSnapshot After = Engine->GetSnapshot();
	TestEqual(TEXT("State version is unchanged"), After.GetStateVersion(), Before.GetStateVersion());
	TestEqual(TEXT("Phase is unchanged"), After.GetPhase(), Before.GetPhase());
	TestEqual(TEXT("The opponent request remains pending"),
		After.GetPendingDecisionRequests().Num(), Before.GetPendingDecisionRequests().Num());
	TestEqual(TEXT("No decision is appended"),
		Engine->ExportReplayInputs().Decisions.Num(), BeforeInputs.Decisions.Num());
	TestEqual(TEXT("No resolution is appended"),
		Engine->ExportReplayRecord().GetResolutions().Num(), BeforeResolutionCount);
	TestEqual(TEXT("No action is locked"), Engine->GetLockedActions().Num(), 0);
	TestEqual(TEXT("No random draw is published"), Engine->ExportRandomTrace().Num(), 0);

	TArray<uint8> AfterBytes;
	TestTrue(TEXT("The post-failure replay record serializes"), TrySerialize(*Engine, AfterBytes));
	TestTrue(TEXT("The replay-visible state is byte-identical after scorer failure"),
		BeforeBytes == AfterBytes);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleOpponentPolicyStaleRetryTest,
	"PokemonSolarus.Battle.Step1.OpponentPolicy.Atomic.StaleRetryAndTerminalRollback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleOpponentPolicyStaleRetryTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	{
		TUniquePtr<IBattleRandom> Random =
			MakeUnique<FStaleDecisionSelectionRandom>(1, 804ULL);
		FStaleDecisionSelectionRandom* RandomObserver =
			static_cast<FStaleDecisionSelectionRandom*>(Random.Get());
		TUniquePtr<FBattleEngine> Engine = MakeEngineAwaitingOpponent(
			2,
			MoveTemp(Random));
		const int32 BeforeResolutionCount =
			Engine->ExportReplayRecord().GetResolutions().Num();

		const FBattleOpponentPolicyResult Result =
			Engine->RunSingleOpponentStrategicPolicy();
		TestTrue(TEXT("One stale commit retries and accepts"), Result.WasAccepted());
		TestEqual(TEXT("Exactly two commit attempts occur"),
			RandomObserver->GetCommitAttemptCount(), 2);
		TestEqual(TEXT("Only the accepted retry publishes its selection draw"),
			Engine->ExportRandomTrace().Num(), 1);
		TestEqual(TEXT("The retry appends the opponent decision exactly once"),
			Engine->ExportReplayInputs().Decisions.Num(), 2);
		TestEqual(TEXT("The retry appends one accepted opponent resolution"),
			Engine->ExportReplayRecord().GetResolutions().Num(),
			BeforeResolutionCount + 1);
		TestTrue(TEXT("The accepted retry locks the complete Singles queue"),
			Engine->GetSnapshot().GetPhase() == EBattlePhase::Locked
				&& Engine->GetLockedActions().Num() == 2);
	}

	{
		TUniquePtr<IBattleRandom> Random =
			MakeUnique<FStaleDecisionSelectionRandom>(2, 805ULL);
		FStaleDecisionSelectionRandom* RandomObserver =
			static_cast<FStaleDecisionSelectionRandom*>(Random.Get());
		TUniquePtr<FBattleEngine> Engine = MakeEngineAwaitingOpponent(
			2,
			MoveTemp(Random));
		const FBattleSnapshot Before = Engine->GetSnapshot();
		const FBattleReplayInputs BeforeInputs = Engine->ExportReplayInputs();
		const int32 BeforeResolutionCount =
			Engine->ExportReplayRecord().GetResolutions().Num();
		TArray<uint8> BeforeBytes;
		TestTrue(TEXT("The pre-stale replay record serializes"),
			TrySerialize(*Engine, BeforeBytes));

		const FBattleOpponentPolicyResult Result =
			Engine->RunSingleOpponentStrategicPolicy();
		TestEqual(TEXT("A second stale commit ends the operation"),
			Result.GetStatus(),
			EBattleOpponentPolicyStatus::Failed);
		TestTrue(TEXT("The terminal stale result exposes one typed error"),
			Result.GetError().IsSet());
		if (Result.GetError().IsSet())
		{
			TestEqual(TEXT("The terminal error is specifically stale"),
				Result.GetError().GetValue().Code,
				EBattleSelectionErrorCode::OpponentPolicyStale);
		}
		TestEqual(TEXT("Terminal stale uses exactly two commit attempts"),
			RandomObserver->GetCommitAttemptCount(), 2);
		TestEqual(TEXT("Terminal stale changes no state version"),
			Engine->GetSnapshot().GetStateVersion(), Before.GetStateVersion());
		TestEqual(TEXT("Terminal stale leaves the opponent request pending"),
			Engine->GetSnapshot().GetPendingDecisionRequests().Num(),
			Before.GetPendingDecisionRequests().Num());
		TestEqual(TEXT("Terminal stale appends no decision"),
			Engine->ExportReplayInputs().Decisions.Num(), BeforeInputs.Decisions.Num());
		TestEqual(TEXT("Terminal stale appends no resolution"),
			Engine->ExportReplayRecord().GetResolutions().Num(), BeforeResolutionCount);
		TestEqual(TEXT("Terminal stale locks no action"),
			Engine->GetLockedActions().Num(), 0);
		TestEqual(TEXT("Terminal stale publishes no random draw"),
			Engine->ExportRandomTrace().Num(), 0);

		TArray<uint8> AfterBytes;
		TestTrue(TEXT("The post-stale replay record serializes"),
			TrySerialize(*Engine, AfterBytes));
		TestTrue(TEXT("Terminal stale leaves replay-visible state byte-identical"),
			BeforeBytes == AfterBytes);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleOpponentPolicyCandidateBoundsRollbackTest,
	"PokemonSolarus.Battle.Step1.OpponentPolicy.Atomic.CandidateBoundsRollback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleOpponentPolicyCandidateBoundsRollbackTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	{
		TUniquePtr<FBattleEngine> Engine = MakeEngineAwaitingOpponent(
			1,
			MakeUnique<FSeededBattleRandom>(801ULL));
		if (!TestTrue(TEXT("The impossible zero-candidate fixture is installed"),
			FBattleOpponentPolicyTestFixture::ReplaceOpponentRequestWithZeroCandidates(*Engine)))
		{
			return false;
		}
		const uint64 BeforeVersion = Engine->GetSnapshot().GetStateVersion();
		const int32 BeforeDecisionCount = Engine->ExportReplayInputs().Decisions.Num();
		const FBattleOpponentPolicyResult Result = Engine->RunSingleOpponentStrategicPolicy();
		TestTrue(TEXT("Zero candidates fail"), Result.GetError().IsSet());
		if (Result.GetError().IsSet())
		{
			TestEqual(TEXT("Zero candidates use the bounded-count code"),
				Result.GetError().GetValue().Code,
				EBattleSelectionErrorCode::InvalidOpponentCandidateCount);
			TestEqual(TEXT("The reported candidate count is zero"),
				Result.GetError().GetValue().CandidateCount, 0);
		}
		TestEqual(TEXT("Zero-candidate failure changes no version"),
			Engine->GetSnapshot().GetStateVersion(), BeforeVersion);
		TestEqual(TEXT("Zero-candidate failure appends no decision"),
			Engine->ExportReplayInputs().Decisions.Num(), BeforeDecisionCount);
		TestEqual(TEXT("Zero-candidate failure consumes no RNG"),
			Engine->ExportRandomTrace().Num(), 0);
	}

	{
		TUniquePtr<FBattleEngine> Engine = MakeEngineAwaitingOpponent(
			4,
			MakeUnique<FSeededBattleRandom>(802ULL));
		if (!TestTrue(TEXT("The impossible fifth-candidate fixture is installed"),
			FBattleOpponentPolicyTestFixture::ReplaceOpponentRequestWithFiveCandidates(*Engine)))
		{
			return false;
		}
		const uint64 BeforeVersion = Engine->GetSnapshot().GetStateVersion();
		const int32 BeforeDecisionCount = Engine->ExportReplayInputs().Decisions.Num();
		const FBattleOpponentPolicyResult Result = Engine->RunSingleOpponentStrategicPolicy();
		TestTrue(TEXT("A fifth candidate fails"), Result.GetError().IsSet());
		if (Result.GetError().IsSet())
		{
			TestEqual(TEXT("A fifth candidate uses the bounded-count code"),
				Result.GetError().GetValue().Code,
				EBattleSelectionErrorCode::InvalidOpponentCandidateCount);
			TestEqual(TEXT("The reported attempted count is five"),
				Result.GetError().GetValue().CandidateCount, 5);
		}
		TestEqual(TEXT("Fifth-candidate failure changes no version"),
			Engine->GetSnapshot().GetStateVersion(), BeforeVersion);
		TestEqual(TEXT("Fifth-candidate failure appends no decision"),
			Engine->ExportReplayInputs().Decisions.Num(), BeforeDecisionCount);
		TestEqual(TEXT("Fifth-candidate failure consumes no RNG"),
			Engine->ExportRandomTrace().Num(), 0);
	}
	return true;
}
}

#endif // WITH_DEV_AUTOMATION_TESTS
