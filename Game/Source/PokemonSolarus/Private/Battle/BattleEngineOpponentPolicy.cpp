#include "Battle/BattleEngine.h"

#include "Battle/BattleState.h"
#include "BattleEngineCommon.h"
#include "BattleEngineEvents.h"
#include "BattleEngineQueueBoundary.h"
#include "Containers/StaticArray.h"
#include "Math/NumericLimits.h"

namespace BattleEngineOpponentPolicyPrivate
{
	using namespace BattleEngineCommonPrivate;
	using namespace BattleEngineEventsPrivate;
	using namespace BattleEngineQueueBoundaryPrivate;

	static FDefinitionId GetSelectionRulePurpose()
	{
		static const FDefinitionId Purpose = []
		{
			FDefinitionId Value;
			const bool bCreated = FDefinitionId::TryCreate(
				FName(TEXT("Rule.Step1.OpponentUniformSelection")),
				Value);
			check(bCreated);
			return Value;
		}();
		return Purpose;
	}

	bool AreDecisionsExactlyEqual(const FBattleDecision& Left, const FBattleDecision& Right)
	{
		return Left.IsValid() == Right.IsValid()
			&& Left.GetStateVersion() == Right.GetStateVersion()
			&& Left.GetRequestKind() == Right.GetRequestKind()
			&& Left.GetDecisionOwnerTrainerId() == Right.GetDecisionOwnerTrainerId()
			&& Left.GetActingBattlerId() == Right.GetActingBattlerId()
			&& Left.GetActionKind() == Right.GetActionKind()
			&& Left.GetMoveId() == Right.GetMoveId()
			&& Left.GetSwitchPartySlotId() == Right.GetSwitchPartySlotId()
			&& Left.GetItemId() == Right.GetItemId()
			&& Left.GetItemPartyTargetId() == Right.GetItemPartyTargetId()
			&& Left.GetActiveTargetId() == Right.GetActiveTargetId();
	}

	FBattleSelectionError MakePolicyError(
		const EBattleSelectionErrorCode Code,
		const FBattleDecisionRequest* Request = nullptr,
		const FString& Diagnostic = FString())
	{
		FBattleSelectionError Error;
		Error.Code = Code;
		Error.Diagnostic = Diagnostic;
		if (Request != nullptr)
		{
			Error.TrainerId = Request->GetDecisionOwnerTrainerId();
			Error.BattlerId = Request->GetActingBattlerId();
			Error.ActiveSlotId = Request->GetActingSlotId();
			Error.RequestStateVersion = Request->GetStateVersion();
		}
		return Error;
	}

	struct FOpponentCandidateSet
	{
		bool TryAdd(const FBattleDecision& Decision)
		{
			if (Count >= Values.Num())
			{
				bOverflowed = true;
				return false;
			}
			Values[Count++] = Decision;
			return true;
		}

		TStaticArray<FBattleDecision, 4> Values;
		int32 Count = 0;
		bool bOverflowed = false;
	};

	bool TryValidateCandidate(
		const FBattleDecisionRequest& Request,
		const FBattleDecision& Decision,
		FOpponentCandidateSet& OutCandidates,
		FBattleSelectionError& OutError)
	{
		FBattleRejection Rejection;
		if (!Decision.IsValid() || !Request.Allows(Decision, Rejection))
		{
			OutError = MakePolicyError(
				Rejection.Reason == EBattleRejectionReason::IllegalTarget
					? EBattleSelectionErrorCode::OpponentPolicyIllegalTarget
					: EBattleSelectionErrorCode::OpponentPolicyRejected,
				&Request,
				TEXT("The generated opponent candidate was not allowed by its exact request."));
			OutError.MoveId = Decision.GetMoveId();
			OutError.RejectionReason = Rejection.Reason;
			return false;
		}
		if (!OutCandidates.TryAdd(Decision))
		{
			OutError = MakePolicyError(
				EBattleSelectionErrorCode::InvalidOpponentCandidateCount,
				&Request,
				TEXT("Opponent candidate construction attempted a fifth entry."));
			OutError.CandidateCount = 5;
			return false;
		}
		return true;
	}

	bool TryBuildOpponentCandidates(
		const FBattleObservedBattler& Battler,
		const FBattleDecisionRequest& Request,
		FOpponentCandidateSet& OutCandidates,
		FBattleSelectionError& OutError)
	{
		OutCandidates = FOpponentCandidateSet();
		OutError.Reset();
		if (Battler.BattlerId != Request.GetActingBattlerId()
			|| Request.GetRequestKind() != EBattleDecisionRequestKind::Action
			|| !Request.GetLegalActionKinds().Contains(EBattleActionKind::Fight))
		{
			OutError = MakePolicyError(
				EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
				&Request,
				TEXT("The current opponent request is not a Fight request for its observed battler."));
			return false;
		}

		const FMoveId StruggleId = FBattleBuiltInMoveDefinitions::GetStruggleMoveId();
		if (Request.GetLegalMoveIds().Contains(StruggleId))
		{
			TArray<FBattleMoveTargetOption> StruggleTargets;
			for (const FBattleMoveTargetOption& Option : Request.GetLegalMoveTargets())
			{
				if (Option.MoveId == StruggleId)
				{
					StruggleTargets.Add(Option);
				}
			}
			if (Request.GetLegalMoveIds().Num() != 1
				|| Request.GetAutomaticallyTargetedMoveIds().Contains(StruggleId)
				|| StruggleTargets.Num() != 1)
			{
				OutError = MakePolicyError(
					EBattleSelectionErrorCode::OpponentPolicyIllegalTarget,
					&Request,
					TEXT("Struggle did not expose one explicit opponent target."));
				OutError.MoveId = StruggleId;
				return false;
			}
			FBattleDecision Decision;
			if (!FBattleDecision::TryCreateFight(
					Request.GetStateVersion(),
					Request.GetDecisionOwnerTrainerId(),
					Request.GetActingBattlerId(),
					StruggleId,
					StruggleTargets[0].ActiveSlotId,
					Decision))
			{
				OutError = MakePolicyError(
					EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
					&Request,
					TEXT("The validated Struggle candidate could not be constructed."));
				return false;
			}
			return TryValidateCandidate(Request, Decision, OutCandidates, OutError);
		}

		TArray<FBattleObservedMove> OrderedMoves = Battler.Moves;
		OrderedMoves.Sort(
			[](const FBattleObservedMove& Left, const FBattleObservedMove& Right)
			{
				return Left.SlotIndex < Right.SlotIndex;
			});
		TArray<FMoveId> VisitedLegalMoves;
		for (const FBattleObservedMove& MoveSlot : OrderedMoves)
		{
			if (!Request.GetLegalMoveIds().Contains(MoveSlot.MoveId))
			{
				continue;
			}
			VisitedLegalMoves.Add(MoveSlot.MoveId);
			if (Request.GetAutomaticallyTargetedMoveIds().Contains(MoveSlot.MoveId))
			{
				FBattleDecision Decision;
				if (!FBattleDecision::TryCreateAutomaticallyTargetedFight(
						Request.GetStateVersion(),
						Request.GetDecisionOwnerTrainerId(),
						Request.GetActingBattlerId(),
						MoveSlot.MoveId,
						Decision)
					|| !TryValidateCandidate(Request, Decision, OutCandidates, OutError))
				{
					return false;
				}
				continue;
			}

			bool bFoundTarget = false;
			for (const FBattleMoveTargetOption& Target : Request.GetLegalMoveTargets())
			{
				if (Target.MoveId != MoveSlot.MoveId)
				{
					continue;
				}
				bFoundTarget = true;
				FBattleDecision Decision;
				if (!FBattleDecision::TryCreateFight(
						Request.GetStateVersion(),
						Request.GetDecisionOwnerTrainerId(),
						Request.GetActingBattlerId(),
						MoveSlot.MoveId,
						Target.ActiveSlotId,
						Decision)
					|| !TryValidateCandidate(Request, Decision, OutCandidates, OutError))
				{
					return false;
				}
			}
			if (!bFoundTarget)
			{
				OutError = MakePolicyError(
					EBattleSelectionErrorCode::OpponentPolicyIllegalTarget,
					&Request,
					TEXT("An explicitly targeted legal move exposed no target pair."));
				OutError.MoveId = MoveSlot.MoveId;
				return false;
			}
		}

		if (VisitedLegalMoves.Num() != Request.GetLegalMoveIds().Num())
		{
			OutError = MakePolicyError(
				EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
				&Request,
				TEXT("The request contains a legal move absent from the authored battler slots."));
			return false;
		}
		if (OutCandidates.Count < 1 || OutCandidates.Count > 4)
		{
			OutError = MakePolicyError(
				EBattleSelectionErrorCode::InvalidOpponentCandidateCount,
				&Request,
				TEXT("Opponent candidate count is outside the bounded Step 1 range."));
			OutError.CandidateCount = OutCandidates.Count;
			return false;
		}
		return true;
	}

	/** Creates the transaction only if selection or queue construction actually draws. */
	class FLazyDecisionSelectionRandom final : public IBattleRandom
	{
	public:
		FLazyDecisionSelectionRandom(IBattleRandom& InParent, const FResolutionId InResolutionId)
			: Parent(InParent)
			, ResolutionId(InResolutionId)
		{
		}

		virtual ~FLazyDecisionSelectionRandom() override
		{
			if (Transaction.IsValid() && !bFinalized)
			{
				Transaction->Rollback();
			}
		}

		virtual bool TryDrawUniform(
			const uint32 InclusiveMinimum,
			const uint32 InclusiveMaximum,
			const FBattleRandomContext& Context,
			FBattleRandomDraw& OutDraw) override
		{
			OutDraw = FBattleRandomDraw();
			if (bFinalized || Context.ResolutionId != ResolutionId)
			{
				bFailed = true;
				return false;
			}
			if (!Transaction.IsValid()
				&& !Parent.TryCreateDecisionSelectionTransaction(ResolutionId, Transaction))
			{
				bFailed = true;
				return false;
			}
			if (!Transaction->TryDrawUniform(
					InclusiveMinimum,
					InclusiveMaximum,
					Context,
					OutDraw))
			{
				bFailed = true;
				return false;
			}
			return true;
		}

		virtual TConstArrayView<FBattleRandomDraw> GetTrace() const override
		{
			return Transaction.IsValid()
				? Transaction->GetTrace()
				: TConstArrayView<FBattleRandomDraw>();
		}

		virtual bool TryCreateTransaction(
			FResolutionId,
			FActionId,
			TUniquePtr<IBattleRandomTransaction>& OutTransaction) override
		{
			OutTransaction.Reset();
			return false;
		}

		bool TryCommit(EBattleRandomTransactionCommitError& OutError)
		{
			OutError = EBattleRandomTransactionCommitError::None;
			if (bFinalized || bFailed)
			{
				OutError = EBattleRandomTransactionCommitError::StagedDrawRejected;
				return false;
			}
			bFinalized = true;
			return !Transaction.IsValid()
				|| Transaction->TryCommit(Parent, ResolutionId, OutError);
		}

		[[nodiscard]] bool HasFailed() const { return bFailed; }
		[[nodiscard]] bool HasTransaction() const { return Transaction.IsValid(); }

	private:
		IBattleRandom& Parent;
		FResolutionId ResolutionId;
		TUniquePtr<IBattleDecisionSelectionRandomTransaction> Transaction;
		bool bFailed = false;
		bool bFinalized = false;
	};

	struct FOpponentCommitIdentity
	{
		uint64 StateVersion = 0;
		uint64 NextResolutionId = 0;
		uint64 NextActionId = 0;
		uint64 NextEventOrdinal = 0;
		uint64 NextTriggerReentrancyToken = 0;
		int32 ResolutionCount = 0;
		int32 EventCount = 0;
		int32 SubmittedDecisionCount = 0;
		int32 AcceptedSelectionCount = 0;
		int32 LockedActionCount = 0;
		int32 RandomTraceCount = 0;
		int32 DecisionOwnerIndex = INDEX_NONE;
		int32 DecisionActorOffset = 0;
		UPTRINT RandomIdentity = 0;
		FBattleDecisionRequest Request;
		FBattleDecision AcceptedPlayerDecision;
	};

	bool TryCaptureCommitIdentity(
		const FBattleEngineState& State,
		const FBattleDecisionRequest& Request,
		FOpponentCommitIdentity& OutIdentity)
	{
		OutIdentity = FOpponentCommitIdentity();
		if (!State.Random.IsValid()
			|| State.AcceptedSelections.Num() != 1
			|| State.PendingDecisionRequests.Num() != 1
			|| !State.PendingDecision.IsSet())
		{
			return false;
		}
		OutIdentity.StateVersion = State.StateVersion;
		OutIdentity.NextResolutionId = State.NextResolutionId;
		OutIdentity.NextActionId = State.NextActionId;
		OutIdentity.NextEventOrdinal = State.NextEventOrdinal;
		OutIdentity.NextTriggerReentrancyToken = State.NextTriggerReentrancyToken;
		OutIdentity.ResolutionCount = State.Resolutions.Num();
		OutIdentity.EventCount = State.OrderedEvents.Num();
		OutIdentity.SubmittedDecisionCount = State.SubmittedDecisions.Num();
		OutIdentity.AcceptedSelectionCount = State.AcceptedSelections.Num();
		OutIdentity.LockedActionCount = State.LockedActions.Num();
		OutIdentity.RandomTraceCount = State.Random->GetTrace().Num();
		OutIdentity.DecisionOwnerIndex = State.CurrentDecisionOwnerIndex;
		OutIdentity.DecisionActorOffset = State.CurrentDecisionActorOffset;
		OutIdentity.RandomIdentity = reinterpret_cast<UPTRINT>(State.Random.Get());
		OutIdentity.Request = Request;
		OutIdentity.AcceptedPlayerDecision = State.AcceptedSelections[0];
		return true;
	}

	bool IsCommitIdentityCurrent(
		const FBattleEngineState& State,
		const FOpponentCommitIdentity& Identity)
	{
		const int32 TraceCount = State.Random.IsValid()
			? State.Random->GetTrace().Num()
			: INDEX_NONE;
		return State.Phase == EBattlePhase::Selecting
			&& State.StateVersion == Identity.StateVersion
			&& State.NextResolutionId == Identity.NextResolutionId
			&& State.NextActionId == Identity.NextActionId
			&& State.NextEventOrdinal == Identity.NextEventOrdinal
			&& State.NextTriggerReentrancyToken == Identity.NextTriggerReentrancyToken
			&& State.Resolutions.Num() == Identity.ResolutionCount
			&& State.OrderedEvents.Num() == Identity.EventCount
			&& State.SubmittedDecisions.Num() == Identity.SubmittedDecisionCount
			&& State.AcceptedSelections.Num() == Identity.AcceptedSelectionCount
			&& State.LockedActions.Num() == Identity.LockedActionCount
			&& TraceCount == Identity.RandomTraceCount
			&& State.CurrentDecisionOwnerIndex == Identity.DecisionOwnerIndex
			&& State.CurrentDecisionActorOffset == Identity.DecisionActorOffset
			&& reinterpret_cast<UPTRINT>(State.Random.Get()) == Identity.RandomIdentity
			&& State.PendingDecisionRequests.Num() == 1
			&& State.PendingDecision.IsSet()
			&& AreBattleDecisionRequestsExactlyEqual(
				State.PendingDecisionRequests[0],
				Identity.Request)
			&& AreBattleDecisionRequestsExactlyEqual(
				State.PendingDecision.GetValue(),
				Identity.Request)
			&& AreDecisionsExactlyEqual(
				State.AcceptedSelections[0],
				Identity.AcceptedPlayerDecision);
	}

	bool IsAcceptedPlayerDecisionValid(const FBattleEngineState& State)
	{
		if (State.AcceptedSelections.Num() != 1)
		{
			return false;
		}
		const FBattleDecision& Decision = State.AcceptedSelections[0];
		const FBattleTrainerState* Trainer = State.FindTrainer(
			Decision.GetDecisionOwnerTrainerId());
		const FBattleTrainerEncounterPolicy* Policy = Trainer != nullptr
			? State.CompiledEncounterPolicies.FindTrainerPolicy(Trainer->TrainerId)
			: nullptr;
		const EBattleActionKind ActionKind = Decision.GetActionKind();
		return Decision.IsValid()
			// Run, Bag, and voluntary Switch lock the opponent's Fight action here.
			&& (ActionKind == EBattleActionKind::Fight
				|| ActionKind == EBattleActionKind::Run
				|| ActionKind == EBattleActionKind::Bag
				|| ActionKind == EBattleActionKind::Switch)
			&& Trainer != nullptr
			&& Policy != nullptr
			&& Trainer->Side == EBattleSide::Player
			&& Trainer->Role == EBattleTrainerRole::Player
			&& Trainer->Controller == EBattleDecisionController::Human
			&& Policy->Side == EBattleSide::Player
			&& Policy->Role == EBattleTrainerRole::Player
			&& Policy->Controller == EBattleDecisionController::Human;
	}

	bool TryBuildPolicyEvents(
		const FBattleEngineState& State,
		const FBattleDecisionRequest& Request,
		const FBattleDecision& Decision,
		const FResolutionId ResolutionId,
		const FBattleQueuePreparationResult& Queue,
		TArray<FBattleEvent>& OutEvents,
		uint64& OutNextEventOrdinal,
		FBattleSelectionError& OutError)
	{
		OutEvents.Reset();
		OutNextEventOrdinal = State.NextEventOrdinal;
		OutError.Reset();
		FBattleEventSource Source = SourceFromRequest(State, &Request, &Decision);
		Source.DefinitionId = Decision.GetMoveId().GetDefinitionId();

		FBattleEventSpec SelectedSpec;
		SelectedSpec.BattleId = State.Setup.GetBattleId();
		SelectedSpec.TurnId = State.TurnId;
		SelectedSpec.ResolutionId = ResolutionId;
		SelectedSpec.Type = EBattleEventType::OpponentDecisionSelected;
		SelectedSpec.Cause = EBattleEventCause::Decision;
		SelectedSpec.CauseActionKind = EBattleActionKind::Fight;
		SelectedSpec.Source = Source;
		SelectedSpec.Visibility.Level = EBattleVisibilityLevel::CoreOnly;
		if (Decision.GetActiveTargetId().IsValid())
		{
			const FBattleActivePositionState* TargetPosition = State.FindActivePosition(
				Decision.GetActiveTargetId());
			const FBattleBattlerState* TargetBattler = TargetPosition != nullptr
				? State.FindBattler(TargetPosition->BattlerId)
				: nullptr;
			if (TargetPosition == nullptr
				|| TargetBattler == nullptr
				|| TargetPosition->ActiveSlotId.GetSide() == Request.GetActingSlotId().GetSide())
			{
				OutError = MakePolicyError(
					EBattleSelectionErrorCode::OpponentPolicyIllegalTarget,
					&Request,
					TEXT("The selected explicit target is not a current opponent battler."));
				OutError.MoveId = Decision.GetMoveId();
				return false;
			}
			FBattleEventTarget& Target = SelectedSpec.Targets.AddDefaulted_GetRef();
			Target.TrainerId = TargetBattler->TrainerId;
			Target.BattlerId = TargetBattler->BattlerId;
			Target.ActiveSlotId = TargetPosition->ActiveSlotId;
		}

		FBattleEvent Event;
		if (!TryCreateEventWithLocalOrdinal(
				OutNextEventOrdinal,
				MoveTemp(SelectedSpec),
				Event))
		{
			OutError = MakePolicyError(
				EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
				&Request,
				TEXT("OpponentDecisionSelected event construction failed."));
			return false;
		}
		OutEvents.Add(MoveTemp(Event));

		FBattleEventSpec AcceptedSpec;
		AcceptedSpec.BattleId = State.Setup.GetBattleId();
		AcceptedSpec.TurnId = State.TurnId;
		AcceptedSpec.ResolutionId = ResolutionId;
		AcceptedSpec.Type = EBattleEventType::DecisionAccepted;
		AcceptedSpec.Cause = EBattleEventCause::Decision;
		AcceptedSpec.CauseActionKind = EBattleActionKind::Fight;
		AcceptedSpec.Source = SourceFromRequest(State, &Request, &Decision);
		AcceptedSpec.Visibility.Level = EBattleVisibilityLevel::Public;
		if (!TryCreateEventWithLocalOrdinal(
				OutNextEventOrdinal,
				MoveTemp(AcceptedSpec),
				Event))
		{
			OutError = MakePolicyError(
				EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
				&Request,
				TEXT("DecisionAccepted event construction failed."));
			return false;
		}
		OutEvents.Add(MoveTemp(Event));

		for (const FBattleEvent& PreparedEvent : Queue.PreLockEvents)
		{
			if (!TryReissueEventWithLocalOrdinal(
					OutNextEventOrdinal,
					PreparedEvent,
					Event))
			{
				OutError = MakePolicyError(
					EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
					&Request,
					TEXT("A prepared queue event could not be assigned its final ordinal."));
				return false;
			}
			OutEvents.Add(MoveTemp(Event));
		}
		for (const FBattleLockedActionState& Action : Queue.LockedActions)
		{
			if (!TryMakeActionOrderLockedEventWithLocalOrdinal(
					State,
					OutNextEventOrdinal,
					ResolutionId,
					Action,
					Queue.bReverseSpeed,
					Event))
			{
				OutError = MakePolicyError(
					EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
					&Request,
					TEXT("An ActionOrderLocked event could not be prepared."));
				return false;
			}
			OutEvents.Add(MoveTemp(Event));
		}
		return true;
	}
}

FBattleOpponentPolicyResult FBattleEngine::RunSingleOpponentUniformPolicy()
{
	using namespace BattleEngineOpponentPolicyPrivate;
	check(State.IsValid());

	TOptional<FBattleDecision> AcceptedPlayerDecisionAtCall;
	for (int32 Attempt = 0; Attempt < 2; ++Attempt)
	{
		if (State->Phase != EBattlePhase::Selecting
			|| State->PendingDecisionRequests.IsEmpty())
		{
			return FBattleOpponentPolicyResult::MakeNoDecisionRequired();
		}

		const FBattleDecisionRequest Request = State->PendingDecisionRequests.Num() == 1
			? State->PendingDecisionRequests[0]
			: FBattleDecisionRequest();
		auto Fail = [&Request](
			const EBattleSelectionErrorCode Code,
			const FString& Diagnostic)
		{
			return FBattleOpponentPolicyResult::MakeFailed(
				MakePolicyError(Code, Request.IsValid() ? &Request : nullptr, Diagnostic));
		};
		if (!Request.IsValid()
			|| State->PendingDecisionRequests.Num() != 1
			|| !State->PendingDecision.IsSet()
			|| !AreBattleDecisionRequestsExactlyEqual(
				State->PendingDecision.GetValue(),
				Request)
			|| State->Format != EBattleFormat::Single
			|| State->AcceptedSelections.Num() != 1)
		{
			return Fail(
				EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
				TEXT("The selecting-phase Singles opponent preconditions are not satisfied."));
		}
		if (AcceptedPlayerDecisionAtCall.IsSet()
			&& !AreDecisionsExactlyEqual(
				State->AcceptedSelections[0],
				AcceptedPlayerDecisionAtCall.GetValue()))
		{
			return Fail(
				EBattleSelectionErrorCode::OpponentPolicyStale,
				TEXT("The accepted player decision changed before the bounded retry."));
		}
		if (!IsAcceptedPlayerDecisionValid(*State))
		{
			return Fail(
				EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
				TEXT("The accepted player decision is not valid for the Singles opponent policy."));
		}
		if (!AcceptedPlayerDecisionAtCall.IsSet())
		{
			AcceptedPlayerDecisionAtCall = State->AcceptedSelections[0];
		}

		const FBattleTrainerState* Trainer = State->FindTrainer(
			Request.GetDecisionOwnerTrainerId());
		const FBattleTrainerEncounterPolicy* Policy = Trainer != nullptr
			? State->CompiledEncounterPolicies.FindTrainerPolicy(Trainer->TrainerId)
			: nullptr;
		const FBattleBattlerState* Battler = State->FindBattler(Request.GetActingBattlerId());
		const FBattleActivePositionState* Active = State->FindActivePosition(
			Request.GetActingSlotId());
		if (Trainer == nullptr
			|| Policy == nullptr
			|| Trainer->Side != EBattleSide::Opponent
			|| Trainer->Role != EBattleTrainerRole::Opponent
			|| Trainer->Controller != EBattleDecisionController::EnemyAI
			|| Policy->Side != EBattleSide::Opponent
			|| Policy->Role != EBattleTrainerRole::Opponent
			|| Policy->Controller != EBattleDecisionController::EnemyAI)
		{
			return Fail(
				EBattleSelectionErrorCode::OpponentPolicyWrongOwner,
				TEXT("The current request is not owned by the Singles Enemy-AI opponent."));
		}
		if (Battler == nullptr
			|| Active == nullptr
			|| Battler->TrainerId != Trainer->TrainerId
			|| Active->TrainerId != Trainer->TrainerId
			|| Active->BattlerId != Battler->BattlerId)
		{
			return Fail(
				EBattleSelectionErrorCode::OpponentPolicyWrongOwner,
				TEXT("The opponent request actor and active slot do not share the request owner."));
		}

		const FBattleSnapshot OpponentSnapshot = BuildSnapshot(&Trainer->TrainerId);
		const FBattleObservedBattler* ObservedBattler =
			OpponentSnapshot.FindObservedBattler(Request.GetActingBattlerId());
		if (!OpponentSnapshot.IsValid()
			|| !OpponentSnapshot.IsObserverFiltered()
			|| OpponentSnapshot.GetObserverTrainerId() != Trainer->TrainerId
			|| ObservedBattler == nullptr
			|| ObservedBattler->TrainerId != Trainer->TrainerId
			|| OpponentSnapshot.GetPendingDecisionRequests().Num() != 1
			|| !AreBattleDecisionRequestsExactlyEqual(
				OpponentSnapshot.GetPendingDecisionRequests()[0],
				Request))
		{
			return Fail(
				EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
				TEXT("The opponent-filtered snapshot did not preserve the exact current request."));
		}

		FOpponentCandidateSet Candidates;
		FBattleSelectionError Error;
		if (!TryBuildOpponentCandidates(*ObservedBattler, Request, Candidates, Error))
		{
			return FBattleOpponentPolicyResult::MakeFailed(Error);
		}

		FOpponentCommitIdentity Identity;
		FResolutionId ResolutionId;
		if (!TryCaptureCommitIdentity(*State, Request, Identity)
			|| State->NextResolutionId == TNumericLimits<uint64>::Max()
			|| !FResolutionId::TryCreate(State->NextResolutionId, ResolutionId))
		{
			return Fail(
				EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
				TEXT("The opponent operation identity or resolution counter is invalid."));
		}

		FLazyDecisionSelectionRandom StagingRandom(*State->Random, ResolutionId);
		int32 SelectedIndex = 0;
		if (Candidates.Count > 1)
		{
			FBattleRandomContext Context;
			Context.BattleId = State->Setup.GetBattleId();
			Context.TurnId = State->TurnId;
			Context.ResolutionId = ResolutionId;
			Context.RulePurpose = GetSelectionRulePurpose();
			FBattleRandomDraw Draw;
			if (!StagingRandom.TryDrawUniform(
					0,
					static_cast<uint32>(Candidates.Count - 1),
					Context,
					Draw))
			{
				return Fail(
					EBattleSelectionErrorCode::OpponentPolicyRandomFailure,
					TEXT("The bounded opponent selection draw failed."));
			}
			SelectedIndex = static_cast<int32>(Draw.Result);
		}
		const FBattleDecision SelectedDecision = Candidates.Values[SelectedIndex];

		FBattleRejection Rejection;
		if (!Request.Allows(SelectedDecision, Rejection)
			|| Trainer->ActionAllowance.RemainingActions < 1
			|| State->AcceptedSelections.ContainsByPredicate(
				[&SelectedDecision](const FBattleDecision& Existing)
				{
					return Existing.GetDecisionOwnerTrainerId()
						== SelectedDecision.GetDecisionOwnerTrainerId();
				}))
		{
			Error = MakePolicyError(
				Rejection.Reason == EBattleRejectionReason::IllegalTarget
					? EBattleSelectionErrorCode::OpponentPolicyIllegalTarget
					: EBattleSelectionErrorCode::OpponentPolicyRejected,
				&Request,
				TEXT("The selected opponent decision failed final combined-selection validation."));
			Error.MoveId = SelectedDecision.GetMoveId();
			Error.RejectionReason = Rejection.Reason;
			return FBattleOpponentPolicyResult::MakeFailed(Error);
		}

		TArray<FBattleDecision> AllSelections = State->AcceptedSelections;
		AllSelections.Add(SelectedDecision);
		FBattleQueuePreparationResult Queue;
		if (!TryPrepareLockedActions(
				*State,
				AllSelections,
				ResolutionId,
				StagingRandom,
				Queue))
		{
			return Fail(
				StagingRandom.HasFailed()
					? EBattleSelectionErrorCode::OpponentPolicyRandomFailure
					: EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
				TEXT("The selected opponent decision could not prepare the locked queue."));
		}

		int32 NextOwnerIndex = State->CurrentDecisionOwnerIndex;
		int32 NextActorOffset = State->CurrentDecisionActorOffset + 1;
		if (!State->DecisionOwnerSequence.IsValidIndex(NextOwnerIndex)
			|| NextActorOffset < State->DecisionOwnerSequence[NextOwnerIndex].Actors.Num())
		{
			return Fail(
				EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
				TEXT("The bounded Singles opponent request is not the final decision actor."));
		}
		++NextOwnerIndex;
		NextActorOffset = 0;
		if (State->DecisionOwnerSequence.IsValidIndex(NextOwnerIndex))
		{
			return Fail(
				EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
				TEXT("A later decision owner exists beyond the bounded Singles opponent."));
		}

		TArray<FBattleEvent> Events;
		uint64 NextEventOrdinal = 0;
		if (!TryBuildPolicyEvents(
				*State,
				Request,
				SelectedDecision,
				ResolutionId,
				Queue,
				Events,
				NextEventOrdinal,
				Error))
		{
			return FBattleOpponentPolicyResult::MakeFailed(Error);
		}

		const uint64 AfterStateVersion = State->StateVersion + 1;
		if (AfterStateVersion == 0)
		{
			return Fail(
				EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
				TEXT("The state version cannot advance."));
		}
		FBattleResolutionSpec ResolutionSpec;
		ResolutionSpec.ResolutionId = ResolutionId;
		ResolutionSpec.BeforeStateVersion = State->StateVersion;
		ResolutionSpec.AfterStateVersion = AfterStateVersion;
		ResolutionSpec.bAccepted = true;
		ResolutionSpec.Events = Events;
		FBattleResolution Resolution;
		if (!FBattleResolution::TryCreate(ResolutionSpec, Resolution))
		{
			return Fail(
				EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
				TEXT("The complete opponent resolution could not be prepared."));
		}

		State->SubmittedDecisions.Reserve(State->SubmittedDecisions.Num() + 1);
		State->AcceptedSelections.Reserve(State->AcceptedSelections.Num() + 1);
		State->Resolutions.Reserve(State->Resolutions.Num() + 1);
		State->OrderedEvents.Reserve(State->OrderedEvents.Num() + Events.Num());

		if (!IsCommitIdentityCurrent(*State, Identity))
		{
			if (Attempt == 0)
			{
				continue;
			}
			return Fail(
				EBattleSelectionErrorCode::OpponentPolicyStale,
				TEXT("The opponent request changed during both bounded attempts."));
		}

		EBattleRandomTransactionCommitError CommitError =
			EBattleRandomTransactionCommitError::None;
		if (!StagingRandom.TryCommit(CommitError))
		{
			const bool bStale = CommitError
				== EBattleRandomTransactionCommitError::ParentIdentityMismatch
				|| CommitError == EBattleRandomTransactionCommitError::ParentPositionMismatch;
			if (bStale && Attempt == 0)
			{
				continue;
			}
			return Fail(
				bStale
					? EBattleSelectionErrorCode::OpponentPolicyStale
					: EBattleSelectionErrorCode::OpponentPolicyRandomFailure,
				TEXT("The decision-selection RNG transaction could not commit."));
		}

		ApplyLockedActionPreparation(*State, Queue, false);
		State->SubmittedDecisions.Add(SelectedDecision);
		State->AcceptedSelections.Add(SelectedDecision);
		State->StateVersion = AfterStateVersion;
		State->CurrentDecisionOwnerIndex = NextOwnerIndex;
		State->CurrentDecisionActorOffset = NextActorOffset;
		State->PendingDecisionRequests.Reset();
		State->PendingDecision.Reset();
		State->LockedActions = Queue.LockedActions;
		State->bLockedOrderReversesSpeed = Queue.bReverseSpeed;
		State->CurrentLockedActionIndex = 0;
		State->NextActionId = Queue.NextActionIdAfterLock;
		State->NextEventOrdinal = NextEventOrdinal;
		++State->NextResolutionId;
		State->Phase = EBattlePhase::Locked;
		State->AppendResolution(Resolution);

		EBattleStateValidationError StateError = EBattleStateValidationError::None;
		const bool bStateValid = State->ValidateInvariants(StateError);
		check(bStateValid);
		return FBattleOpponentPolicyResult::MakeAccepted(Resolution);
	}

	return FBattleOpponentPolicyResult::MakeFailed(
		EBattleSelectionErrorCode::OpponentPolicyStale);
}
