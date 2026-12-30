#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleDefinitions.h"
#include "Battle/BattleDirectDamage.h"
#include "Battle/BattleEvent.h"
#include "Battle/BattleFinalDamageCalculator.h"
#include "Battle/BattleHitResolver.h"
#include "Battle/BattleState.h"
#include "Battle/BattleSwitching.h"
#include "Battle/BattleTargeting.h"

/** Typed outcome from one reached C05B gate or effect application. */
enum class EBattleEffectExecutionOutcome : uint8
{
	Applied = 0,
	ChanceFailed = 1,
	Unreachable = 2,
	Protected = 3,
	Immune = 4,
	Blocked = 5,
	Failed = 6,
	Capped = 7,
	Prevented = 8,
	Deferred = 9,
	Invalid = 255
};

/** Typed reason an effect request could not complete atomically. */
enum class EBattleEffectExecutorError : uint8
{
	None = 0,
	InvalidRequest = 1,
	InvalidMoveDefinition = 2,
	InvalidTarget = 3,
	InvalidHookResult = 4,
	RandomFailure = 5,
	HitResolutionFailure = 6,
	DamageResolutionFailure = 7,
	ArithmeticOverflow = 8
};

/** Complete typed hook result; mutation facts are populated only when state changed. */
struct FBattleEffectHookResult
{
	EBattleEffectExecutionOutcome Outcome = EBattleEffectExecutionOutcome::Invalid;
	FDefinitionId RuleId;
	TOptional<int64> NumericBefore;
	TOptional<int64> NumericAfter;
	TOptional<int64> NumericDelta;
	bool bStateMutated = false;
	bool bCapped = false;
	bool bAffectsSubstitute = false;
	bool bSubstituteBroken = false;
	bool bDefersMove = false;
	/** The effect already recorded its own events, so the executor adds none for it. */
	bool bPublishedOwnEvents = false;
};

/** One ordered event-shaped record materialized by the engine after execution succeeds. */
struct FBattleEffectExecutionEvent
{
	EBattleEventType Type = EBattleEventType::EffectFailed;
	EBattleEventCause Cause = EBattleEventCause::Move;
	EBattleEffectExecutionOutcome Outcome = EBattleEffectExecutionOutcome::Invalid;
	TOptional<FBattleEventSource> SourceOverride;
	TArray<FBattleEventTarget> Targets;
	TOptional<int64> NumericBefore;
	TOptional<int64> NumericAfter;
	TOptional<int64> NumericDelta;
	TOptional<EBattleStat> AffectedStat;
	TOptional<FConditionId> AffectedConditionId;
	TOptional<uint16> HitIndex;
	TOptional<uint16> HitCount;
	/** Set for a change on the bench: only this trainer may see the event. */
	FTrainerId OwningTrainerOnlyId;
};

/** One reached Switch descriptor retained for C06A production resolution. */
struct FBattleSwitchEffectIntent
{
	EBattleSwitchKind Kind = EBattleSwitchKind::Forced;
	int32 EffectEventIndex = INDEX_NONE;
	FBattleResolvedTarget Target;
	bool bApplied = false;
	EBattleSwitchBlockReason BlockReason = EBattleSwitchBlockReason::None;
	FPartySlotId SelectedPartySlotId;
	FBattlerId IncomingBattlerId;
	FBattleEventTarget OutgoingTarget;
	FBattleEventTarget IncomingTarget;
};

/** Stable bridge from one reached R5 descriptor to staged held-item resolution. */
struct FBattleHeldItemMoveEffectIntent
{
	EBattleMoveHeldItemOperation Operation = EBattleMoveHeldItemOperation::Invalid;
	int32 EffectEventIndex = INDEX_NONE;
	FBattleResolvedTarget Target;
};

/** Immutable input for one already committed and targeted Fight action. */
struct FBattleEffectExecutionRequest
{
	FBattleId BattleId;
	FTurnId TurnId;
	FActionId ActionId;
	FResolutionId ResolutionId;
	FBattlerId UserBattlerId;
	FActiveSlotId UserSlotId;
	const FBattleMoveDefinition* Move = nullptr;
	TArray<FBattleResolvedTarget> Targets;
};

/** Complete successful C05B result before public event ordinals are assigned. */
struct FBattleEffectExecutionResult
{
	bool bValid = false;
	int32 TotalActualDamage = 0;
	TArray<int32> CompletedHitsPerDamageTarget;
	TArray<FBattleEffectExecutionEvent> Events;
	TArray<FBattleSwitchEffectIntent> SwitchIntents;
	TArray<FBattleHeldItemMoveEffectIntent> HeldItemMoveIntents;
	/** True when a first-turn charge was stored and the remaining move effects must wait. */
	bool bMoveDeferred = false;
	/** True when the move passed every gate and its accuracy check for at least one target. */
	bool bReachedTarget = false;
	/** Set when the move ended the wild battle (Teleport): why the battle ends. */
	TOptional<EBattleOutcomeCause> EscapeCause;
};

/**
 * Complete owned mutation plan produced by one effect execution. It contains no
 * request pointers, references, or array views and is safe to retain until the
 * enclosing action checkpoint has finished preparing.
 */
struct FBattleEffectExecutionPlan
{
	FBattleEffectExecutionResult Result;
	TArray<FBattleBattlerState> Battlers;
	TArray<FBattleActivePositionState> ActivePositions;
	TArray<FBattleMoveRedirectionRegistration> MoveRedirectionRegistrations;
	TArray<FBattleAllyActionPowerModifierRegistration>
		AllyActionPowerModifierRegistrations;
	FBattleFieldState Field;
	TArray<FBattleSideState> Sides;
	FBattleTriggerFramework TriggerFramework;
	FBattleAbilityItemRevealTracker AbilityItemRevealTracker;
	FBattleHeldItemLedger HeldItemLedger;
	uint64 NextConditionCreationOrdinal = 1;
	uint64 NextTriggerReentrancyToken = 1;
	/** Battlers knocked out of Fly or Bounce, whose waiting second turn must not run. */
	TArray<FBattlerId> ReleaseCanceledBattlerIds;
};

/**
 * Narrow future-rule seam used by the pure executor. The production adapter stages
 * mutable state and commits it only after the complete execution succeeds.
 */
enum class EBattlePreTypeAbilityImmunityOutcome : uint8
{
	NotApplicable = 0,
	Immune = 1
};

class IBattleEffectExecutionContext
{
public:
	virtual ~IBattleEffectExecutionContext() = default;

	/** Validates all context-owned references and dynamic inputs before execution can draw or mutate. */
	virtual bool PrevalidateRequest(const FBattleEffectExecutionRequest& Request) const = 0;

	virtual FBattleEffectHookResult CheckReachability(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target) = 0;
	virtual FBattleEffectHookResult CheckProtection(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target) = 0;
	virtual FBattleEffectHookResult CheckTryHit(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target) = 0;
	/** A reached Ability gate may stage a boost while consuming the hit. */
	virtual bool TryApplyPreTypeAbilityImmunity(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target,
		EBattlePreTypeAbilityImmunityOutcome& OutOutcome)
	{
		(void)Move;
		(void)Target;
		OutOutcome = EBattlePreTypeAbilityImmunityOutcome::NotApplicable;
		return true;
	}
	virtual FBattleEffectHookResult CheckMoveImmunity(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target) = 0;
	virtual FBattleEffectHookResult CheckAbilityImmunity(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target) = 0;
	virtual FBattleEffectHookResult CheckItemImmunity(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target) = 0;
	/** Magnet Rise / Telekinesis: Ground immunity from an airborne volatile unless forced to ground. */
	virtual FBattleEffectHookResult CheckVolatileImmunity(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target)
	{
		(void)Move;
		(void)Target;
		FBattleEffectHookResult Result;
		Result.Outcome = EBattleEffectExecutionOutcome::Applied;
		return Result;
	}
	virtual FBattleEffectHookResult ApplyProtectionBreaking(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target) = 0;

	virtual bool TryBuildAccuracyInput(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target,
		FBattleAccuracyCheckInput& OutInput) = 0;
	virtual bool TryBuildCriticalInput(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target,
		FBattleCriticalCheckInput& OutInput) = 0;
	virtual bool TryBuildDamageInput(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target,
		bool bSpreadAcrossMultipleTargets,
		FBattleFinalDamageInput& OutInput) = 0;
	virtual bool TryBuildActualCriticalDamageInput(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target,
		bool bSpreadAcrossMultipleTargets,
		bool bActualCritical,
		FBattleFinalDamageInput& OutInput)
	{
		(void)bActualCritical;
		return TryBuildDamageInput(Move, Target, bSpreadAcrossMultipleTargets, OutInput);
	}
	virtual bool TryApplyReachedContactAbility(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target,
		int64 ActualRemoved,
		bool bAffectsSubstitute,
		uint16 HitIndex)
	{
		(void)Move;
		(void)Target;
		(void)ActualRemoved;
		(void)bAffectsSubstitute;
		(void)HitIndex;
		return true;
	}
	virtual bool TryApplyCriticalAbilityReaction(
		const FBattleResolvedTarget& Target,
		bool bActualCritical,
		int64 ActualRemoved,
		bool bAffectsSubstitute,
		uint16 HitIndex)
	{
		(void)Target;
		(void)bActualCritical;
		(void)ActualRemoved;
		(void)bAffectsSubstitute;
		(void)HitIndex;
		return true;
	}
	virtual bool TryApplyHitVolatileReactions(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target,
		int64 ActualRemoved,
		bool bAffectsSubstitute,
		uint16 HitIndex)
	{
		(void)Move;
		(void)Target;
		(void)ActualRemoved;
		(void)bAffectsSubstitute;
		(void)HitIndex;
		return true;
	}
	/** Runs once after every target of a damaging move took its hits and their added effects. */
	virtual bool TryApplyPendingDestinyBond()
	{
		return true;
	}
	virtual bool TryApplyStatDropAbilityReaction(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target,
		int32 AppliedDelta,
		uint16 HitIndex)
	{
		(void)Effect;
		(void)Target;
		(void)AppliedDelta;
		(void)HitIndex;
		return true;
	}
	/** Synchronize: runs after a move gave the target a status and before its immediate update. */
	virtual bool TryApplyStatusAbilityReaction(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target)
	{
		(void)Effect;
		(void)Target;
		return true;
	}
	/** Liquid Ooze: whether HP drained from this target damages the drainer instead. */
	virtual bool IsDrainReversed(const FBattleResolvedTarget& DrainedTarget) const
	{
		(void)DrainedTarget;
		return false;
	}
	/** Liquid Ooze: damages the move's user by the amount the drain would have healed. */
	virtual bool TryApplyReversedDrain(
		const FBattleResolvedTarget& DrainedTarget,
		int32 Damage)
	{
		(void)DrainedTarget;
		(void)Damage;
		return true;
	}
	/** Stench: a secondary effect the user's ability adds to the move, when it adds one. */
	virtual bool TryGetAddedSecondaryEffect(
		const FBattleMoveDefinition& Move,
		TOptional<FBattleMoveEffectDescriptor>& OutEffect) const
	{
		(void)Move;
		OutEffect.Reset();
		return true;
	}
	/** Magnitude: makes the use's one power roll before any target is checked. */
	virtual bool TryPrepareMovePower(const FBattleMoveDefinition& Move)
	{
		(void)Move;
		return true;
	}
	/** Tri Attack: picks one status after the roll passed; unset when it cannot apply to the target. */
	virtual bool TryPickRandomMajorStatus(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target,
		TOptional<FBattleMoveEffectDescriptor>& OutStatusEffect)
	{
		(void)Effect;
		(void)Target;
		OutStatusEffect.Reset();
		return true;
	}
	/** Marks the narrow interval in which ApplyHpDelta represents one direct move hit. */
	virtual void SetDirectMoveDamageHit(bool bActive)
	{
		(void)bActive;
	}

	virtual bool IsSourceAbleToContinue() const = 0;
	virtual bool IsTargetAbleToContinue(const FBattleResolvedTarget& Target) const = 0;
	/** Resolves whether a staged context should omit a setup-only descriptor. */
	virtual bool TryShouldSkipEffectDescriptor(
		const FBattleMoveEffectDescriptor& Effect,
		bool& OutShouldSkip)
	{
		(void)Effect;
		OutShouldSkip = false;
		return true;
	}
	virtual FBattleEffectHookResult CheckEffectEligibility(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target) = 0;
	virtual bool TrySilentlySkipTargetedEffect(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target,
		bool bBeforeChance,
		bool& OutSkip)
	{
		(void)Effect;
		(void)Target;
		(void)bBeforeChance;
		OutSkip = false;
		return true;
	}
	/** Serene Grace: the secondary chance numerator the roll compares against. */
	virtual bool TryGetSecondaryChanceNumerator(
		const FBattleMoveEffectDescriptor& Effect,
		int32& OutNumerator)
	{
		OutNumerator = Effect.ChanceNumerator;
		return true;
	}
	/** Skill Link: a forced multi-hit count; 0 keeps the ordinary 2-5 roll. */
	virtual bool TryGetForcedMultiHitCount(
		const FBattleMoveEffectDescriptor& MultiHit,
		int32& OutCount)
	{
		(void)MultiHit;
		OutCount = 0;
		return true;
	}
	/** Moonlight and Synthesis: replaces the authored heal when it depends on the weather. */
	virtual bool TryAdjustHealAmount(
		const FBattleMoveEffectDescriptor& Effect,
		int32 MaximumHP,
		int32& InOutHeal)
	{
		(void)Effect;
		(void)MaximumHP;
		(void)InOutHeal;
		return true;
	}
	virtual bool TryGetHp(
		const FBattleResolvedTarget& Target,
		int32& OutCurrentHP,
		int32& OutMaximumHP) const = 0;
	/** Reads the user and target facts needed by one direct-damage hit. */
	virtual bool TryGetDirectDamageFacts(
		const FBattleResolvedTarget& Target,
		FBattleDirectDamageFacts& OutFacts) const
	{
		(void)Target;
		OutFacts = FBattleDirectDamageFacts();
		return false;
	}
	/** Psywave: makes the percentage roll of one direct-damage hit before its facts are read. */
	virtual bool TryRollDirectDamage(
		EBattleDirectDamageKind Kind,
		const FBattleResolvedTarget& Target)
	{
		(void)Kind;
		(void)Target;
		return true;
	}
	virtual FBattleEffectHookResult ApplyHpDelta(
		const FBattleResolvedTarget& Target,
		int32 RequestedDelta) = 0;
	virtual FBattleEffectHookResult ApplyNonHpEffect(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target) = 0;
	virtual void RunImmediateUpdate(const FBattleResolvedTarget& Target) = 0;
	/** Lets a void immediate-update hook report an atomic runtime failure. */
	virtual bool IsRuntimeValid() const
	{
		return true;
	}
	/** Returns the typed failure retained by a staged context. */
	virtual EBattleEffectExecutorError GetRuntimeError() const
	{
		return EBattleEffectExecutorError::InvalidHookResult;
	}
	virtual bool TryBuildEventTarget(
		const FBattleResolvedTarget& Target,
		FBattleEventTarget& OutTarget) const = 0;
};

/** Deterministic reusable C05B executor. */
class FBattleEffectExecutor
{
public:
	[[nodiscard]] static bool TryExecute(
		const FBattleEffectExecutionRequest& Request,
		IBattleEffectExecutionContext& Context,
		IBattleRandom& Random,
		FBattleEffectExecutionResult& OutResult,
		EBattleEffectExecutorError& OutError);

	/** Executes against staged copies of engine-owned state and commits only on success. */
	[[nodiscard]] static bool TryExecuteAgainstState(
		const FBattleEffectExecutionRequest& Request,
		FBattleEngineState& State,
		FBattleEffectExecutionResult& OutResult,
		EBattleEffectExecutorError& OutError);

	/** Prepares all executor-owned mutation against a caller-owned random source. */
	[[nodiscard]] static bool TryPrepareAgainstState(
		const FBattleEffectExecutionRequest& Request,
		const FBattleEngineState& State,
		IBattleRandom& Random,
		FBattleEffectExecutionPlan& OutPlan,
		EBattleEffectExecutorError& OutError);

	/** Applies one successfully prepared plan using assignment-only mutation. */
	static void ApplyPreparedPlan(
		FBattleEngineState& State,
		FBattleEffectExecutionPlan&& Plan);

	[[nodiscard]] static FDefinitionId GetAccuracyRulePurpose();
	[[nodiscard]] static FDefinitionId GetCriticalRulePurpose();
	[[nodiscard]] static FDefinitionId GetDamageRandomRulePurpose();
	[[nodiscard]] static FDefinitionId GetMultiHitRulePurpose();
	[[nodiscard]] static FDefinitionId GetSecondaryChanceRulePurpose();
};
