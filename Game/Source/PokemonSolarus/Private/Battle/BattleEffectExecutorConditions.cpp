#include "BattleEffectExecutorContext.h"

#include "BattleChargeTurnEffects.h"
#include "BattleForcedGrounding.h"
#include "BattleGuardsAndStates.h"
#include "BattleHitControl.h"
#include "BattleSleepAndCountdowns.h"

#include "Battle/BattleAbility.h"
#include "Battle/BattleActionQueue.h"
#include "BattleCrashDamage.h"
#include "BattleEffectiveTypes.h"
#include "BattleEntryHazardPrevention.h"
#include "Battle/BattleFieldSideConditions.h"
#include "Battle/BattleItem.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleMoveHitRules.h"
#include "Battle/BattleMoveWeatherRules.h"
#include "Battle/BattleState.h"
#include "Battle/BattleVolatile.h"
#include "BattleMoveRedirection.h"
#include "Math/NumericLimits.h"

namespace BattleEffectExecutorPrivate
{
	bool TryAddRandomEvent(
		IBattleEffectExecutionContext& Context,
		FBattleEffectExecutionResult& Result,
		const FBattleResolvedTarget& Target,
		const FBattleRandomDraw& Draw,
		EBattleEffectExecutionOutcome Outcome,
		const TOptional<uint16>& HitIndex);

	enum class EConditionPresence : uint8
	{
		Invalid,
		Absent,
		Present
	};

	EConditionPresence ResolveConditionPresence(
		const FBattleConditionDefinition* Definition,
		const FConditionId& ConditionId,
		const FBattleResolvedTarget& Target,
		const TArray<FBattleBattlerState>& Battlers,
		const TArray<FBattleSideState>& Sides,
		const FBattleFieldState& Field)
	{
		if (Definition == nullptr
			|| !ConditionId.IsValid()
			|| Definition->Id != ConditionId
			|| !Target.IsValid())
		{
			return EConditionPresence::Invalid;
		}

		if (Target.GetKind() == EBattleResolvedTargetKind::Battler)
		{
			const FBattleBattlerState* Battler = Battlers.FindByPredicate(
				[&Target](const FBattleBattlerState& Entry)
				{
					return Entry.BattlerId == Target.GetBattler().BattlerId;
				});
			if (Battler == nullptr)
			{
				return EConditionPresence::Invalid;
			}
			const bool bMajorStatus = Battler->MajorStatusId == ConditionId;
			const bool bVolatile = Battler->Volatiles.ContainsByPredicate(
				[&ConditionId](const FBattleConditionState& Existing)
				{
					return Existing.ConditionId == ConditionId;
				});
			if (Definition->Kind == EBattleConditionKind::MajorStatus)
			{
				return bVolatile
					? EConditionPresence::Invalid
					: bMajorStatus
						? EConditionPresence::Present
						: EConditionPresence::Absent;
			}
			if (Definition->Kind == EBattleConditionKind::Volatile)
			{
				return bMajorStatus
					? EConditionPresence::Invalid
					: bVolatile
						? EConditionPresence::Present
						: EConditionPresence::Absent;
			}
			return EConditionPresence::Invalid;
		}

		if (Target.GetKind() == EBattleResolvedTargetKind::Side)
		{
			const FBattleSideState* Side = Sides.FindByPredicate(
				[&Target](const FBattleSideState& Entry)
				{
					return Entry.Side == Target.GetSide();
				});
			if (Side == nullptr)
			{
				return EConditionPresence::Invalid;
			}
			const bool bHazard = Side->Hazards.ContainsByPredicate(
				[&ConditionId](const FBattleConditionState& Existing)
				{
					return Existing.ConditionId == ConditionId;
				});
			const bool bSideCondition = Side->Conditions.ContainsByPredicate(
				[&ConditionId](const FBattleConditionState& Existing)
				{
					return Existing.ConditionId == ConditionId;
				});
			if (Definition->Kind == EBattleConditionKind::Hazard)
			{
				return bSideCondition
					? EConditionPresence::Invalid
					: bHazard
						? EConditionPresence::Present
						: EConditionPresence::Absent;
			}
			if (Definition->Kind == EBattleConditionKind::Screen
				|| Definition->Kind == EBattleConditionKind::SideCondition)
			{
				return bHazard
					? EConditionPresence::Invalid
					: bSideCondition
						? EConditionPresence::Present
						: EConditionPresence::Absent;
			}
			return EConditionPresence::Invalid;
		}

		if (Target.GetKind() == EBattleResolvedTargetKind::Field)
		{
			const bool bWeather = Field.Weather.IsSet()
				&& Field.Weather.GetValue().ConditionId == ConditionId;
			const bool bTerrain = Field.Terrain.IsSet()
				&& Field.Terrain.GetValue().ConditionId == ConditionId;
			const bool bRoom = Field.Rooms.ContainsByPredicate(
				[&ConditionId](const FBattleConditionState& Existing)
				{
					return Existing.ConditionId == ConditionId;
				});
			const bool bOtherFieldEffect = Field.Effects.ContainsByPredicate(
				[&ConditionId](const FBattleConditionState& Existing)
				{
					return Existing.ConditionId == ConditionId;
				});
			if (Definition->Kind == EBattleConditionKind::Weather)
			{
				return bTerrain || bRoom || bOtherFieldEffect
					? EConditionPresence::Invalid
					: bWeather
						? EConditionPresence::Present
						: EConditionPresence::Absent;
			}
			if (Definition->Kind == EBattleConditionKind::Terrain)
			{
				return bWeather || bRoom || bOtherFieldEffect
					? EConditionPresence::Invalid
					: bTerrain
						? EConditionPresence::Present
						: EConditionPresence::Absent;
			}
			if (Definition->Kind == EBattleConditionKind::Room)
			{
				return bWeather || bTerrain || bOtherFieldEffect
					? EConditionPresence::Invalid
					: bRoom
						? EConditionPresence::Present
						: EConditionPresence::Absent;
			}
			if (Definition->Kind == EBattleConditionKind::FieldEffect)
			{
				return bWeather || bTerrain || bRoom
					? EConditionPresence::Invalid
					: bOtherFieldEffect
						? EConditionPresence::Present
						: EConditionPresence::Absent;
			}
		}
		return EConditionPresence::Invalid;
	}

	bool IsOptionalAbsentRemoval(const FBattleMoveEffectDescriptor& Effect)
	{
		return Effect.Kind == EBattleMoveEffectKind::RemoveCondition
			&& EnumHasAllFlags(
				Effect.Flags,
				EBattleMoveEffectFlags::OptionalIfAbsent);
	}

	FBattleEffectHookResult FStateExecutionContext::CheckReachability(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target)
	{
		if (Target.GetKind() != EBattleResolvedTargetKind::Battler)
		{
			return Applied();
		}
		const FBattleBattlerTarget& BattlerTarget = Target.GetBattler();
		const FBattleActivePositionState* Position = State.FindActivePosition(
			BattlerTarget.ActiveSlotId);
		const FBattleBattlerState* Battler = FindBattler(BattlerTarget.BattlerId);
		if (Position == nullptr
			|| !Position->bAvailable
			|| Position->BattlerId != BattlerTarget.BattlerId
			|| Battler == nullptr
			|| Battler->CurrentHP <= 0
			|| Battler->bFainted
			|| Battler->bCaptured
			|| Battler->bRemoved)
		{
			return Outcome(EBattleEffectExecutionOutcome::Unreachable);
		}
		FBattleFlyReachabilityFacts Facts;
		const FConditionId SemiInvulnerableState =
			GetActiveSemiInvulnerableState(Battler->BattlerId);
		Facts.bTargetFlySemiInvulnerable = SemiInvulnerableState.IsValid();
		FBattleVolatileRules::GetSemiInvulnerableMoveReach(
			SemiInvulnerableState,
			Move.Flags,
			Facts.bMoveReachesFlyTarget,
			Facts.bMoveDoublesPowerAgainstFlyTarget);
		if (Facts.bTargetFlySemiInvulnerable
			&& EnumHasAllFlags(
				Move.Flags,
				EBattleMoveFlags::PoisonTypeUserBypassesSemiInvulnerabilityAndAccuracy))
		{
			FBattleMoveUserHitQualifiers Qualifiers;
			if (!TryResolveMoveUserHitQualifiers(Move, Qualifiers))
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			Facts.bMoveReachesFlyTarget |= Qualifiers.bBypassSemiInvulnerability;
		}
		const FBattleBattlerState* MoveUser = FindBattler(Request.UserBattlerId);
		if (Facts.bTargetFlySemiInvulnerable && MoveUser != nullptr
			&& (FBattleAbilityRules::ShouldNoGuardGuaranteeHit(
					MoveUser->AbilityId, MoveUser->bAbilitySuppressed,
					Battler->AbilityId, Battler->bAbilitySuppressed)
				|| BattleHitControl::IsLockedOnto(*MoveUser, Battler->BattlerId)))
		{
			Facts.bMoveReachesFlyTarget = true;  // No Guard or Lock-On reaches a semi-invulnerable target.
		}
		FBattleFlyReachabilityResult Reachability;
		if (!FBattleVolatileRules::TryResolveFlyReachability(Facts, Reachability))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (!Reachability.bReachable)
		{
			return Outcome(EBattleEffectExecutionOutcome::Unreachable);
		}
		return Applied();
	}

	FBattleEffectHookResult FStateExecutionContext::CheckProtection(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target)
	{
		if (Target.GetKind() != EBattleResolvedTargetKind::Battler)
		{
			return Applied();
		}
		const FBattlerId TargetBattlerId = Target.GetBattler().BattlerId;
		const FActiveSlotId TargetSlotId = Target.GetBattler().ActiveSlotId;
		const bool bBlockedByProtect = EnumHasAllFlags(Move.Flags, EBattleMoveFlags::BlockedByProtect);
		const bool bBypassesProtect = EnumHasAllFlags(Move.Flags, EBattleMoveFlags::BypassesProtect)
			|| EnumHasAllFlags(Move.Flags, EBattleMoveFlags::BreaksProtection);
		if (FBattleVolatileRules::ShouldProtectBlockEffect(
				IsVolatileActiveForPhase(
					TargetBattlerId,
					FBattleVolatileRules::GetProtectId(),
					EBattleTriggerPhase::BeforeHit),
				bBlockedByProtect,
				bBypassesProtect))
		{
			return Outcome(EBattleEffectExecutionOutcome::Protected);
		}
		if (!bBlockedByProtect || bBypassesProtect)
		{
			return Applied();
		}
		int32 ResolvedIntegerPriority = Move.Priority;
		const FBattleLockedActionState* LockedAction = State.LockedActions.FindByPredicate(
			[this](const FBattleLockedActionState& Candidate)
			{
				return Candidate.ActionId == Request.ActionId;
			});
		if (LockedAction != nullptr)
		{
			ResolvedIntegerPriority = LockedAction->OrderKey.MovePriority;
		}
		const EBattleSide TargetSide = TargetSlotId.GetSide();
		bool bQuickGuardActive = false;
		if (!TryIsFieldSideConditionActiveForPhase(
				FBattleFieldSideConditionRules::GetQuickGuardId(),
				TargetSide,
				EBattleTriggerPhase::BeforeHit,
				TargetSlotId,
				bQuickGuardActive))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (FBattleFieldSideConditionRules::ShouldQuickGuardBlockMove(
				bQuickGuardActive, bBlockedByProtect, bBypassesProtect, ResolvedIntegerPriority))
		{
			return Outcome(EBattleEffectExecutionOutcome::Protected);
		}
		bool bWideGuardActive = false;
		if (!TryIsFieldSideConditionActiveForPhase(
				FBattleFieldSideConditionRules::GetWideGuardId(),
				TargetSide,
				EBattleTriggerPhase::BeforeHit,
				TargetSlotId,
				bWideGuardActive))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (FBattleFieldSideConditionRules::ShouldWideGuardBlockMove(
				bWideGuardActive, bBlockedByProtect, bBypassesProtect, Move.TargetClass))
		{
			return Outcome(EBattleEffectExecutionOutcome::Protected);
		}
		return Applied();
	}

	FBattleEffectHookResult FStateExecutionContext::ApplyProtectionBreaking(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target)
	{
		if (!EnumHasAllFlags(Move.Flags, EBattleMoveFlags::BreaksProtection)
			|| Target.GetKind() != EBattleResolvedTargetKind::Battler)
		{
			return Applied();
		}
		if (ExecutionResult == nullptr)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		bool bBrokeAny = false;
		FBattleBattlerState* Battler = FindMutableBattler(
			Target.GetBattler().BattlerId);
		if (Battler != nullptr
			&& IsVolatileActiveForPhase(
				Battler->BattlerId,
				FBattleVolatileRules::GetProtectId(),
				EBattleTriggerPhase::BeforeHit))
		{
			if (!TrySetVolatilePhaseSuppressed(
					Battler->BattlerId,
					FBattleVolatileRules::GetProtectId(),
					EBattleTriggerPhase::BeforeHit,
					true))
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			FBattleEventTarget EventTarget;
			if (!TryBuildEventTarget(Target, EventTarget))
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			FBattleEffectExecutionEvent& Event =
				ExecutionResult->Events.AddDefaulted_GetRef();
			Event.Type = EBattleEventType::StatusChanged;
			Event.Cause = EBattleEventCause::Move;
			Event.Outcome = EBattleEffectExecutionOutcome::Applied;
			Event.Targets.Add(MoveTemp(EventTarget));
			Event.NumericBefore = 1;
			Event.NumericAfter = 0;
			Event.NumericDelta = -1;
			bBrokeAny = true;
		}
		const EBattleSide TargetSide = Target.GetBattler().ActiveSlotId.GetSide();
		FBattleSideState* Side = FindMutableSide(TargetSide);
		if (Side != nullptr)
		{
			const FConditionId GuardIds[] = {
				FBattleFieldSideConditionRules::GetQuickGuardId(),
				FBattleFieldSideConditionRules::GetWideGuardId()
			};
			for (const FConditionId& GuardId : GuardIds)
			{
				const bool bPresent = Side->Conditions.ContainsByPredicate(
					[&GuardId](const FBattleConditionState& Condition)
					{
						return Condition.ConditionId == GuardId;
					});
				if (!bPresent)
				{
					continue;
				}
				if (!TryCleanupFieldSideCondition(
						GuardId, TargetSide, EBattleTriggerCleanupReason::Removal))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				Side->Conditions.RemoveAll(
					[&GuardId](const FBattleConditionState& Condition)
					{
						return Condition.ConditionId == GuardId;
					});
				FBattleResolvedTarget SideTarget;
				FBattleEventTarget SideEventTarget;
				if (!FBattleResolvedTarget::TryCreateSide(TargetSide, SideTarget)
					|| !TryBuildEventTarget(SideTarget, SideEventTarget))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				FBattleEffectExecutionEvent& SideEvent =
					ExecutionResult->Events.AddDefaulted_GetRef();
				SideEvent.Type = EBattleEventType::FieldEffectChanged;
				SideEvent.Cause = EBattleEventCause::Move;
				SideEvent.Outcome = EBattleEffectExecutionOutcome::Applied;
				SideEvent.Targets.Add(MoveTemp(SideEventTarget));
				SideEvent.NumericBefore = 1;
				SideEvent.NumericAfter = 0;
				SideEvent.NumericDelta = -1;
				bBrokeAny = true;
			}
		}
		if (!bBrokeAny)
		{
			return Applied();
		}
		FBattleEffectHookResult Result = Applied();
		Result.bStateMutated = true;
		Result.bPublishedOwnEvents = true;
		Result.NumericBefore = 1;
		Result.NumericAfter = 0;
		Result.NumericDelta = -1;
		return Result;
	}

	bool FStateExecutionContext::TryShouldSkipEffectDescriptor(
		const FBattleMoveEffectDescriptor& Effect,
		bool& OutShouldSkip)
	{
		OutShouldSkip = false;
		if (Effect.Target == EBattleEffectTarget::User && !IsSourceAbleToContinue())
		{
			OutShouldSkip = true;  // Aftermath already knocked the user out.
			return true;
		}
		if (IsGatedByFailedPreviousEffect(Effect)
			|| (EnumHasAnyFlags(Effect.Flags, EBattleMoveEffectFlags::OnlyIfTargetFainted)
				&& !DidMoveFaintTargetWithOpponentLeft()))
		{
			OutShouldSkip = true;
			return true;
		}
		if (EnumHasAllFlags(Effect.Flags, EBattleMoveEffectFlags::OptionalIfPresent))
		{
			const FBattleActivePositionState* Position = State.FindActivePosition(Request.UserSlotId);
			const FBattleBattlerState* User = FindBattler(Request.UserBattlerId);
			const FBattleConditionDefinition* Condition = State.Catalog.FindCondition(Effect.ConditionId);
			if (Effect.Kind != EBattleMoveEffectKind::ApplyCondition
				|| Effect.Target != EBattleEffectTarget::User
				|| Position == nullptr || !Position->bAvailable
				|| Position->BattlerId != Request.UserBattlerId
				|| User == nullptr || User->CurrentHP <= 0
				|| Condition == nullptr || Condition->Kind != EBattleConditionKind::Volatile)
			{
				return false;
			}
			OutShouldSkip = HasVolatile(*User, Effect.ConditionId);
			return true;
		}
		if (BattleChargeTurnEffects::IsChargeTurnEffect(Effect))
		{
			// The release turn starts with the charge still stored, and the effect already ran.
			FMoveId ChargedMoveId;
			OutShouldSkip = TryGetVolatilePayloadMoveId(
					Request.UserBattlerId, FBattleVolatileRules::GetChargingId(), ChargedMoveId)
				&& ChargedMoveId == Request.Move->Id;
			return true;
		}
		if (Effect.Kind != EBattleMoveEffectKind::Charge
			&& Effect.Kind != EBattleMoveEffectKind::SemiInvulnerability)
		{
			return true;
		}
		FMoveId LockedMoveId;
		if (TryGetVolatilePayloadMoveId(
				Request.UserBattlerId,
				FBattleVolatileRules::GetChargingId(),
				LockedMoveId)
			&& LockedMoveId == Request.Move->Id)
		{
			OutShouldSkip = true;
			return true;
		}
		const FBattleBattlerState* User = FindBattler(Request.UserBattlerId);
		if (User == nullptr
			|| HasVolatile(*User, FBattleVolatileRules::GetChargingId()))
		{
			return false;
		}
		if (!EnumHasAllFlags(Request.Move->Flags, EBattleMoveFlags::SkipsChargeInSun))
		{
			return true;
		}
		if (CachedFirstTurnChargeSkip.IsSet())
		{
			OutShouldSkip = CachedFirstTurnChargeSkip.GetValue();
			return true;
		}

		const FConditionId WeatherId = GetWeatherId();
		EBattleFieldSideConditionKind WeatherKind =
			FBattleFieldSideConditionRules::GetKind(WeatherId);
		bool bWeatherTriggerActive = false;
		const bool bCanonicalWeather =
			FBattleFieldSideConditionRules::IsCanonical(WeatherId);
		if (bCanonicalWeather
			&& !TryIsFieldSideConditionActiveForPhase(
				WeatherId,
				TOptional<EBattleSide>(),
				EBattleTriggerPhase::BeforeHit,
				Request.UserSlotId,
				bWeatherTriggerActive))
		{
			return false;
		}
		if (bCanonicalWeather && !bWeatherTriggerActive)
		{
			WeatherKind = EBattleFieldSideConditionKind::None;
		}
		else if (!WeatherId.IsValid())
		{
			WeatherKind = EBattleFieldSideConditionKind::None;
		}

		FBattleMoveWeatherChargeSkipResult ChargeSkip;
		if (!FBattleMoveWeatherRules::TryResolveChargeSkip(
				*Request.Move,
				WeatherKind,
				ChargeSkip))
		{
			return false;
		}
		CachedFirstTurnChargeSkip = ChargeSkip.bShouldSkipCharge;
		OutShouldSkip = ChargeSkip.bShouldSkipCharge;
		return true;
	}

	bool FStateExecutionContext::TryEvaluateMajorStatusEligibility(
		const FConditionId& StatusId,
		const FBattleResolvedTarget& Target,
		const EBattleSide SourceSide,
		const bool bBypassSideProtection,
		const bool bIgnoreLevitate,
		EBattleEffectExecutionOutcome& OutOutcome,
		const bool bReplacesExistingStatus,
		const bool bRecordLevitate)
	{
		OutOutcome = EBattleEffectExecutionOutcome::Invalid;
		if (Target.GetKind() != EBattleResolvedTargetKind::Battler)
		{
			return false;
		}
		const FBattleBattlerState* Battler = FindBattler(Target.GetBattler().BattlerId);
		const FBattleSpeciesFormDefinition* Species = Battler != nullptr
			? State.Catalog.FindSpeciesForm(Battler->SpeciesFormId) : nullptr;
		if (Battler == nullptr || Species == nullptr)
		{
			return false;
		}
		FBattleMajorStatusApplicationFacts Facts;
		Facts.RequestedStatusId = StatusId;
		Facts.ExistingMajorStatusId = bReplacesExistingStatus
			? FConditionId() : Battler->MajorStatusId;
		const FBattleEffectiveTypes Types = FBattleEffectiveTypes::Resolve(*Species, *Battler);
		Facts.PrimaryType = Types.PrimaryType;
		Facts.SecondaryType = Types.SecondaryType;
		bool bTargetGrounded = false;
		bool bLevitateMadeAirborne = false;
		if (!TryIsGrounded(*Battler, bTargetGrounded,
				bIgnoreLevitate, &bLevitateMadeAirborne))
		{
			return false;
		}
		const FConditionId WeatherId = GetWeatherId();
		bool bWeatherTriggerActive = false;
		if (FBattleFieldSideConditionRules::IsCanonical(WeatherId)
			&& !TryIsFieldSideConditionActiveForPhase(
				WeatherId, TOptional<EBattleSide>(),
				EBattleTriggerPhase::BeforeHit,
				Target.GetBattler().ActiveSlotId, bWeatherTriggerActive))
		{
			return false;
		}
		Facts.Prevention.bSunActive = bWeatherTriggerActive
			&& FBattleFieldSideConditionRules::ShouldSunPreventFreeze(WeatherId);
		const FConditionId TerrainId = GetTerrainId();
		bool bTerrainTriggerActive = false;
		if (FBattleFieldSideConditionRules::IsCanonical(TerrainId)
			&& !TryIsFieldSideConditionActiveForPhase(
				TerrainId, TOptional<EBattleSide>(),
				EBattleTriggerPhase::BeforeHit,
				Target.GetBattler().ActiveSlotId, bTerrainTriggerActive))
		{
			return false;
		}
		Facts.Prevention.bTerrainPrevents = bTerrainTriggerActive
			&& FBattleFieldSideConditionRules::ShouldTerrainPreventMajorStatus(
				TerrainId, StatusId, bTargetGrounded);
		bool bSafeguardTriggerActive = false;
		if (!TryIsFieldSideConditionActiveForPhase(
				FBattleFieldSideConditionRules::GetSafeguardId(),
				Target.GetBattler().ActiveSlotId.GetSide(),
				EBattleTriggerPhase::BeforeHit,
				Target.GetBattler().ActiveSlotId, bSafeguardTriggerActive))
		{
			return false;
		}
		Facts.Prevention.bSafeguardPrevents =
			FBattleFieldSideConditionRules::ShouldSafeguardPrevent(
					bSafeguardTriggerActive,
					Target.GetBattler().ActiveSlotId.GetSide() != SourceSide,
					bBypassSideProtection);
		Facts.Prevention.bUproarPrevents =
			StatusId == FBattleMajorStatusRules::GetSleepId()
			&& BattleSleepAndCountdowns::IsUproarActive(ActivePositions, Battlers);
		FBattleMajorStatusApplicationResult Application;
		if (!FBattleMajorStatusRules::TryEvaluateApplication(Facts, Application))
		{
			return false;
		}
		switch (Application.Outcome)
		{
		case EBattleMajorStatusApplicationOutcome::CanApply:
			OutOutcome = EBattleEffectExecutionOutcome::Applied;
			break;
		case EBattleMajorStatusApplicationOutcome::TypeImmune:
			OutOutcome = EBattleEffectExecutionOutcome::Immune;
			break;
		case EBattleMajorStatusApplicationOutcome::Prevented:
			OutOutcome = EBattleEffectExecutionOutcome::Prevented;
			break;
		case EBattleMajorStatusApplicationOutcome::AlreadyHasMajorStatus:
			OutOutcome = EBattleEffectExecutionOutcome::Failed;
			break;
		default:
			return false;
		}
		if (bRecordLevitate && OutOutcome == EBattleEffectExecutionOutcome::Applied
			&& bLevitateMadeAirborne && bTerrainTriggerActive
			&& FBattleFieldSideConditionRules::ShouldTerrainPreventMajorStatus(
				TerrainId, StatusId, true)
			&& !TryRecordLevitateGroundedActivation(*Battler,
				EBattleTriggerPhase::BeforeHit,
				EBattleAbilityItemHookPoint::TypeImmunity))
		{
			return false;
		}
		return true;
	}

	bool FStateExecutionContext::TrySilentlySkipTargetedEffect(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target,
		const bool bBeforeChance,
		bool& OutSkip)
	{
		OutSkip = false;
		if (Target.GetKind() != EBattleResolvedTargetKind::Battler)
		{
			return true;
		}
		if (Effect.Kind == EBattleMoveEffectKind::SplashTargetAllies)
		{
			OutSkip = FindSplashTargets(Target).IsEmpty();
			return true;
		}
		if (Effect.Kind == EBattleMoveEffectKind::GroundTarget)
		{
			bool bCanGround = false;
			const bool bResolved = TryCanGroundTarget(Target, bCanGround);
			OutSkip = !bCanGround;
			return bResolved;
		}
		const bool bSecondary = Effect.ChanceDenominator == 100
			&& Effect.ChanceNumerator >= 1
			&& Effect.ChanceNumerator <= 100;
		if (bBeforeChance && IsSecondaryRemovedBySheerForce(Effect))
		{
			OutSkip = true;  // Sheer Force: the secondary is never rolled.
			return true;
		}
		if (!bBeforeChance && bSecondary
			&& !TryPreventStatusAbilityEffect(Effect, Target, false, OutSkip))
		{
			return false;
		}
		if (!OutSkip && !bBeforeChance && bSecondary
			&& !TryPreventStatDropByAbility(Effect, Target, false, OutSkip))
		{
			return false;
		}
		if (OutSkip || Effect.ChanceDenominator != 100)
		{
			return true;
		}
		const FBattleBattlerState* Defender = FindBattler(Target.GetBattler().BattlerId);
		const FBattleBattlerState* User = FindBattler(Request.UserBattlerId);
		const FBattleActivePositionState* Active = Defender != nullptr
			? FindActiveForBattler(Defender->BattlerId) : nullptr;
		if (Defender == nullptr || User == nullptr || Active == nullptr
			|| !Active->bAvailable
			|| Active->ActiveSlotId != Target.GetBattler().ActiveSlotId)
		{
			return false;
		}
		const EBattleAbilityKind Kind = FBattleAbilityRules::GetKind(Defender->AbilityId);
		if ((bBeforeChance && Kind != EBattleAbilityKind::ShieldDust)
			|| (!bBeforeChance && Kind != EBattleAbilityKind::KeenEye))
		{
			return true;
		}
		TArray<FBattleAbilityItemHookDefinition> Hooks;
		if (!FBattleAbilityRules::TryGetHookDefinitionsForPhase(
				Defender->AbilityId, EBattleTriggerPhase::AfterHit, Hooks))
		{
			return false;
		}
		const FBattleAbilityItemHookDefinition* Hook = Hooks.FindByPredicate(
			[](const FBattleAbilityItemHookDefinition& Candidate)
			{
				return Candidate.HookPoint == EBattleAbilityItemHookPoint::EffectApplication;
			});
		if (Hook == nullptr)
		{
			return false;
		}
		const bool bIgnored =
			FBattleAbilityRules::ShouldMoldBreakerIgnoreDefenderHookForMove(
				User->AbilityId, User->bAbilitySuppressed,
				Defender->AbilityId, *Hook);
		const bool bOpponent = Target.GetBattler().ActiveSlotId.GetSide()
			!= Request.UserSlotId.GetSide();
		if (bBeforeChance)
		{
			FBattleAbilityProtectionFacts Facts;
			Facts.AbilityId = Defender->AbilityId;
			Facts.bOpponentSource = bOpponent;
			Facts.bSecondary = true;
			Facts.bSuppressed = Defender->bAbilitySuppressed;
			Facts.bIgnored = bIgnored;
			OutSkip = FBattleAbilityRules::ShouldShieldDustFilter(Facts);
		}
		else
		{
			OutSkip = Effect.Kind == EBattleMoveEffectKind::ModifyStatStage
				&& Effect.Stat == EBattleStat::Accuracy
				&& FBattleAbilityRules::ShouldKeenEyePreventDrop(
					Defender->AbilityId, Defender->bAbilitySuppressed,
					bIgnored, bOpponent, Effect.MagnitudeNumerator);
		}
		return true;
	}

	FBattleEffectHookResult FStateExecutionContext::CheckEffectEligibility(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target)
	{
		bPreviousEffectApplied = false;
		if (!Target.IsValid())
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (Effect.Kind == EBattleMoveEffectKind::Curse
			|| Effect.Kind == EBattleMoveEffectKind::PerishSong)
		{
			return Applied();
		}
		if (Effect.Kind == EBattleMoveEffectKind::SplashTargetAllies)
		{
			return Applied();  // The target's own faint or Substitute does not stop the splash.
		}
		if (Target.GetKind() == EBattleResolvedTargetKind::Battler)
		{
			const FBattleBattlerState* Battler = FindBattler(Target.GetBattler().BattlerId);
			const bool bReachedPostHitItemRemoval =
				Effect.Kind == EBattleMoveEffectKind::ChangeItem
				&& (Effect.HeldItemOperation
						== EBattleMoveHeldItemOperation::RemoveCurrent
					|| Effect.HeldItemOperation
						== EBattleMoveHeldItemOperation::TransferCurrent)
				&& (Request.Move->Category == EBattleMoveCategory::Physical
					|| Request.Move->Category == EBattleMoveCategory::Special);
			if (Battler == nullptr
				|| Battler->bCaptured
				|| Battler->bRemoved
				|| ((Battler->CurrentHP <= 0 || Battler->bFainted)
					&& !bReachedPostHitItemRemoval))
			{
				return Outcome(EBattleEffectExecutionOutcome::Prevented);
			}
			if (Effect.Kind == EBattleMoveEffectKind::Recoil
				&& Target.GetBattler().BattlerId == Request.UserBattlerId
				&& FBattleAbilityRules::ShouldMagicGuardPreventRecoil(
					Battler->AbilityId,
					Request.Move->Id == FBattleBuiltInMoveDefinitions::GetStruggleMoveId(),
					Battler->bAbilitySuppressed))
			{
				FBattleAbilityItemEffectRequest AbilityRequest;
				if (!TryGetAbilityEffectRequest(*Battler,
						EBattleTriggerPhase::AfterDamage,
						EBattleAbilityItemHookPoint::AfterDamage,
						AbilityRequest)
					|| !TryRecordAbilityActivation(
						AbilityRequest, EBattleAbilityItemActivationOutcome::Applied, *Battler))
				{
					SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				return Outcome(EBattleEffectExecutionOutcome::Prevented);
			}
			// Rock Head stops recoil, not the crash of a missed Jump Kick.
			if (Effect.Kind == EBattleMoveEffectKind::Recoil
				&& !BattleCrashDamage::IsCrashEffect(Effect)
				&& Target.GetBattler().BattlerId == Request.UserBattlerId
				&& FBattleAbilityRules::GetKind(Battler->AbilityId)
					== EBattleAbilityKind::RockHead)
			{
				FBattleAbilityDamageFacts Facts;
				Facts.AbilityId = Battler->AbilityId;
				Facts.MoveType = Request.Move->Type;
				Facts.MoveCategory = Request.Move->Category;
				Facts.MajorStatusId = Battler->MajorStatusId;
				Facts.bAuthoredRecoil = true;
				Facts.bBuiltInStruggle = Request.Move->Id
					== FBattleBuiltInMoveDefinitions::GetStruggleMoveId();
				Facts.bTypelessDamage = EnumHasAllFlags(
					Request.Move->Flags, EBattleMoveFlags::TypelessDamage);
				Facts.bSuppressed = Battler->bAbilitySuppressed;
				FBattleAbilityDamageResult AbilityResult;
				if (!FBattleAbilityRules::TryEvaluateDamageModifier(Facts, AbilityResult)
					|| !AbilityResult.bValid)
				{
					SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				if (AbilityResult.bApplies)
				{
					FBattleAbilityItemEffectRequest AbilityRequest;
					if (!TryGetAbilityEffectRequest(*Battler,
							EBattleTriggerPhase::AfterDamage,
							EBattleAbilityItemHookPoint::EffectApplication,
							AbilityRequest)
						|| !TryRecordAbilityActivation(
							AbilityRequest, AbilityResult.Outcome, *Battler))
					{
						SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
						return Outcome(EBattleEffectExecutionOutcome::Failed);
					}
					return Outcome(EBattleEffectExecutionOutcome::Prevented);
				}
			}
			const bool bEffectFromOpponent = Target.GetBattler().ActiveSlotId.GetSide()
				!= Request.UserSlotId.GetSide();
			const bool bBypassesSubstitute = MoveBypassesSubstitute(*Request.Move, &Effect);
			// A Substitute stops Transform even from an Infiltrator, so its own rule decides.
			if (Effect.Kind != EBattleMoveEffectKind::Transform
				&& FBattleVolatileRules::ShouldSubstituteBlockEffect(
					HasVolatile(*Battler, FBattleVolatileRules::GetSubstituteId())
						|| SubstituteProtectedTargets.Contains(Battler->BattlerId),
					bEffectFromOpponent,
					bBypassesSubstitute))
			{
				return Outcome(EBattleEffectExecutionOutcome::Blocked);
			}
			if (Effect.Kind == EBattleMoveEffectKind::RestSleep)
			{
				return CheckRest(Target, *Battler);
			}
			if ((Effect.Kind == EBattleMoveEffectKind::Heal
					|| Effect.Kind == EBattleMoveEffectKind::Drain)
				&& Battler->CurrentHP >= Battler->PermanentStats.MaxHP)
			{
				FBattleEffectHookResult Result = Outcome(EBattleEffectExecutionOutcome::Capped);
				Result.NumericBefore = Battler->CurrentHP;
				Result.NumericAfter = Battler->CurrentHP;
				Result.NumericDelta = 0;
				Result.bCapped = true;
				return Result;
			}
			if (Effect.Kind == EBattleMoveEffectKind::ApplyCondition)
			{
				const FBattleConditionDefinition* Definition = State.Catalog.FindCondition(
					Effect.ConditionId);
				if (Definition == nullptr)
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				if (Definition->Kind == EBattleConditionKind::MajorStatus
					&& FBattleMajorStatusRules::IsCanonical(Effect.ConditionId))
				{
					EBattleEffectExecutionOutcome StatusOutcome =
						EBattleEffectExecutionOutcome::Invalid;
					if (!TryEvaluateMajorStatusEligibility(
							Effect.ConditionId, Target,
							Request.UserSlotId.GetSide(),
							MoveInfiltrates(*Request.Move),
							ShouldIgnoreLevitateForCurrentMove(*Battler),
							StatusOutcome))
					{
						SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
						return Outcome(EBattleEffectExecutionOutcome::Failed);
					}
					if (StatusOutcome != EBattleEffectExecutionOutcome::Applied)
					{
						return Outcome(StatusOutcome);
					}
				}
				if ((Definition->Kind == EBattleConditionKind::MajorStatus
						&& Battler->MajorStatusId.IsValid())
					|| (Definition->Kind == EBattleConditionKind::Volatile
						&& ((Battler->Volatiles.ContainsByPredicate(
								[&Effect](const FBattleConditionState& Existing)
								{
									return Existing.ConditionId == Effect.ConditionId;
								})
								&& !BattleGuardsAndStates::IsRefreshableVolatile(Effect.ConditionId)
								&& !BattleGuardsAndStates::IsConsecutiveFailingVolatile(Effect.ConditionId))
							|| BattleHitControl::IsIdentificationBlocked(*Battler, Effect.ConditionId))))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				if (Effect.ConditionId == FBattleVolatileRules::GetYawnId())
				{
					// Uproar and Misty Terrain stop only the later sleep, so Yawn does not need a target
					// that could fall asleep now. The volatile rules check Electric Terrain and Safeguard.
					if (Battler->MajorStatusId.IsValid())
					{
						return Outcome(EBattleEffectExecutionOutcome::Failed);
					}
					FBattleMoveEffectDescriptor SleepDescriptor;
					SleepDescriptor.Kind = EBattleMoveEffectKind::ApplyCondition;
					SleepDescriptor.ConditionId = FBattleMajorStatusRules::GetSleepId();
					SleepDescriptor.ChanceNumerator = 1;
					SleepDescriptor.ChanceDenominator = 1;
					bool bSleepPrevented = false;
					if (!TryPreventStatusAbilityEffect(
							SleepDescriptor, Target, true, bSleepPrevented))
					{
						SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
						return Outcome(EBattleEffectExecutionOutcome::Failed);
					}
					if (bSleepPrevented)
					{
						FBattleEffectHookResult Result = Outcome(
							EBattleEffectExecutionOutcome::Prevented);
						Result.RuleId = Battler->AbilityId.GetDefinitionId();
						return Result;
					}
				}
				if (Effect.ChanceNumerator == 1
					&& Effect.ChanceDenominator == 1)
				{
					bool bPrevented = false;
					if (!TryPreventStatusAbilityEffect(
							Effect, Target, true, bPrevented))
					{
						SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
						return Outcome(EBattleEffectExecutionOutcome::Failed);
					}
					if (bPrevented)
					{
						FBattleEffectHookResult Result = Outcome(
							EBattleEffectExecutionOutcome::Prevented);
						Result.RuleId = Battler->AbilityId.GetDefinitionId();
						return Result;
					}
				}
			}
			if (Effect.Kind == EBattleMoveEffectKind::ModifyStatStage)
			{
				if (EnumHasAnyFlags(Effect.Flags, EBattleMoveEffectFlags::RequiresPoisonedTarget)
					&& Battler->MajorStatusId != FBattleMajorStatusRules::GetPoisonId()
					&& Battler->MajorStatusId != FBattleMajorStatusRules::GetToxicId())
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				const bool bAppliedByOpponent =
					Target.GetBattler().ActiveSlotId.GetSide()
					!= Request.UserSlotId.GetSide();
				bool bMistTriggerActive = false;
				if (!TryIsFieldSideConditionActiveForPhase(
						FBattleFieldSideConditionRules::GetMistId(),
						Target.GetBattler().ActiveSlotId.GetSide(),
						EBattleTriggerPhase::BeforeHit,
						Target.GetBattler().ActiveSlotId,
						bMistTriggerActive))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				if (FBattleFieldSideConditionRules::ShouldMistPreventStatDrop(
						bMistTriggerActive,
						bAppliedByOpponent,
						MoveInfiltrates(*Request.Move),
						Effect.MagnitudeNumerator))
				{
					return Outcome(EBattleEffectExecutionOutcome::Prevented);
				}
				if (Effect.ChanceNumerator == 1 && Effect.ChanceDenominator == 1)
				{
					bool bAbilityPrevented = false;
					if (!TryPreventStatDropByAbility(Effect, Target, true, bAbilityPrevented))
					{
						SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
						return Outcome(EBattleEffectExecutionOutcome::Failed);
					}
					if (bAbilityPrevented)
					{
						FBattleEffectHookResult Result = Outcome(
							EBattleEffectExecutionOutcome::Prevented);
						Result.RuleId = Battler->AbilityId.GetDefinitionId();
						return Result;
					}
				}
				int32 Stage = 0;
				if (!Battler->Stages.TryGetStage(Effect.Stat, Stage))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				if ((Effect.MagnitudeNumerator > 0 && Stage >= FBattleStatStages::MaximumStage)
					|| (Effect.MagnitudeNumerator < 0 && Stage <= FBattleStatStages::MinimumStage))
				{
					FBattleEffectHookResult Result = Outcome(EBattleEffectExecutionOutcome::Capped);
					Result.NumericBefore = Stage;
					Result.NumericAfter = Stage;
					Result.NumericDelta = 0;
					Result.bCapped = true;
					return Result;
				}
				if (Effect.ChanceNumerator == 1
					&& Effect.ChanceDenominator == 1
					&& Effect.Stat == EBattleStat::Accuracy
					&& Battler->AbilityId == FBattleAbilityRules::GetKeenEyeId())
				{
					const FBattleBattlerState* User = FindBattler(Request.UserBattlerId);
					const FBattleActivePositionState* Active =
						FindActiveForBattler(Battler->BattlerId);
					TArray<FBattleAbilityItemHookDefinition> Hooks;
					if (User == nullptr || Active == nullptr || !Active->bAvailable
						|| Active->ActiveSlotId != Target.GetBattler().ActiveSlotId
						|| !FBattleAbilityRules::TryGetHookDefinitionsForPhase(
							Battler->AbilityId, EBattleTriggerPhase::AfterHit, Hooks))
					{
						SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
						return Outcome(EBattleEffectExecutionOutcome::Failed);
					}
					const FBattleAbilityItemHookDefinition* Hook = Hooks.FindByPredicate(
						[](const FBattleAbilityItemHookDefinition& Candidate)
						{
							return Candidate.HookPoint
								== EBattleAbilityItemHookPoint::EffectApplication;
						});
					if (Hook == nullptr)
					{
						SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
						return Outcome(EBattleEffectExecutionOutcome::Failed);
					}
					const bool bIgnored =
						FBattleAbilityRules::ShouldMoldBreakerIgnoreDefenderHookForMove(
							User->AbilityId, User->bAbilitySuppressed,
							Battler->AbilityId, *Hook);
					if (FBattleAbilityRules::ShouldKeenEyePreventDrop(
							Battler->AbilityId, Battler->bAbilitySuppressed,
							bIgnored, bAppliedByOpponent, Effect.MagnitudeNumerator))
					{
						FBattleAbilityItemEffectRequest AbilityRequest;
						if (!TryGetAbilityEffectRequest(*Battler,
								EBattleTriggerPhase::AfterHit,
								EBattleAbilityItemHookPoint::EffectApplication,
								AbilityRequest)
							|| !TryRecordAbilityActivation(AbilityRequest,
								EBattleAbilityItemActivationOutcome::Applied, *Battler))
						{
							SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
							return Outcome(EBattleEffectExecutionOutcome::Failed);
						}
						return Outcome(EBattleEffectExecutionOutcome::Prevented);
					}
				}
			}
			if (Effect.Kind == EBattleMoveEffectKind::LockOnTarget)
			{
				const FBattleBattlerState* User = FindBattler(Request.UserBattlerId);
				if (User == nullptr || HasVolatile(*User, FBattleVolatileRules::GetLockOnId()))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
			}
			if (Effect.Kind == EBattleMoveEffectKind::RemoveCondition)
			{
				const FBattleConditionDefinition* Definition = State.Catalog.FindCondition(
					Effect.ConditionId);
				const EConditionPresence Presence = ResolveConditionPresence(
					Definition,
					Effect.ConditionId,
					Target,
					Battlers,
					Sides,
					Field);
				if (Presence == EConditionPresence::Invalid
					|| (Presence == EConditionPresence::Absent
						&& !IsOptionalAbsentRemoval(Effect)))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
			}
			return Applied();
		}

		if (Target.GetKind() == EBattleResolvedTargetKind::Side)
		{
			const FBattleSideState* Side = Sides.FindByPredicate(
				[&Target](const FBattleSideState& Entry)
				{
					return Entry.Side == Target.GetSide();
				});
			if (Side == nullptr)
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			if (Effect.Kind == EBattleMoveEffectKind::SetSideCondition
				&& BattleGuardsAndStates::IsGuardSideCondition(Effect.ConditionId)
				&& !HasRemainingQueuedAction())
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			if (Effect.Kind == EBattleMoveEffectKind::SetSideCondition
				&& FBattleFieldSideConditionRules::IsCanonical(Effect.ConditionId))
			{
				const FBattleConditionDefinition* Definition = State.Catalog.FindCondition(
					Effect.ConditionId);
				if (Definition == nullptr
					|| Definition->Kind
						!= FBattleFieldSideConditionRules::GetConditionFamily(Effect.ConditionId))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				const TArray<FBattleConditionState>& Collection =
					Definition->Kind == EBattleConditionKind::Hazard
					? Side->Hazards
					: Side->Conditions;
				const FBattleConditionState* Existing = Collection.FindByPredicate(
					[&Effect](const FBattleConditionState& Condition)
					{
						return Condition.ConditionId == Effect.ConditionId;
					});
				FBattleFieldSideApplicationFacts Facts;
				Facts.RequestedConditionId = Effect.ConditionId;
				Facts.bRequestedAlreadyActive = Existing != nullptr;
				Facts.ExistingLayers = Existing != nullptr ? Existing->LayerCount : 0;
				Facts.bSnowActive = GetWeatherId()
					== FBattleFieldSideConditionRules::GetSnowId();
				Facts.bHailActive = GetWeatherId()
					== FBattleFieldSideConditionRules::GetHailId();
				Facts.bDurationExtensionActive = Effect.DurationTurns == 8;
				FBattleFieldSideApplicationResult Application;
				if (!FBattleFieldSideConditionRules::TryEvaluateApplication(Facts, Application))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				return Application.Outcome == EBattleFieldSideApplicationOutcome::Create
					|| Application.Outcome == EBattleFieldSideApplicationOutcome::AddLayer
					? Applied()
					: Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			const bool bPresent = Side->Conditions.ContainsByPredicate(
				[&Effect](const FBattleConditionState& Existing)
				{
					return Existing.ConditionId == Effect.ConditionId;
				}) || Side->Hazards.ContainsByPredicate(
				[&Effect](const FBattleConditionState& Existing)
				{
					return Existing.ConditionId == Effect.ConditionId;
				});
			if (Effect.Kind == EBattleMoveEffectKind::SetSideCondition && bPresent)
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			if (Effect.Kind == EBattleMoveEffectKind::RemoveCondition)
			{
				const EConditionPresence Presence = ResolveConditionPresence(
					State.Catalog.FindCondition(Effect.ConditionId),
					Effect.ConditionId,
					Target,
					Battlers,
					Sides,
					Field);
				if (Presence == EConditionPresence::Invalid
					|| (Presence == EConditionPresence::Absent
						&& !IsOptionalAbsentRemoval(Effect)))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
			}
			return Applied();
		}

		if (Target.GetKind() == EBattleResolvedTargetKind::Field)
		{
			if (Effect.Kind == EBattleMoveEffectKind::SetFieldCondition
				&& FBattleFieldSideConditionRules::IsCanonical(Effect.ConditionId))
			{
				const FBattleConditionDefinition* Definition = State.Catalog.FindCondition(
					Effect.ConditionId);
				const EBattleConditionKind Family =
					FBattleFieldSideConditionRules::GetConditionFamily(Effect.ConditionId);
				if (Definition == nullptr || Definition->Kind != Family)
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				FBattleFieldSideApplicationFacts Facts;
				Facts.RequestedConditionId = Effect.ConditionId;
				if (Family == EBattleConditionKind::Weather && Field.Weather.IsSet())
				{
					Facts.ExistingExclusiveConditionId = Field.Weather.GetValue().ConditionId;
				}
				else if (Family == EBattleConditionKind::Terrain && Field.Terrain.IsSet())
				{
					Facts.ExistingExclusiveConditionId = Field.Terrain.GetValue().ConditionId;
				}
				Facts.bRequestedAlreadyActive =
					(Family == EBattleConditionKind::Weather
						&& Field.Weather.IsSet()
						&& Field.Weather.GetValue().ConditionId == Effect.ConditionId)
					|| (Family == EBattleConditionKind::Terrain
						&& Field.Terrain.IsSet()
						&& Field.Terrain.GetValue().ConditionId == Effect.ConditionId)
					|| (Family == EBattleConditionKind::Room && HasRoom(Effect.ConditionId))
					|| (Family == EBattleConditionKind::FieldEffect && HasFieldEffect(Effect.ConditionId));
				Facts.bSnowActive = GetWeatherId()
					== FBattleFieldSideConditionRules::GetSnowId();
				Facts.bHailActive = GetWeatherId()
					== FBattleFieldSideConditionRules::GetHailId();
				Facts.bDurationExtensionActive = Effect.DurationTurns == 8;
				FBattleFieldSideApplicationResult Application;
				if (!FBattleFieldSideConditionRules::TryEvaluateApplication(Facts, Application))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				return Application.Outcome == EBattleFieldSideApplicationOutcome::Create
					|| Application.Outcome == EBattleFieldSideApplicationOutcome::ReplaceExclusive
					|| Application.Outcome == EBattleFieldSideApplicationOutcome::ToggleOff
					? Applied()
					: Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			const bool bPresent = (Field.Weather.IsSet()
					&& Field.Weather.GetValue().ConditionId == Effect.ConditionId)
				|| (Field.Terrain.IsSet()
					&& Field.Terrain.GetValue().ConditionId == Effect.ConditionId)
				|| Field.Rooms.ContainsByPredicate(
					[&Effect](const FBattleConditionState& Existing)
					{
						return Existing.ConditionId == Effect.ConditionId;
					})
				|| Field.Effects.ContainsByPredicate(
					[&Effect](const FBattleConditionState& Existing)
					{
						return Existing.ConditionId == Effect.ConditionId;
					});
			if (Effect.Kind == EBattleMoveEffectKind::SetFieldCondition && bPresent)
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			if (Effect.Kind == EBattleMoveEffectKind::RemoveCondition)
			{
				const EConditionPresence Presence = ResolveConditionPresence(
					State.Catalog.FindCondition(Effect.ConditionId),
					Effect.ConditionId,
					Target,
					Battlers,
					Sides,
					Field);
				if (Presence == EConditionPresence::Invalid
					|| (Presence == EConditionPresence::Absent
						&& !IsOptionalAbsentRemoval(Effect)))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
			}
			return Applied();
		}
		return Outcome(EBattleEffectExecutionOutcome::Failed);
	}

	FBattleEffectHookResult FStateExecutionContext::ApplyNonHpEffect(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target)
	{
		return TrackPreviousEffect(DispatchNonHpEffect(Effect, Target));
	}

	FBattleEffectHookResult FStateExecutionContext::DispatchNonHpEffect(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target)
	{
		switch (Effect.Kind)
		{
		case EBattleMoveEffectKind::ApplyCondition:
			return ApplyCondition(Effect, Target);
		case EBattleMoveEffectKind::ModifyStatStage:
			return ApplyStatStage(Effect, Target);
		case EBattleMoveEffectKind::SetFieldCondition:
			return SetFieldCondition(Effect, Target);
		case EBattleMoveEffectKind::SetSideCondition:
			return SetSideCondition(Effect, Target);
		case EBattleMoveEffectKind::RemoveCondition:
			return RemoveCondition(Effect, Target);
		case EBattleMoveEffectKind::RegisterTargetRedirection:
			return ApplyTargetRedirectionRegistration(Target);
		case EBattleMoveEffectKind::RegisterAllyActionPowerModifier:
			return ApplyAllyActionPowerModifierRegistration(Effect, Target);
		case EBattleMoveEffectKind::Transform:
			return ApplyTransform(Target);
		case EBattleMoveEffectKind::RestSleep:
			return ApplyRest(Target);
		case EBattleMoveEffectKind::CureMajorStatus:
			return ApplyStatusCure(Effect, Target);
		case EBattleMoveEffectKind::ResetStatStages:
			return ApplyStageReset(Target);
		case EBattleMoveEffectKind::SplashTargetAllies:
			return ApplySplash(Effect, Target);
		case EBattleMoveEffectKind::UserLosesMoveType:
			return ApplyTypeLoss(Target);
		case EBattleMoveEffectKind::GroundTarget:
			return ApplyGroundTarget(Target);
		case EBattleMoveEffectKind::NoEffect:
			return ApplyNoEffect();
		case EBattleMoveEffectKind::EndWildBattle:
			return ApplyEndWildBattle(Target);
		case EBattleMoveEffectKind::CopyStatStages:
			return ApplyCopyStatStages(Target);
		case EBattleMoveEffectKind::SwapOffensiveStatStages:
			return ApplySwapStatStages(Target, EBattleStat::Attack, EBattleStat::SpecialAttack);
		case EBattleMoveEffectKind::SwapDefensiveStatStages:
			return ApplySwapStatStages(Target, EBattleStat::Defense, EBattleStat::SpecialDefense);
		case EBattleMoveEffectKind::SetStatStageWithHPCost:
			return ApplySetStatStageWithHPCost(Effect, Target);
		case EBattleMoveEffectKind::ModifyRandomStatStage:
			return ApplyModifyRandomStatStage(Effect, Target);
		case EBattleMoveEffectKind::BoostGroundedGrassTypes:
			return ApplyBoostGroundedGrassTypes(Effect);
		case EBattleMoveEffectKind::Stockpile:
			return ApplyStockpile(Target);
		case EBattleMoveEffectKind::StockpileHeal:
			return ApplyStockpileHeal(Target);
		case EBattleMoveEffectKind::LockOnTarget:
			return ApplyLockOnTarget(Target);
		case EBattleMoveEffectKind::Curse:
			return ApplyCurse(Target);
		case EBattleMoveEffectKind::PerishSong:
			return ApplyPerishSong(Target);
		case EBattleMoveEffectKind::ChangeTargetType:
			return ApplyChangeTargetType(Target);
		case EBattleMoveEffectKind::CopyTargetTypes:
			return ApplyCopyTargetTypes(Target);
		case EBattleMoveEffectKind::ChangeUserTypeToFirstMove:
			return ApplyChangeUserTypeToFirstMove(Target);
		case EBattleMoveEffectKind::ChangeUserTypeToResistLastMove:
			return ApplyChangeUserTypeToResistLastMove(Target);
		case EBattleMoveEffectKind::ChangeUserTypeByTerrain:
			return ApplyChangeUserTypeByTerrain(Target);
		case EBattleMoveEffectKind::SetTargetAbilityToInsomnia:
			return ApplySetTargetAbilityToInsomnia(Target);
		case EBattleMoveEffectKind::SuppressTargetAbility:
			return ApplySuppressTargetAbility(Target);
		case EBattleMoveEffectKind::CopyTargetAbility:
			return ApplyCopyTargetAbility(Target);
		case EBattleMoveEffectKind::Charge:
			return ApplyCharge(Effect, Target);
		case EBattleMoveEffectKind::Recharge:
			return ApplySimpleSpecialVolatile(
				Effect,
				Target,
				FBattleVolatileRules::GetRechargeId());
		case EBattleMoveEffectKind::Protect:
			return ApplyProtect(Effect, Target);
		case EBattleMoveEffectKind::SemiInvulnerability:
			return ApplySimpleSpecialVolatile(
				Effect,
				Target,
				FBattleVolatileRules::IsSemiInvulnerable(Effect.ConditionId)
					? Effect.ConditionId
					: FBattleVolatileRules::GetFlySemiInvulnerableId());
		case EBattleMoveEffectKind::Switch:
		case EBattleMoveEffectKind::ChangeItem:
			return Outcome(EBattleEffectExecutionOutcome::Deferred);
		default:
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
	}

	FBattleEffectHookResult FStateExecutionContext::ApplyTargetRedirectionRegistration(
		const FBattleResolvedTarget& Target)
	{
		if (Target.GetKind() != EBattleResolvedTargetKind::Battler
			|| Target.GetBattler().ActiveSlotId != Request.UserSlotId
			|| Target.GetBattler().BattlerId != Request.UserBattlerId)
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidTarget);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		const EBattleMoveRedirectionRegistrationOutcome RegistrationOutcome =
			FBattleMoveRedirection::TryRegister(
				State.Format,
				Request.TurnId,
				Request.ActionId,
				Target.GetBattler(),
				Battlers,
				ActivePositions,
				MoveRedirectionRegistrations);
		if (RegistrationOutcome
			== EBattleMoveRedirectionRegistrationOutcome::IneligibleFormat)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (RegistrationOutcome
			!= EBattleMoveRedirectionRegistrationOutcome::Registered)
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		FBattleEffectHookResult Result = Applied();
		Result.bStateMutated = true;
		return Result;
	}

	bool FStateExecutionContext::HasRoom(const FConditionId& RoomId) const
	{
		return Field.Rooms.ContainsByPredicate(
			[&RoomId](const FBattleConditionState& Condition)
			{
				return Condition.ConditionId == RoomId;
			});
	}

	bool FStateExecutionContext::HasSideCondition(const EBattleSide Side, const FConditionId& ConditionId) const
	{
		const FBattleSideState* SideState = FindSide(Side);
		return SideState != nullptr && SideState->Conditions.ContainsByPredicate(
			[&ConditionId](const FBattleConditionState& Condition)
			{
				return Condition.ConditionId == ConditionId;
			});
	}

	TArray<FConditionId> FStateExecutionContext::GetSideConditionIds(const EBattleSide Side) const
	{
		TArray<FConditionId> Result;
		const FBattleSideState* SideState = FindSide(Side);
		if (SideState != nullptr)
		{
			for (const FBattleConditionState& Condition : SideState->Conditions)
			{
				Result.Add(Condition.ConditionId);
			}
		}
		return Result;
	}

	FBattleConditionState FStateExecutionContext::MakeCanonicalConditionState(
		const FConditionId& ConditionId,
		const TOptional<int32>& RemainingTurns,
		const int32 Layers)
	{
		FBattleConditionState Condition;
		Condition.ConditionId = ConditionId;
		Condition.RemainingTurns = RemainingTurns;
		Condition.LayerCount = Layers;
		Condition.CreationOrdinal = NextConditionCreationOrdinal++;
		Condition.SourceBattlerId = Request.UserBattlerId;
		return Condition;
	}

	FBattleConditionState FStateExecutionContext::MakeConditionState(const FBattleMoveEffectDescriptor& Effect)
	{
		FBattleConditionState Condition;
		Condition.ConditionId = Effect.ConditionId;
		if (Effect.DurationTurns > 0)
		{
			Condition.RemainingTurns = Effect.DurationTurns;
		}
		Condition.LayerCount = Effect.LayerCount;
		Condition.CreationOrdinal = NextConditionCreationOrdinal++;
		Condition.SourceBattlerId = Request.UserBattlerId;
		return Condition;
	}

	const FBattleConditionState* FStateExecutionContext::FindVolatile(
		const FBattleBattlerState& Battler,
		const FConditionId& VolatileId)
	{
		return Battler.Volatiles.FindByPredicate(
			[&VolatileId](const FBattleConditionState& Condition)
			{
				return Condition.ConditionId == VolatileId;
			});
	}

	FBattleConditionState* FStateExecutionContext::FindMutableVolatile(
		FBattleBattlerState& Battler,
		const FConditionId& VolatileId)
	{
		return Battler.Volatiles.FindByPredicate(
			[&VolatileId](const FBattleConditionState& Condition)
			{
				return Condition.ConditionId == VolatileId;
			});
	}

	bool FStateExecutionContext::HasVolatile(
		const FBattleBattlerState& Battler,
		const FConditionId& VolatileId)
	{
		return FindVolatile(Battler, VolatileId) != nullptr;
	}

	bool FStateExecutionContext::TryAppendRandomDraw(
		const FBattleResolvedTarget& Target,
		const FBattleRandomDraw& Draw)
	{
		return ExecutionResult != nullptr
			&& TryAddRandomEvent(
				*this,
				*ExecutionResult,
					Target,
					Draw,
					EBattleEffectExecutionOutcome::Applied,
					TOptional<uint16>());
	}

	bool FStateExecutionContext::TryBuildVolatileSource(
		const FConditionId& VolatileId,
		FBattleTriggerSubject& OutSource) const
	{
		if (VolatileId == FBattleVolatileRules::GetLeechSeedId())
		{
			return FBattleTriggerSubject::TryCreateActiveSlot(
				Request.UserSlotId,
				OutSource);
		}
		return FBattleTriggerSubject::TryCreateBattler(
			Request.UserBattlerId,
			OutSource);
	}

	bool FStateExecutionContext::HasActedThisTurn(const FBattlerId BattlerId) const
	{
		return State.LockedActions.ContainsByPredicate(
			[BattlerId](const FBattleLockedActionState& Action)
			{
				return Action.Decision.GetActingBattlerId() == BattlerId
					&& (Action.bStarted || Action.bFinished);
			});
	}

	int32 FStateExecutionContext::GetCurrentPP(const FBattleBattlerState& Battler, const FMoveId MoveId) const
	{
		if (!MoveId.IsValid())
		{
			return 0;
		}
		if (MoveId == FBattleBuiltInMoveDefinitions::GetStruggleMoveId())
		{
			return 1;
		}
		const FBattleMoveSlotState* Slot = Battler.Moves.FindByPredicate(
			[MoveId](const FBattleMoveSlotState& Candidate)
			{
				return Candidate.MoveId == MoveId;
			});
		return Slot != nullptr ? Slot->CurrentPP : 0;
	}

	FBattleEffectHookResult FStateExecutionContext::ApplyCanonicalVolatile(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target,
		FBattleBattlerState& Battler)
	{
		const FBattleSpeciesFormDefinition* Species = State.Catalog.FindSpeciesForm(
			Battler.SpeciesFormId);
		if (Species == nullptr)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		const EBattleVolatileKind Kind = FBattleVolatileRules::GetKind(Effect.ConditionId);
		FBattleVolatileApplicationFacts Facts;
		Facts.RequestedVolatileId = Effect.ConditionId;
		Facts.bAlreadyPresent = HasVolatile(Battler, Effect.ConditionId);
		const FBattleEffectiveTypes Types = FBattleEffectiveTypes::Resolve(*Species, Battler);
		Facts.PrimaryType = Types.PrimaryType;
		Facts.SecondaryType = Types.SecondaryType;
		bool bLevitateMadeAirborne = false;
		if (!TryIsGrounded(
				Battler,
				Facts.bTargetGrounded,
				ShouldIgnoreLevitateForCurrentMove(Battler),
				&bLevitateMadeAirborne))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		const FConditionId TerrainId = GetTerrainId();
		bool bTerrainTriggerActive = false;
		if (FBattleFieldSideConditionRules::IsCanonical(TerrainId)
			&& !TryIsFieldSideConditionActiveForPhase(
				TerrainId,
				TOptional<EBattleSide>(),
				EBattleTriggerPhase::BeforeHit,
				Target.GetBattler().ActiveSlotId,
				bTerrainTriggerActive))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		Facts.bMistyTerrainActive = bTerrainTriggerActive
			&& FBattleFieldSideConditionRules::ShouldTerrainPreventConfusion(
				TerrainId,
				Facts.bTargetGrounded);
		Facts.bAppliedByOpponent = Target.GetBattler().ActiveSlotId.GetSide()
			!= Request.UserSlotId.GetSide();
		if (!TryIsFieldSideConditionActiveForPhase(
				FBattleFieldSideConditionRules::GetSafeguardId(),
				Target.GetBattler().ActiveSlotId.GetSide(),
				EBattleTriggerPhase::BeforeHit,
				Target.GetBattler().ActiveSlotId,
				Facts.bSafeguardActive))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		Facts.bBypassesSafeguard = MoveInfiltrates(*Request.Move);
		Facts.bTargetAlreadyActed = HasActedThisTurn(Battler.BattlerId);
		Facts.LastMoveId = Battler.LastMoveId;
		Facts.LastMoveCurrentPP = GetCurrentPP(Battler, Battler.LastMoveId);
		Facts.bLastMoveIsStruggle = Battler.LastMoveId
			== FBattleBuiltInMoveDefinitions::GetStruggleMoveId();
		const FBattleMoveDefinition* LastMove = Facts.bLastMoveIsStruggle
			? &FBattleBuiltInMoveDefinitions::GetStruggle()
			: State.Catalog.FindMove(Battler.LastMoveId);
		Facts.bLastMoveUnencoreable = LastMove != nullptr
			&& EnumHasAllFlags(LastMove->Flags, EBattleMoveFlags::Unencoreable);
		Facts.BaseMaximumHP = Battler.PermanentStats.MaxHP;
		Facts.CurrentHP = Battler.CurrentHP;
		Facts.bTargetForcedToGround = BattleForcedGrounding::IsForcedToGround(Battler, Field);
		Facts.bTargetTelekinesisImmune =
			BattleHitControl::IsTelekinesisImmuneSpecies(Battler.SpeciesFormId);
		Facts.bTargetAsleep = Battler.MajorStatusId == FBattleMajorStatusRules::GetSleepId();
		Facts.bTargetHasMajorStatus = Battler.MajorStatusId.IsValid();
		Facts.bElectricTerrainActive = bTerrainTriggerActive
			&& TerrainId == FBattleFieldSideConditionRules::GetElectricTerrainId();

		FBattleVolatileApplicationResult Application;
		if (!FBattleVolatileRules::TryEvaluateApplication(Facts, Application))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (Application.Outcome == EBattleVolatileApplicationOutcome::TypeImmune)
		{
			return Outcome(EBattleEffectExecutionOutcome::Immune);
		}
		if (Application.Outcome == EBattleVolatileApplicationOutcome::PreventedByTerrain
			|| Application.Outcome == EBattleVolatileApplicationOutcome::PreventedBySafeguard)
		{
			return Outcome(EBattleEffectExecutionOutcome::Prevented);
		}
		if (Application.Outcome != EBattleVolatileApplicationOutcome::CanApply)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (Kind == EBattleVolatileKind::Confusion
			&& bLevitateMadeAirborne
			&& bTerrainTriggerActive
			&& FBattleFieldSideConditionRules::ShouldTerrainPreventConfusion(
				TerrainId,
				true)
			&& !TryRecordLevitateGroundedActivation(
				Battler,
				EBattleTriggerPhase::BeforeHit,
				EBattleAbilityItemHookPoint::TypeImmunity))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		TOptional<int32> RemainingTurns;
		int32 Layers = 1;
		TOptional<FBattleRandomDraw> DurationDraw;
		FBattleRandomContext RandomContext;
		RandomContext.BattleId = Request.BattleId;
		RandomContext.TurnId = Request.TurnId;
		RandomContext.ActionId = Request.ActionId;
		RandomContext.ResolutionId = Request.ResolutionId;
		RandomContext.RulePurpose = Effect.ConditionId.GetDefinitionId();
		if (Kind == EBattleVolatileKind::Confusion)
		{
			FBattleVolatileDurationResult Duration;
			if (!FBattleVolatileRules::TryRollConfusionDuration(
					RandomContext,
					Random,
					Duration))
			{
				SetRuntimeFailure(EBattleEffectExecutorError::RandomFailure);
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			RemainingTurns = Duration.Turns;
			DurationDraw = Duration.Draw;
		}
		else if (Kind == EBattleVolatileKind::PartialTrap)
		{
			FBattleVolatileDurationResult Duration;
			if (!FBattleVolatileRules::TryRollPartialTrapDuration(
					RandomContext,
					Random,
					Duration))
			{
				SetRuntimeFailure(EBattleEffectExecutorError::RandomFailure);
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			RemainingTurns = Duration.Turns;
			DurationDraw = Duration.Draw;
		}
		else if (Kind == EBattleVolatileKind::Taunt)
		{
			RemainingTurns = FBattleVolatileRules::GetTauntDuration(
				Facts.bTargetAlreadyActed);
		}
		else if (Kind == EBattleVolatileKind::Encore)
		{
			RemainingTurns = FBattleVolatileRules::GetEncoreDuration();
		}
		else if (Kind == EBattleVolatileKind::Disable)
		{
			RemainingTurns = Battler.BattlerId == Request.UserBattlerId
				? FBattleVolatileRules::GetDisableDurationDuringOwnMove()
				: FBattleVolatileRules::GetDisableDuration();
		}
		else if (Kind == EBattleVolatileKind::MagnetRise)
		{
			RemainingTurns = FBattleVolatileRules::GetMagnetRiseDuration();
		}
		else if (Kind == EBattleVolatileKind::Telekinesis)
		{
			RemainingTurns = FBattleVolatileRules::GetTelekinesisDuration();
		}
		else if (Kind == EBattleVolatileKind::Yawn)
		{
			RemainingTurns = FBattleVolatileRules::GetYawnDuration();
		}
		else if (Kind == EBattleVolatileKind::PerishSong)
		{
			RemainingTurns = FBattleVolatileRules::GetPerishSongDuration();
		}
		else if (Kind == EBattleVolatileKind::Uproar)
		{
			RemainingTurns = FBattleVolatileRules::GetUproarDuration();
		}
		else if (Kind == EBattleVolatileKind::LaserFocus)
		{
			if (HasVolatile(Battler, Effect.ConditionId))
			{
				if (!TryCleanupVolatile(
						Battler,
						Effect.ConditionId,
						EBattleTriggerCleanupReason::Removal))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				Battler.Volatiles.RemoveAll(
					[&Effect](const FBattleConditionState& Existing)
					{
						return Existing.ConditionId == Effect.ConditionId;
					});
			}
			RemainingTurns = FBattleVolatileRules::GetLaserFocusDuration();
		}
		else if (Kind == EBattleVolatileKind::Substitute)
		{
			FBattleSubstituteCreationResult Creation;
			if (!FBattleVolatileRules::TryResolveSubstituteCreation(
					Battler.PermanentStats.MaxHP,
					Battler.CurrentHP,
					Creation)
				|| !Creation.bCanCreate)
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			Layers = Creation.SubstituteHP;
		}

		FDefinitionId PayloadId = Effect.ConditionId.GetDefinitionId();
		if (Kind == EBattleVolatileKind::Encore || Kind == EBattleVolatileKind::Disable)
		{
			PayloadId = Battler.LastMoveId.GetDefinitionId();
		}
		FBattleTriggerSubject Source;
		TArray<FBattleTriggerSubject> Targets;
		if (!TryBuildVolatileSource(Effect.ConditionId, Source)
			|| !TryRegisterVolatile(
				Battler,
				Effect.ConditionId,
				PayloadId,
				Source,
				Targets,
				RemainingTurns,
				Layers))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		if (DurationDraw.IsSet() && !TryAppendRandomDraw(Target, DurationDraw.GetValue()))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (Kind == EBattleVolatileKind::Substitute)
		{
			const int32 PreviousHP = Battler.CurrentHP;
			Battler.CurrentHP -= Layers;
			if (ExecutionResult == nullptr)
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			FBattleEffectExecutionEvent& CostEvent =
				ExecutionResult->Events.AddDefaulted_GetRef();
			CostEvent.Type = EBattleEventType::HPChanged;
			CostEvent.Cause = EBattleEventCause::Move;
			CostEvent.Outcome = EBattleEffectExecutionOutcome::Applied;
			FBattleEventTarget EventTarget;
			if (!TryBuildEventTarget(Target, EventTarget))
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			CostEvent.Targets.Add(MoveTemp(EventTarget));
			CostEvent.NumericBefore = PreviousHP;
			CostEvent.NumericAfter = Battler.CurrentHP;
			CostEvent.NumericDelta = -Layers;
		}

		FBattleEffectHookResult Result = Applied();
		Result.NumericBefore = 0;
		Result.NumericAfter = 1;
		Result.NumericDelta = 1;
		Result.bStateMutated = true;
		return Result;
	}

	FBattleEffectHookResult FStateExecutionContext::ApplySimpleSpecialVolatile(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target,
		const FConditionId& ExpectedId)
	{
		if (Effect.ConditionId != ExpectedId
			|| Target.GetKind() != EBattleResolvedTargetKind::Battler
			|| Target.GetBattler().BattlerId != Request.UserBattlerId)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleBattlerState* Battler = FindMutableBattler(Request.UserBattlerId);
		const FBattleConditionDefinition* Definition = State.Catalog.FindCondition(ExpectedId);
		if (Battler == nullptr
			|| Definition == nullptr
			|| Definition->Kind != EBattleConditionKind::Volatile
			|| HasVolatile(*Battler, ExpectedId))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleTriggerSubject Source;
		TArray<FBattleTriggerSubject> Targets;
		if (!FBattleTriggerSubject::TryCreateBattler(Request.UserBattlerId, Source)
			|| !TryRegisterVolatile(
				*Battler,
				ExpectedId,
				ExpectedId.GetDefinitionId(),
				Source,
				Targets,
				TOptional<int32>(),
				1))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleEffectHookResult Result = Applied();
		Result.NumericBefore = 0;
		Result.NumericAfter = 1;
		Result.NumericDelta = 1;
		Result.bStateMutated = true;
		return Result;
	}

	FBattleEffectHookResult FStateExecutionContext::ApplyCharge(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target)
	{
		if (Effect.ConditionId != FBattleVolatileRules::GetChargingId()
			|| Target.GetKind() != EBattleResolvedTargetKind::Battler
			|| Target.GetBattler().BattlerId != Request.UserBattlerId)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleBattlerState* Battler = FindMutableBattler(Request.UserBattlerId);
		const FBattleConditionDefinition* ChargeDefinition = State.Catalog.FindCondition(
			FBattleVolatileRules::GetChargingId());
		if (Battler == nullptr
			|| ChargeDefinition == nullptr
			|| ChargeDefinition->Kind != EBattleConditionKind::Volatile
			|| HasVolatile(*Battler, FBattleVolatileRules::GetChargingId()))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		const FBattleMoveEffectDescriptor* SemiInvulnerableDescriptor = Request.Move->Effects.FindByPredicate(
			[](const FBattleMoveEffectDescriptor& Candidate)
			{
				return Candidate.Kind == EBattleMoveEffectKind::SemiInvulnerability;
			});
		if (SemiInvulnerableDescriptor != nullptr)
		{
			const FBattleConditionDefinition* SemiInvulnerableDefinition = State.Catalog.FindCondition(
				SemiInvulnerableDescriptor->ConditionId);
			if (!FBattleVolatileRules::IsSemiInvulnerable(SemiInvulnerableDescriptor->ConditionId)
				|| SemiInvulnerableDefinition == nullptr
				|| SemiInvulnerableDefinition->Kind != EBattleConditionKind::Volatile
				|| HasVolatile(*Battler, SemiInvulnerableDescriptor->ConditionId))
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
		}

		FBattleTriggerSubject Source;
		TArray<FBattleTriggerSubject> LockedTargets;
		if (!FBattleTriggerSubject::TryCreateBattler(Request.UserBattlerId, Source))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		for (const FBattleResolvedTarget& Resolved : Request.Targets)
		{
			if (Resolved.GetKind() == EBattleResolvedTargetKind::Battler)
			{
				FBattleTriggerSubject TargetSlotSubject;
				FBattleTriggerSubject TargetBattlerSubject;
				if (!FBattleTriggerSubject::TryCreateActiveSlot(
						Resolved.GetBattler().ActiveSlotId,
						TargetSlotSubject)
					|| !FBattleTriggerSubject::TryCreateBattler(
						Resolved.GetBattler().BattlerId,
						TargetBattlerSubject))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				LockedTargets.Add(MoveTemp(TargetSlotSubject));
				LockedTargets.Add(MoveTemp(TargetBattlerSubject));
				break;
			}
		}

		const FBattleTriggerFramework FrameworkBefore = TriggerFramework;
		const TArray<FBattleConditionState> VolatilesBefore = Battler->Volatiles;
		const uint64 OrdinalBefore = NextConditionCreationOrdinal;
		if (!TryRegisterVolatile(
				*Battler,
				FBattleVolatileRules::GetChargingId(),
				Request.Move->Id.GetDefinitionId(),
				Source,
				LockedTargets,
				TOptional<int32>(),
				1)
			|| (SemiInvulnerableDescriptor != nullptr
				&& !TryRegisterVolatile(
					*Battler,
					SemiInvulnerableDescriptor->ConditionId,
					SemiInvulnerableDescriptor->ConditionId.GetDefinitionId(),
					Source,
					TArray<FBattleTriggerSubject>(),
					TOptional<int32>(),
					1)))
		{
			TriggerFramework = FrameworkBefore;
			Battler->Volatiles = VolatilesBefore;
			NextConditionCreationOrdinal = OrdinalBefore;
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		FBattleEffectHookResult Result = Applied();
		Result.NumericBefore = 0;
		Result.NumericAfter = 1;
		Result.NumericDelta = 1;
		Result.bStateMutated = true;
		Result.bDefersMove = true;
		return Result;
	}

	FBattleEffectHookResult FStateExecutionContext::ApplyProtect(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target)
	{
		if (Effect.ConditionId == FBattleVolatileRules::GetEndureId())
		{
			return ApplyEndure(Effect, Target);
		}
		if (Effect.ConditionId != FBattleVolatileRules::GetProtectId()
			|| Target.GetKind() != EBattleResolvedTargetKind::Battler
			|| Target.GetBattler().BattlerId != Request.UserBattlerId)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleBattlerState* Battler = FindMutableBattler(Request.UserBattlerId);
		const FBattleConditionDefinition* Definition = State.Catalog.FindCondition(
			Effect.ConditionId);
		if (Battler == nullptr
			|| Definition == nullptr
			|| Definition->Kind != EBattleConditionKind::Volatile)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleConditionState* Existing = FindMutableVolatile(*Battler, Effect.ConditionId);
		FBattleProtectAttemptFacts Facts;
		Facts.bHasQueuedAction = HasRemainingQueuedAction();
		Facts.bConsecutiveEligibleUse = Existing != nullptr;
		Facts.ChainCounter = Existing != nullptr ? Existing->LayerCount : 0;
		FBattleRandomContext RandomContext;
		RandomContext.BattleId = Request.BattleId;
		RandomContext.TurnId = Request.TurnId;
		RandomContext.ActionId = Request.ActionId;
		RandomContext.ResolutionId = Request.ResolutionId;
		RandomContext.RulePurpose = FBattleVolatileRules::GetProtectConsecutiveUsePurpose();
		FBattleProtectAttemptResult Attempt;
		if (!FBattleVolatileRules::TryResolveProtectAttempt(
				Facts,
				RandomContext,
				Random,
				Attempt))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::RandomFailure);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (Attempt.bDrawConsumed && !TryAppendRandomDraw(Target, Attempt.Draw))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		if (!Attempt.bSucceeded)
		{
			if (Existing != nullptr)
			{
				if (!TryCleanupVolatile(
						*Battler,
						Effect.ConditionId,
						EBattleTriggerCleanupReason::Removal))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				Battler->Volatiles.RemoveAll(
					[&Effect](const FBattleConditionState& Condition)
					{
						return Condition.ConditionId == Effect.ConditionId;
					});
			}
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		if (Existing == nullptr)
		{
			FBattleTriggerSubject Source;
			if (!FBattleTriggerSubject::TryCreateBattler(Request.UserBattlerId, Source)
				|| !TryRegisterVolatile(
					*Battler,
					Effect.ConditionId,
					Effect.ConditionId.GetDefinitionId(),
					Source,
					TArray<FBattleTriggerSubject>(),
					TOptional<int32>(),
					Attempt.NextChainCounter))
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
		}
		else
		{
			if (!TrySetVolatileLayers(
					Battler->BattlerId,
					Effect.ConditionId,
					Attempt.NextChainCounter)
				|| !TrySetVolatileSuppressed(
					Battler->BattlerId,
					Effect.ConditionId,
					false))
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			Existing->LayerCount = Attempt.NextChainCounter;
		}

		FBattleEffectHookResult Result = Applied();
		Result.NumericBefore = Facts.bConsecutiveEligibleUse ? Facts.ChainCounter : 0;
		Result.NumericAfter = Attempt.NextChainCounter;
		Result.NumericDelta = Attempt.NextChainCounter - Result.NumericBefore.GetValue();
		Result.bStateMutated = true;
		return Result;
	}

	FBattleEffectHookResult FStateExecutionContext::ApplyCondition(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target)
	{
		if (Target.GetKind() != EBattleResolvedTargetKind::Battler)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleBattlerState* Battler = FindMutableBattler(Target.GetBattler().BattlerId);
		const FBattleConditionDefinition* Definition = State.Catalog.FindCondition(Effect.ConditionId);
		if (Battler == nullptr || Definition == nullptr)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleEffectHookResult Result = Applied();
		Result.NumericBefore = 0;
		Result.NumericAfter = 1;
		Result.NumericDelta = 1;
		Result.bStateMutated = true;
		if (Definition->Kind == EBattleConditionKind::MajorStatus)
		{
			if (Battler->MajorStatusId.IsValid())
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			if (FBattleMajorStatusRules::IsCanonical(Effect.ConditionId))
			{
				TOptional<int32> SleepTurns;
				if (Effect.ConditionId == FBattleMajorStatusRules::GetSleepId())
				{
					FBattleRandomContext BaseContext;
					BaseContext.BattleId = Request.BattleId;
					BaseContext.TurnId = Request.TurnId;
					BaseContext.ActionId = Request.ActionId;
					BaseContext.ResolutionId = Request.ResolutionId;
					BaseContext.RulePurpose = FBattleMajorStatusRules::GetSleepDurationPurpose();
					FBattleSleepDurationResult Duration;
					if (!FBattleMajorStatusRules::TryRollSleepDuration(
							BaseContext,
							Random,
							Duration))
					{
						SetRuntimeFailure(EBattleEffectExecutorError::RandomFailure);
						return Outcome(EBattleEffectExecutionOutcome::Failed);
					}
					SleepTurns = Duration.Turns;
				}
				FBattleTriggerSubject Owner;
				EBattleTriggerError TriggerError = EBattleTriggerError::None;
				if (!FBattleTriggerSubject::TryCreateBattler(Battler->BattlerId, Owner)
					|| !FBattleMajorStatusRules::TryRegisterTriggers(
						TriggerFramework,
						Effect.ConditionId,
						Owner,
						SleepTurns,
						TriggerError))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				DrainTriggerOutputs();
			}
			Battler->MajorStatusId = Effect.ConditionId;
			return Result;
		}
		if (Definition->Kind == EBattleConditionKind::Volatile)
		{
			if (FBattleVolatileRules::IsCanonical(Effect.ConditionId))
			{
				return ApplyCanonicalVolatile(Effect, Target, *Battler);
			}
			FBattleConditionState* ExistingVolatile = FindMutableVolatile(
				*Battler, Effect.ConditionId);
			if (ExistingVolatile != nullptr)
			{
				if (BattleGuardsAndStates::IsConsecutiveFailingVolatile(Effect.ConditionId))
				{
					Battler->Volatiles.RemoveAll(
						[&Effect](const FBattleConditionState& Condition)
						{
							return Condition.ConditionId == Effect.ConditionId;
						});
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				if (BattleGuardsAndStates::IsRefreshableVolatile(Effect.ConditionId))
				{
					ExistingVolatile->CreationOrdinal = NextConditionCreationOrdinal++;
					return Result;
				}
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			Battler->Volatiles.Add(MakeConditionState(Effect));
			return Result;
		}
		return Outcome(EBattleEffectExecutionOutcome::Failed);
	}

	FBattleEffectHookResult FStateExecutionContext::ApplyStatStage(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target)
	{
		if (Target.GetKind() != EBattleResolvedTargetKind::Battler)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleBattlerState* Battler = FindMutableBattler(Target.GetBattler().BattlerId);
		if (Battler == nullptr)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		int32 Stages = 0;
		if (!TryResolveStageChange(Effect, Target, Stages))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		const FBattleStatStageChangeResult Change = Battler->Stages.ApplyChange(Effect.Stat, Stages);
		FBattleEffectHookResult Result;
		Result.NumericBefore = Change.PreviousStage;
		Result.NumericAfter = Change.NewStage;
		Result.NumericDelta = Change.AppliedDelta;
		if (Change.Outcome == EBattleStatStageChangeOutcome::Blocked)
		{
			Result.Outcome = EBattleEffectExecutionOutcome::Capped;
			Result.bCapped = true;
			return Result;
		}
		if (Change.Outcome != EBattleStatStageChangeOutcome::Applied)
		{
			Result.Outcome = EBattleEffectExecutionOutcome::Failed;
			return Result;
		}
		Result.Outcome = EBattleEffectExecutionOutcome::Applied;
		Result.bStateMutated = true;
		Result.bCapped = Change.bClamped;
		return Result;
	}

	FBattleEffectHookResult FStateExecutionContext::SetFieldCondition(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target)
	{
		if (Target.GetKind() != EBattleResolvedTargetKind::Field)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		const FBattleConditionDefinition* Definition = State.Catalog.FindCondition(Effect.ConditionId);
		if (Definition == nullptr)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (FBattleFieldSideConditionRules::IsCanonical(Effect.ConditionId))
		{
			const EBattleConditionKind Family =
				FBattleFieldSideConditionRules::GetConditionFamily(Effect.ConditionId);
			if (Definition->Kind != Family
				|| (Family != EBattleConditionKind::Weather
					&& Family != EBattleConditionKind::Terrain
					&& Family != EBattleConditionKind::Room
					&& Family != EBattleConditionKind::FieldEffect))
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			FBattleFieldSideApplicationFacts Facts;
			Facts.RequestedConditionId = Effect.ConditionId;
			if (Family == EBattleConditionKind::Weather && Field.Weather.IsSet())
			{
				Facts.ExistingExclusiveConditionId = Field.Weather.GetValue().ConditionId;
			}
			else if (Family == EBattleConditionKind::Terrain && Field.Terrain.IsSet())
			{
				Facts.ExistingExclusiveConditionId = Field.Terrain.GetValue().ConditionId;
			}
			Facts.bRequestedAlreadyActive =
				(Family == EBattleConditionKind::Weather
					&& Field.Weather.IsSet()
					&& Field.Weather.GetValue().ConditionId == Effect.ConditionId)
				|| (Family == EBattleConditionKind::Terrain
					&& Field.Terrain.IsSet()
					&& Field.Terrain.GetValue().ConditionId == Effect.ConditionId)
				|| (Family == EBattleConditionKind::Room && HasRoom(Effect.ConditionId))
					|| (Family == EBattleConditionKind::FieldEffect && HasFieldEffect(Effect.ConditionId));
			Facts.bSnowActive = GetWeatherId()
				== FBattleFieldSideConditionRules::GetSnowId();
			Facts.bHailActive = GetWeatherId()
				== FBattleFieldSideConditionRules::GetHailId();
			Facts.bDurationExtensionActive = Effect.DurationTurns == 8;
			FBattleFieldSideApplicationResult Application;
			if (!FBattleFieldSideConditionRules::TryEvaluateApplication(Facts, Application))
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}

			if (Application.Outcome == EBattleFieldSideApplicationOutcome::ToggleOff)
			{
				if (!TryCleanupFieldSideCondition(
						Effect.ConditionId,
						TOptional<EBattleSide>(),
						EBattleTriggerCleanupReason::Removal))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				Field.Rooms.RemoveAll(
					[&Effect](const FBattleConditionState& Condition)
					{
						return Condition.ConditionId == Effect.ConditionId;
					});
				if (Effect.ConditionId == FBattleFieldSideConditionRules::GetMagicRoomId())
				{
					if (!TrySetMagicRoomSuppression(false))
					{
						return Outcome(EBattleEffectExecutionOutcome::Failed);
					}
				}
				FBattleEffectHookResult Result = Applied();
				Result.NumericBefore = 1;
				Result.NumericAfter = 0;
				Result.NumericDelta = -1;
				Result.bStateMutated = true;
				return Result;
			}
			if (Application.Outcome != EBattleFieldSideApplicationOutcome::Create
				&& Application.Outcome
					!= EBattleFieldSideApplicationOutcome::ReplaceExclusive)
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}

			if (Application.Outcome == EBattleFieldSideApplicationOutcome::ReplaceExclusive)
			{
				const FConditionId ExistingId = Family == EBattleConditionKind::Weather
					? Field.Weather.GetValue().ConditionId
					: Field.Terrain.GetValue().ConditionId;
				if (FBattleFieldSideConditionRules::IsCanonical(ExistingId)
					&& !TryCleanupFieldSideCondition(
						ExistingId,
						TOptional<EBattleSide>(),
						EBattleTriggerCleanupReason::Removal))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
			}
			if (!TryRegisterFieldSideCondition(
					Effect.ConditionId,
					TOptional<EBattleSide>(),
					Application.DurationTurns,
					Application.Layers))
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			FBattleConditionState NewCondition = MakeCanonicalConditionState(
				Effect.ConditionId,
				Application.DurationTurns,
				Application.Layers);
			if (Family == EBattleConditionKind::Weather)
			{
				Field.Weather = MoveTemp(NewCondition);
			}
			else if (Family == EBattleConditionKind::Terrain)
			{
				Field.Terrain = MoveTemp(NewCondition);
			}
			else if (Family == EBattleConditionKind::FieldEffect)
			{
				Field.Effects.Add(MoveTemp(NewCondition));
			}
			else
			{
				Field.Rooms.Add(MoveTemp(NewCondition));
			}
			if (Effect.ConditionId == FBattleFieldSideConditionRules::GetMagicRoomId())
			{
				if (!TrySetMagicRoomSuppression(true))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
			}
			bool bPublishedOwnEvents = false;
			if (Effect.ConditionId == FBattleFieldSideConditionRules::GetGravityId())
			{
				if (!TryApplyGravityStart(Target))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				bPublishedOwnEvents = true;
			}
			FBattleEffectHookResult Result = Applied();
			Result.NumericBefore = Application.Outcome
				== EBattleFieldSideApplicationOutcome::ReplaceExclusive ? 1 : 0;
			Result.NumericAfter = 1;
			Result.NumericDelta = Application.Outcome
				== EBattleFieldSideApplicationOutcome::ReplaceExclusive ? 0 : 1;
			Result.bStateMutated = true;
			Result.bPublishedOwnEvents = bPublishedOwnEvents;
			return Result;
		}
		if (Definition->Kind == EBattleConditionKind::Weather)
		{
			if (Field.Weather.IsSet()
				&& Field.Weather.GetValue().ConditionId == Effect.ConditionId)
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			if (Field.Weather.IsSet()
				&& FBattleFieldSideConditionRules::IsCanonical(
					Field.Weather.GetValue().ConditionId)
				&& !TryCleanupFieldSideCondition(
					Field.Weather.GetValue().ConditionId,
					TOptional<EBattleSide>(),
					EBattleTriggerCleanupReason::Removal))
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			Field.Weather = MakeConditionState(Effect);
		}
		else if (Definition->Kind == EBattleConditionKind::Terrain)
		{
			if (Field.Terrain.IsSet()
				&& Field.Terrain.GetValue().ConditionId == Effect.ConditionId)
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			if (Field.Terrain.IsSet()
				&& FBattleFieldSideConditionRules::IsCanonical(
					Field.Terrain.GetValue().ConditionId)
				&& !TryCleanupFieldSideCondition(
					Field.Terrain.GetValue().ConditionId,
					TOptional<EBattleSide>(),
					EBattleTriggerCleanupReason::Removal))
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			Field.Terrain = MakeConditionState(Effect);
		}
		else if (Definition->Kind == EBattleConditionKind::Room)
		{
			if (Field.Rooms.ContainsByPredicate(
				[&Effect](const FBattleConditionState& Existing)
				{
					return Existing.ConditionId == Effect.ConditionId;
				}))
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			Field.Rooms.Add(MakeConditionState(Effect));
		}
		else
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleEffectHookResult Result = Applied();
		Result.NumericBefore = 0;
		Result.NumericAfter = 1;
		Result.NumericDelta = 1;
		Result.bStateMutated = true;
		return Result;
	}

	FBattleEffectHookResult FStateExecutionContext::SetSideCondition(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target)
	{
		if (Target.GetKind() != EBattleResolvedTargetKind::Side)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleSideState* Side = FindMutableSide(Target.GetSide());
		const FBattleConditionDefinition* Definition = State.Catalog.FindCondition(Effect.ConditionId);
		if (Side == nullptr || Definition == nullptr)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		TArray<FBattleConditionState>* Collection = Definition->Kind == EBattleConditionKind::Hazard
			? &Side->Hazards
			: &Side->Conditions;
		if (FBattleFieldSideConditionRules::IsCanonical(Effect.ConditionId))
		{
			if (Definition->Kind
				!= FBattleFieldSideConditionRules::GetConditionFamily(Effect.ConditionId))
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			FBattleConditionState* Existing = Collection->FindByPredicate(
				[&Effect](const FBattleConditionState& Condition)
				{
					return Condition.ConditionId == Effect.ConditionId;
				});
			FBattleFieldSideApplicationFacts Facts;
			Facts.RequestedConditionId = Effect.ConditionId;
			Facts.bRequestedAlreadyActive = Existing != nullptr;
			Facts.ExistingLayers = Existing != nullptr ? Existing->LayerCount : 0;
			Facts.bSnowActive = GetWeatherId()
				== FBattleFieldSideConditionRules::GetSnowId();
			Facts.bHailActive = GetWeatherId()
				== FBattleFieldSideConditionRules::GetHailId();
			Facts.bDurationExtensionActive = Effect.DurationTurns == 8;
			FBattleFieldSideApplicationResult Application;
			if (!FBattleFieldSideConditionRules::TryEvaluateApplication(Facts, Application))
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			if (Application.Outcome == EBattleFieldSideApplicationOutcome::AddLayer)
			{
				if (Existing == nullptr
					|| !TryUpdateFieldSideLayers(
						Effect.ConditionId,
						Target.GetSide(),
						Application.Layers))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				const int32 PreviousLayers = Existing->LayerCount;
				Existing->LayerCount = Application.Layers;
				FBattleEffectHookResult Result = Applied();
				Result.NumericBefore = PreviousLayers;
				Result.NumericAfter = Application.Layers;
				Result.NumericDelta = Application.Layers - PreviousLayers;
				Result.bStateMutated = true;
				return Result;
			}
			if (Application.Outcome != EBattleFieldSideApplicationOutcome::Create
				|| !TryRegisterFieldSideCondition(
					Effect.ConditionId,
					Target.GetSide(),
					Application.DurationTurns,
					Application.Layers))
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			if (BattleGuardsAndStates::IsGuardSideCondition(Effect.ConditionId))
			{
				FBattleBattlerState* GuardUser = FindMutableBattler(Request.UserBattlerId);
				if (GuardUser == nullptr
					|| !HasRemainingQueuedAction()
					|| !TryAdvanceStallChainOnly(*GuardUser))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
			}
			Collection->Add(MakeCanonicalConditionState(
				Effect.ConditionId,
				Application.DurationTurns,
				Application.Layers));
			FBattleEffectHookResult Result = Applied();
			Result.NumericBefore = 0;
			Result.NumericAfter = Application.Layers;
			Result.NumericDelta = Application.Layers;
			Result.bStateMutated = true;
			return Result;
		}
		if (Collection->ContainsByPredicate(
			[&Effect](const FBattleConditionState& Existing)
			{
				return Existing.ConditionId == Effect.ConditionId;
			}))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		Collection->Add(MakeConditionState(Effect));
		FBattleEffectHookResult Result = Applied();
		Result.NumericBefore = 0;
		Result.NumericAfter = 1;
		Result.NumericDelta = 1;
		Result.bStateMutated = true;
		return Result;
	}

	FBattleEffectHookResult FStateExecutionContext::RemoveCondition(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target)
	{
		const FBattleConditionDefinition* Definition = State.Catalog.FindCondition(
			Effect.ConditionId);
		const EConditionPresence Presence = ResolveConditionPresence(
			Definition,
			Effect.ConditionId,
			Target,
			Battlers,
			Sides,
			Field);
		if (Presence == EConditionPresence::Invalid
			|| (Presence == EConditionPresence::Absent
				&& !IsOptionalAbsentRemoval(Effect)))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (Presence == EConditionPresence::Absent)
		{
			return Applied();
		}

		if (FBattleFieldSideConditionRules::IsCanonical(Effect.ConditionId))
		{
			TOptional<EBattleSide> SideOwner;
			if (Target.GetKind() == EBattleResolvedTargetKind::Side)
			{
				SideOwner = Target.GetSide();
			}
			if (!TryCleanupFieldSideCondition(
					Effect.ConditionId,
					SideOwner,
					EBattleTriggerCleanupReason::Removal))
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
		}
		bool bRemoved = false;
		if (Target.GetKind() == EBattleResolvedTargetKind::Battler)
		{
			FBattleBattlerState* Battler = FindMutableBattler(Target.GetBattler().BattlerId);
			if (Battler == nullptr || Definition == nullptr)
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			if (Definition->Kind == EBattleConditionKind::MajorStatus
				&& Battler->MajorStatusId == Effect.ConditionId)
			{
				const bool bWasSleep = Effect.ConditionId == FBattleMajorStatusRules::GetSleepId();
				if (FBattleMajorStatusRules::IsCanonical(Effect.ConditionId)
					&& !TryCleanupCanonicalStatus(*Battler))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				if (bWasSleep && !TryClearNightmareVolatile(*Battler))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				Battler->MajorStatusId = FConditionId();
				bRemoved = true;
			}
			else if (Definition->Kind == EBattleConditionKind::Volatile)
			{
				if (FBattleVolatileRules::IsCanonical(Effect.ConditionId)
					&& HasVolatile(*Battler, Effect.ConditionId)
					&& !TryCleanupVolatile(
						*Battler,
						Effect.ConditionId,
						EBattleTriggerCleanupReason::Removal))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				const int32 Removed = Battler->Volatiles.RemoveAll(
					[&Effect](const FBattleConditionState& Existing)
					{
						return Existing.ConditionId == Effect.ConditionId;
					});
				bRemoved = Removed > 0;
			}
		}
		else if (Target.GetKind() == EBattleResolvedTargetKind::Side)
		{
			FBattleSideState* Side = FindMutableSide(Target.GetSide());
			if (Side == nullptr || Definition == nullptr)
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			TArray<FBattleConditionState>& Collection =
				Definition->Kind == EBattleConditionKind::Hazard
					? Side->Hazards
					: Side->Conditions;
			const int32 Removed = Collection.RemoveAll(
				[&Effect](const FBattleConditionState& Existing)
				{
					return Existing.ConditionId == Effect.ConditionId;
				});
			bRemoved = Removed > 0;
		}
		else if (Target.GetKind() == EBattleResolvedTargetKind::Field)
		{
			if (Definition == nullptr)
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			if (Definition->Kind == EBattleConditionKind::Weather)
			{
				Field.Weather.Reset();
				bRemoved = true;
			}
			else if (Definition->Kind == EBattleConditionKind::Terrain)
			{
				Field.Terrain.Reset();
				bRemoved = true;
			}
			else if (Definition->Kind == EBattleConditionKind::Room)
			{
				bRemoved = Field.Rooms.RemoveAll(
					[&Effect](const FBattleConditionState& Existing)
					{
						return Existing.ConditionId == Effect.ConditionId;
					}) > 0;
			}
			else if (Definition->Kind == EBattleConditionKind::FieldEffect)
			{
				bRemoved = Field.Effects.RemoveAll(
					[&Effect](const FBattleConditionState& Existing)
					{
						return Existing.ConditionId == Effect.ConditionId;
					}) > 0;
			}
		}

		if (!bRemoved)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (Effect.ConditionId == FBattleFieldSideConditionRules::GetMagicRoomId())
		{
			if (!TrySetMagicRoomSuppression(false))
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
		}
		FBattleEffectHookResult Result = Applied();
		Result.NumericBefore = 1;
		Result.NumericAfter = 0;
		Result.NumericDelta = -1;
		Result.bStateMutated = true;
		return Result;
	}
}
