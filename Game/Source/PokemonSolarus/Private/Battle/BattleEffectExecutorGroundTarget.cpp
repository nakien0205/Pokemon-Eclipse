#include "BattleEffectExecutorContext.h"

#include "Battle/BattleAbility.h"
#include "BattleEffectiveTypes.h"
#include "BattleForcedGrounding.h"
#include "BattleHitControl.h"
#include "BattleIngrain.h"
#include "Battle/BattleState.h"
#include "Battle/BattleVolatile.h"

// Smack Down: a target that is off the ground comes down and stays down until it leaves the
// field. One caught in the air by Fly or Bounce also loses the rest of that move. A Substitute
// that took the hit protects the target.

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryCanGroundTarget(
		const FBattleResolvedTarget& Target,
		bool& bOutCanGround) const
	{
		bOutCanGround = false;
		const FBattleBattlerState* Battler = Target.GetKind() == EBattleResolvedTargetKind::Battler
			? FindBattler(Target.GetBattler().BattlerId) : nullptr;
		const FBattleSpeciesFormDefinition* Species = Battler != nullptr
			? State.Catalog.FindSpeciesForm(Battler->SpeciesFormId) : nullptr;
		if (Species == nullptr)
		{
			return false;
		}
		if (Battler->CurrentHP <= 0 || Battler->bFainted
			|| HasVolatile(*Battler, FBattleVolatileRules::GetSubstituteId())
			|| SubstituteProtectedTargets.Contains(Battler->BattlerId))
		{
			return true;
		}
		const bool bInTheAir = HasVolatile(
			*Battler, FBattleVolatileRules::GetFlySemiInvulnerableId());
		const bool bHasAirborneVolatile = BattleHitControl::HasAirborneVolatile(*Battler);
		const bool bFloats = !BattleIngrain::IsRooted(*Battler)
			&& !BattleForcedGrounding::IsGravityActive(Field)
			&& (FBattleEffectiveTypes::Resolve(*Species, *Battler).Has(EPokemonType::Flying)
				|| FBattleAbilityRules::IsLevitateAirborne(
					Battler->AbilityId, Battler->bAbilitySuppressed));
		bOutCanGround = bInTheAir
			|| bHasAirborneVolatile
			|| (bFloats && !BattleForcedGrounding::IsSmackedDown(*Battler));
		return true;
	}

	FBattleEffectHookResult FStateExecutionContext::ApplyGroundTarget(
		const FBattleResolvedTarget& Target)
	{
		FBattleBattlerState* Battler = Target.GetKind() == EBattleResolvedTargetKind::Battler
			? FindMutableBattler(Target.GetBattler().BattlerId) : nullptr;
		if (Battler == nullptr)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (HasVolatile(*Battler, FBattleVolatileRules::GetFlySemiInvulnerableId())
			&& !TryLandTarget(*Battler))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (!TryRemoveAirborneVolatiles(*Battler, EBattleEventCause::Rule))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (BattleForcedGrounding::IsSmackedDown(*Battler))
		{
			// Knocked out of a later Fly or Bounce: the marker is already there.
			FBattleEffectHookResult Result = Applied();
			Result.bStateMutated = true;
			Result.bPublishedOwnEvents = true;
			return Result;
		}
		return ApplyMarkerVolatile(BattleForcedGrounding::GetSmackDownId(), Target);
	}

	bool FStateExecutionContext::TryLandTarget(FBattleBattlerState& Battler)
	{
		for (const FConditionId& Id : FBattleVolatileRules::GetChargeStateIds())
		{
			if (!HasVolatile(Battler, Id))
			{
				continue;
			}
			if (!TryCleanupVolatile(Battler, Id, EBattleTriggerCleanupReason::Removal))
			{
				return false;
			}
			Battler.Volatiles.RemoveAll([&Id](const FBattleConditionState& Condition)
				{
					return Condition.ConditionId == Id;
				});
		}
		// A locked second turn would only start the charge again, so its action is canceled.
		ReleaseCanceledBattlerIds.AddUnique(Battler.BattlerId);
		return true;
	}

	FBattleEffectHookResult FStateExecutionContext::ApplyMarkerVolatile(
		const FConditionId& MarkerId,
		const FBattleResolvedTarget& Target)
	{
		FBattleBattlerState* Battler = Target.GetKind() == EBattleResolvedTargetKind::Battler
			? FindMutableBattler(Target.GetBattler().BattlerId) : nullptr;
		const FBattleConditionDefinition* Definition = State.Catalog.FindCondition(MarkerId);
		FBattleEventTarget EventTarget;
		if (ExecutionResult == nullptr || Battler == nullptr || Definition == nullptr
			|| Definition->Kind != EBattleConditionKind::Volatile
			|| HasVolatile(*Battler, MarkerId)
			|| !TryBuildEventTarget(Target, EventTarget))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleConditionState Marker;
		Marker.ConditionId = MarkerId;
		Marker.CreationOrdinal = NextConditionCreationOrdinal++;
		Marker.SourceBattlerId = Request.UserBattlerId;
		Battler->Volatiles.Add(MoveTemp(Marker));

		FBattleEffectExecutionEvent& Event = ExecutionResult->Events.AddDefaulted_GetRef();
		Event.Type = EBattleEventType::StatusChanged;
		Event.Cause = EBattleEventCause::Move;
		Event.Outcome = EBattleEffectExecutionOutcome::Applied;
		Event.Targets.Add(MoveTemp(EventTarget));
		Event.NumericBefore = 0;
		Event.NumericAfter = 1;
		Event.NumericDelta = 1;
		Event.AffectedConditionId = MarkerId;
		FBattleEffectHookResult Result = Applied();
		Result.bStateMutated = true;
		Result.bPublishedOwnEvents = true;
		return Result;
	}
}
