#pragma once

#include "Battle/BattleEffectExecutor.h"

struct FBattleEffectiveTypes;
struct FBattleMoveUserHitQualifiers;

namespace BattleEffectExecutorPrivate
{
	class FStateExecutionContext final : public IBattleEffectExecutionContext
	{
	public:
		FStateExecutionContext(
			const FBattleEffectExecutionRequest& InRequest,
			const FBattleEngineState& InState,
			IBattleRandom& InRandom);

		void MovePreparedState(FBattleEffectExecutionPlan& OutPlan);

		void BindExecutionResult(FBattleEffectExecutionResult& InResult);

		bool TryResolveForcedSwitches(
			FBattleEffectExecutionResult& Result,
			EBattleEffectExecutorError& OutError);

		bool TryResolveHeldItemMoveIntents(
			FBattleEffectExecutionResult& Result,
			EBattleEffectExecutorError& OutError);

		/** Starts, continues, or ends a RampageLock move's lock after the move resolves. */
		bool TryApplyPostMoveRampage(
			FBattleEffectExecutionResult& Result,
			EBattleEffectExecutorError& OutError);

		/** Faints a living user of a UserFaintsOnUse move, or of a UserFaintsOnHit move that hit. */
		bool TryApplyPostMoveUserFaint(
			FBattleEffectExecutionResult& Result,
			EBattleEffectExecutorError& OutError);

		/** Hurts the user of a crash move that hit no target (BattleEffectExecutorCrashDamage.cpp). */
		bool TryApplyPostMoveCrash(
			FBattleEffectExecutionResult& Result,
			EBattleEffectExecutorError& OutError);

		/** Starts, continues, or ends Rollout's lock (BattleEffectExecutorRollout.cpp). */
		bool TryApplyPostMoveRollout(
			FBattleEffectExecutionResult& Result,
			EBattleEffectExecutorError& OutError);

		/** Curse, Perish Song, Uproar, and Nightmare wake cleanup (BattleEffectExecutorSleepAndCountdowns.cpp). */
		bool TryApplyPostMoveUproar(
			FBattleEffectExecutionResult& Result,
			EBattleEffectExecutorError& OutError);

		/** Consumes Stockpile layers after Spit Up finishes (BattleEffectExecutorStockpile.cpp). */
		bool TryApplyPostMoveStockpileConsume(
			FBattleEffectExecutionResult& Result,
			EBattleEffectExecutorError& OutError);

		/**
		 * Fails a move whose use rule is not met, or that has no damage to return
		 * (BattleEffectExecutorUseRule.cpp).
		 */
		bool TryApplyUseRuleFailure(
			FBattleEffectExecutionResult& Result,
			bool& bOutFailed,
			EBattleEffectExecutorError& OutError) const;

		bool TryApplyPostMoveLifeOrbRecoil(
			FBattleEffectExecutionResult& Result,
			EBattleEffectExecutorError& OutError);

		/** First active battler (slot order) whose Damp the current move does not ignore, or null. */
		bool TryFindActiveDampHolder(
			const FBattleBattlerState*& OutHolder,
			FActiveSlotId& OutSlotId) const;
		/** Damp: fails a self-fainting move before it runs (BattleEffectExecutorAbilityDamp.cpp). */
		bool TryApplyDampPrevention(
			FBattleEffectExecutionResult& Result,
			bool& bOutPrevented,
			EBattleEffectExecutorError& OutError);

		/** Burn Up: fails for a user without the move's type (BattleEffectExecutorTypeLoss.cpp). */
		bool TryApplyTypeLossFailure(
			FBattleEffectExecutionResult& Result,
			bool& bOutPrevented,
			EBattleEffectExecutorError& OutError) const;
		/** Burn Up: the user stops having the move's type. */
		FBattleEffectHookResult ApplyTypeLoss(const FBattleResolvedTarget& Target);
		/** Smack Down: whether the target is off the ground (BattleEffectExecutorGroundTarget.cpp). */
		bool TryCanGroundTarget(const FBattleResolvedTarget& Target, bool& bOutCanGround) const;
		FBattleEffectHookResult ApplyGroundTarget(const FBattleResolvedTarget& Target);
		/** Teleport: ends a wild battle the user may leave (BattleEffectExecutorEscape.cpp). */
		FBattleEffectHookResult ApplyEndWildBattle(const FBattleResolvedTarget& Target);
		/** Splash: works without changing or reporting anything (BattleEffectExecutorNoEffect.cpp). */
		FBattleEffectHookResult ApplyNoEffect() const;
		/** Whether a UserFaintsOnHit move hit its target (BattleEffectExecutorUserFaint.cpp). */
		bool DidUserFaintMoveHit(const FBattleEffectExecutionResult& Result) const;
		/** Ends the target's Fly or Bounce and asks for its second turn to be canceled. */
		bool TryLandTarget(FBattleBattlerState& Battler);
		/** Adds a marker condition without triggers and reports it. */
		FBattleEffectHookResult ApplyMarkerVolatile(
			const FConditionId& MarkerId,
			const FBattleResolvedTarget& Target);
		/** Lock-On / Mind Reader: registers Condition.LockOn on the user targeting Target (BattleEffectExecutorHitControl.cpp). */
		FBattleEffectHookResult ApplyLockOnTarget(const FBattleResolvedTarget& Target);
		/** Removes Magnet Rise and Telekinesis with cleanup and StatusChanged events (BattleEffectExecutorHitControl.cpp). */
		bool TryRemoveAirborneVolatiles(
			FBattleBattlerState& Battler,
			EBattleEventCause Cause);
		/** Emits Gravity's FieldEffectChanged event, lands Fly/Bounce, and removes airborne volatiles (BattleEffectExecutorHitControl.cpp). */
		bool TryApplyGravityStart(const FBattleResolvedTarget& FieldTarget);

		/** Batch 30 type- and Ability-change effects (BattleEffectExecutorTypesAndAbilities.cpp). */
		FBattleEffectHookResult ApplyChangeTargetType(const FBattleResolvedTarget& Target);
		FBattleEffectHookResult ApplyCopyTargetTypes(const FBattleResolvedTarget& Target);
		FBattleEffectHookResult ApplyChangeUserTypeToFirstMove(const FBattleResolvedTarget& Target);
		FBattleEffectHookResult ApplyChangeUserTypeToResistLastMove(const FBattleResolvedTarget& Target);
		FBattleEffectHookResult ApplyChangeUserTypeByTerrain(const FBattleResolvedTarget& Target);
		FBattleEffectHookResult ApplySetTargetAbilityToInsomnia(const FBattleResolvedTarget& Target);
		FBattleEffectHookResult ApplySuppressTargetAbility(const FBattleResolvedTarget& Target);
		FBattleEffectHookResult ApplyCopyTargetAbility(const FBattleResolvedTarget& Target);

		/** Whether another living active battler still has an unstarted action this turn (BattleEffectExecutorGuardsAndStates.cpp). */
		bool HasRemainingQueuedAction() const;
		/** Quick Guard / Wide Guard: advances the shared Protect stall chain without rolling. */
		bool TryAdvanceStallChainOnly(FBattleBattlerState& User);
		/** Endure: uses the shared Protect stall chain and registers Condition.Endure. */
		FBattleEffectHookResult ApplyEndure(
			const FBattleMoveEffectDescriptor& Effect,
			const FBattleResolvedTarget& Target);
		/** Endure: keeps the holder at 1 HP against lethal direct move damage. */
		void TryApplyEndureFaintPrevention(
			const FBattleBattlerState& Battler,
			int32& InOutDamage) const;
		/** Consumes Charge after any move other than Charge completes (BattleEffectExecutorGuardsAndStates.cpp). */
		bool TryApplyPostMoveChargeConsume(
			FBattleEffectExecutionResult& Result,
			EBattleEffectExecutorError& OutError);
		/** Copies Condition.LaserFocus (with canonical EndTurn trigger) from Target to User. */
		bool TrySyncCopiedLaserFocus(
			const FBattleBattlerState& Target,
			FBattleBattlerState& User);

		virtual bool PrevalidateRequest(
			const FBattleEffectExecutionRequest& CandidateRequest) const override;

		virtual FBattleEffectHookResult CheckReachability(
			const FBattleMoveDefinition& Move,
			const FBattleResolvedTarget& Target) override;

		virtual FBattleEffectHookResult CheckProtection(
			const FBattleMoveDefinition& Move,
			const FBattleResolvedTarget& Target) override;

		virtual FBattleEffectHookResult CheckTryHit(
			const FBattleMoveDefinition& Move,
			const FBattleResolvedTarget& Target) override;
		virtual bool TryApplyPreTypeAbilityImmunity(
			const FBattleMoveDefinition& Move,
			const FBattleResolvedTarget& Target,
			EBattlePreTypeAbilityImmunityOutcome& OutOutcome) override;

		virtual FBattleEffectHookResult CheckMoveImmunity(
			const FBattleMoveDefinition& Move,
			const FBattleResolvedTarget& Target) override;

		virtual FBattleEffectHookResult CheckAbilityImmunity(
			const FBattleMoveDefinition& Move,
			const FBattleResolvedTarget& Target) override;

		virtual FBattleEffectHookResult CheckItemImmunity(
			const FBattleMoveDefinition& Move,
			const FBattleResolvedTarget& Target) override;

		virtual FBattleEffectHookResult CheckVolatileImmunity(
			const FBattleMoveDefinition& Move,
			const FBattleResolvedTarget& Target) override;

		virtual FBattleEffectHookResult ApplyProtectionBreaking(
			const FBattleMoveDefinition& Move,
			const FBattleResolvedTarget& Target) override;

		virtual bool TryBuildAccuracyInput(
			const FBattleMoveDefinition& Move,
			const FBattleResolvedTarget& Target,
			FBattleAccuracyCheckInput& OutInput) override;

		virtual bool TryBuildCriticalInput(
			const FBattleMoveDefinition& Move,
			const FBattleResolvedTarget& Target,
			FBattleCriticalCheckInput& OutInput) override;

		virtual bool TryBuildDamageInput(
			const FBattleMoveDefinition& Move,
			const FBattleResolvedTarget& Target,
			const bool bSpreadAcrossMultipleTargets,
			FBattleFinalDamageInput& OutInput) override;
		virtual bool TryBuildActualCriticalDamageInput(
			const FBattleMoveDefinition& Move,
			const FBattleResolvedTarget& Target,
			bool bSpreadAcrossMultipleTargets,
			bool bActualCritical,
			FBattleFinalDamageInput& OutInput) override;
		/** Magnitude's one roll per use (BattleEffectExecutorMagnitude.cpp). */
		virtual bool TryPrepareMovePower(const FBattleMoveDefinition& Move) override;
		/** Psywave's one roll per hit (BattleEffectExecutorRandomLevelDamage.cpp). */
		virtual bool TryRollDirectDamage(
			EBattleDirectDamageKind Kind,
			const FBattleResolvedTarget& Target) override;
		/** Tri Attack's status after its roll passed (BattleEffectExecutorRandomStatus.cpp). */
		virtual bool TryPickRandomMajorStatus(
			const FBattleMoveEffectDescriptor& Effect,
			const FBattleResolvedTarget& Target,
			TOptional<FBattleMoveEffectDescriptor>& OutStatusEffect) override;
		virtual bool TryApplyReachedContactAbility(
			const FBattleMoveDefinition& Move,
			const FBattleResolvedTarget& Target,
			int64 ActualRemoved,
			bool bAffectsSubstitute,
			uint16 HitIndex) override;
		virtual bool TryApplyCriticalAbilityReaction(
			const FBattleResolvedTarget& Target,
			bool bActualCritical,
			int64 ActualRemoved,
			bool bAffectsSubstitute,
			uint16 HitIndex) override;
		virtual bool TryApplyHitVolatileReactions(
			const FBattleMoveDefinition& Move,
			const FBattleResolvedTarget& Target,
			int64 ActualRemoved,
			bool bAffectsSubstitute,
			uint16 HitIndex) override;
		/** Destiny Bond: knocks the user out once the whole move is done, so a spread move still hits every target. */
		virtual bool TryApplyPendingDestinyBond() override;
		virtual bool TryApplyStatDropAbilityReaction(
			const FBattleMoveEffectDescriptor& Effect,
			const FBattleResolvedTarget& Target,
			int32 AppliedDelta,
			uint16 HitIndex) override;
		virtual bool TryApplyStatusAbilityReaction(
			const FBattleMoveEffectDescriptor& Effect,
			const FBattleResolvedTarget& Target) override;
		virtual bool IsDrainReversed(const FBattleResolvedTarget& DrainedTarget) const override;
		virtual bool TryApplyReversedDrain(
			const FBattleResolvedTarget& DrainedTarget,
			int32 Damage) override;
		virtual bool TryGetAddedSecondaryEffect(
			const FBattleMoveDefinition& Move,
			TOptional<FBattleMoveEffectDescriptor>& OutEffect) const override;

		virtual void SetDirectMoveDamageHit(const bool bActive) override;

		virtual bool IsRuntimeValid() const override;

		virtual EBattleEffectExecutorError GetRuntimeError() const override;

		virtual bool IsSourceAbleToContinue() const override;

		virtual bool IsTargetAbleToContinue(const FBattleResolvedTarget& Target) const override;

		virtual bool TryShouldSkipEffectDescriptor(
			const FBattleMoveEffectDescriptor& Effect,
			bool& OutShouldSkip) override;

		virtual FBattleEffectHookResult CheckEffectEligibility(
			const FBattleMoveEffectDescriptor& Effect,
			const FBattleResolvedTarget& Target) override;
		virtual bool TrySilentlySkipTargetedEffect(
			const FBattleMoveEffectDescriptor& Effect,
			const FBattleResolvedTarget& Target,
			bool bBeforeChance,
			bool& OutSkip) override;
		virtual bool TryGetSecondaryChanceNumerator(
			const FBattleMoveEffectDescriptor& Effect,
			int32& OutNumerator) override;
		virtual bool TryGetForcedMultiHitCount(
			const FBattleMoveEffectDescriptor& MultiHit,
			int32& OutCount) override;

		virtual bool TryAdjustHealAmount(
			const FBattleMoveEffectDescriptor& Effect,
			int32 MaximumHP,
			int32& InOutHeal) override;

		virtual bool TryGetHp(
			const FBattleResolvedTarget& Target,
			int32& OutCurrentHP,
			int32& OutMaximumHP) const override;

		virtual bool TryGetDirectDamageFacts(
			const FBattleResolvedTarget& Target,
			FBattleDirectDamageFacts& OutFacts) const override;

		virtual FBattleEffectHookResult ApplyHpDelta(
			const FBattleResolvedTarget& Target,
			const int32 RequestedDelta) override;

		virtual FBattleEffectHookResult ApplyNonHpEffect(
			const FBattleMoveEffectDescriptor& Effect,
			const FBattleResolvedTarget& Target) override;

		virtual void RunImmediateUpdate(const FBattleResolvedTarget& Target) override;

		virtual bool TryBuildEventTarget(
			const FBattleResolvedTarget& Target,
			FBattleEventTarget& OutTarget) const override;

	private:
		static FBattleEffectHookResult Applied();

		static FBattleEffectHookResult Outcome(const EBattleEffectExecutionOutcome Value);

		const FBattleBattlerState* FindBattler(const FBattlerId Id) const;

		bool TryResolveMoveUserHitQualifiers(
			const FBattleMoveDefinition& Move,
			FBattleMoveUserHitQualifiers& OutQualifiers) const;

		/** The move's power before modifiers, from its power rule (BattleEffectExecutorMovePower.cpp). */
		bool TryResolveMovePower(
			const FBattleMoveDefinition& Move,
			const FBattleBattlerState& User,
			const FBattleBattlerState& Target,
			FActiveSlotId TargetSlotId,
			int32& OutPower);

		FBattleBattlerState* FindMutableBattler(const FBattlerId Id);

		const FBattleActivePositionState* FindActiveForBattler(const FBattlerId Id) const;

		FBattleActivePositionState* FindMutableActivePosition(const FActiveSlotId Id);

		FBattleSideState* FindMutableSide(const EBattleSide Side);

		const FBattleSideState* FindSide(const EBattleSide Side) const;

		/** The weather whose effects apply now; invalid while Cloud Nine suppresses it. */
		FConditionId GetWeatherId() const;

		FConditionId GetTerrainId() const;

		bool HasRoom(const FConditionId& RoomId) const;
		/** Whether this non-Room field effect is active (BattleEffectExecutorFieldPower.cpp). */
		bool HasFieldEffect(const FConditionId& ConditionId) const;

		bool HasSideCondition(const EBattleSide Side, const FConditionId& ConditionId) const;

		TArray<FConditionId> GetSideConditionIds(const EBattleSide Side) const;

		bool TryIsGrounded(
			const FBattleBattlerState& Battler,
			bool& bOutGrounded,
			const bool bAbilityIgnoredForMove = false,
			bool* bOutLevitateMadeAirborne = nullptr) const;

		bool ShouldIgnoreLevitateForCurrentMove(
			const FBattleBattlerState& Defender) const;

		/** Whether the current move's user ignores (Mold Breaker) the holder's matching hook. */
		bool TryIsAbilityHookIgnoredForMove(
			const FBattleBattlerState& Holder,
			EBattleTriggerPhase Phase,
			EBattleAbilityItemHookPoint HookPoint,
			bool& bOutIgnored) const;

		/** Water/Volt Absorb, Dry Skin, and Sturdy's one-hit knockout immunity (AbilityMoveImmunity.cpp). */
		bool TryApplyAbilityMoveImmunity(
			const FBattleMoveDefinition& Move,
			const FBattleResolvedTarget& Target,
			FBattleBattlerState& Defender,
			const FBattleActivePositionState& Active,
			EBattlePreTypeAbilityImmunityOutcome& OutOutcome);

		/** Battle Armor and Shell Armor (BattleEffectExecutorAbilityDamageTaken.cpp). */
		bool TryIsCriticalBlockedByAbility(
			const FBattleResolvedTarget& Target,
			bool& bOutBlocked) const;

		/** Sturdy: lowers a full-HP knockout to leave 1 HP. */
		bool TryApplySturdyFaintPrevention(
			FBattleBattlerState& Battler,
			int32& InOutDamage);

		/** Hustle, Solar Power (offensive stat); Sheer Force, Sand Force, Analytic (power). */
		bool TryAppendAttackerAbilityModifiers(
			const FBattleMoveDefinition& Move,
			const FBattleBattlerState& User,
			FActiveSlotId TargetSlotId,
			bool bActualDamageBuild,
			FBattleFinalDamageInput& InOutInput);
		/** Adds the base-power cut of Water Sport and Mud Sport (BattleEffectExecutorFieldPower.cpp). */
		bool TryAppendFieldEffectPowerModifiers(
			const FBattleMoveDefinition& Move,
			FActiveSlotId TargetSlotId,
			FBattleFinalDamageInput& InOutInput);
		/** Adds the user's damage-boost item at this hook point (BattleEffectExecutorItemDamageBoost.cpp). */
		bool TryAppendItemDamageBoost(
			const FBattleMoveDefinition& Move,
			const FBattleBattlerState& User,
			EBattleAbilityItemHookPoint HookPoint,
			bool bActualDamageBuild,
			FBattleFinalDamageInput& InOutInput);
		/** Analytic: no other active battler still has a move to use this turn. */
		bool IsLastToMoveThisTurn(FBattlerId UserBattlerId) const;
		/** Sheer Force: the user's ability drops this secondary effect before its roll. */
		bool IsSecondaryRemovedBySheerForce(const FBattleMoveEffectDescriptor& Effect) const;
		/** Screens, Safeguard, Mist: the move's flag or the user's Infiltrator passes them. */
		bool MoveInfiltrates(const FBattleMoveDefinition& Move) const;
		/** Substitute: the move's or effect's flag, or the user's Infiltrator, passes it. */
		bool MoveBypassesSubstitute(
			const FBattleMoveDefinition& Move,
			const FBattleMoveEffectDescriptor* Effect) const;
		/** Unaware: clears the stage set the user's or the target's ability ignores. */
		bool TryApplyUnawareStages(
			const FBattleBattlerState& User,
			const FBattleBattlerState& Target,
			FBattleStatStages& InOutAttackerStages,
			FBattleStatStages& InOutDefenderStages) const;
		/**
		 * Type effectiveness of the move against the target's current types, with the user's
		 * Scrappy and a target held on the ground.
		 */
		bool TryGetMoveEffectivenessForUser(
			const FBattleMoveDefinition& Move,
			const FBattleBattlerState& User,
			const FBattleBattlerState& Target,
			const FBattleEffectiveTypes& TargetTypes,
			FBattleTypeEffectiveness& OutEffectiveness) const;
		/** Whether the user's Mold Breaker ignores the defender's hook at this point. */
		bool TryIsDefenderAbilityHookIgnored(
			const FBattleBattlerState& User,
			const FBattleBattlerState& Defender,
			EBattleTriggerPhase Phase,
			EBattleAbilityItemHookPoint HookPoint,
			bool& bOutIgnored) const;

		/** Dry Skin Fire power, Marvel Scale Defense, Multiscale final damage. */
		bool TryAppendDefenderDamageTakenModifiers(
			const FBattleMoveDefinition& Move,
			const FBattleBattlerState& Defender,
			bool bActualDamageBuild,
			FBattleFinalDamageInput& InOutInput);

		/** Friend Guard on the defender's ally (BattleEffectExecutorAbilityFriendGuard.cpp). */
		bool TryAppendFriendGuardModifiers(
			const FBattleBattlerState& Defender,
			bool bActualDamageBuild,
			FBattleFinalDamageInput& InOutInput);

		/** Sticky Hold against the current move (BattleEffectExecutorAbilityStickyHold.cpp). */
		bool TryIsItemKeptByStickyHold(
			const FBattleBattlerState& Holder,
			bool& bOutKept) const;
		bool TryRecordStickyHoldActivation(const FBattleBattlerState& Holder);

		bool TryApplyHeldItemOperation(
			FBattleBattlerState& Battler,
			const EBattleHeldItemOperationKind Kind,
			const bool bSuppressed,
			FBattleHeldItemOperationFact& OutFact);

		bool TryCleanupItemHooks(
			const FBattleBattlerState& Battler,
			const FItemId& ItemId,
			const EBattleTriggerCleanupReason Reason);

		bool TryRegisterItemHooks(
			const FBattleBattlerState& Battler,
			const FBattleActivePositionState& Active);

		bool TryDispatchItemPhase(
			const FBattleBattlerState& Battler,
			const EBattleTriggerPhase Phase,
			TArray<FBattleTriggerEffectRequest>& OutRequests);

		bool TryGetItemEffectRequest(
			const FBattleBattlerState& Battler,
			const EBattleTriggerPhase Phase,
			const EBattleAbilityItemHookPoint HookPoint,
			FBattleAbilityItemEffectRequest& OutRequest);

		bool TryBuildItemEventIdentity(
			const FBattleBattlerState& Battler,
			const FItemId& ItemId,
			FBattleEventSource& OutSource,
			FBattleEventTarget& OutTarget) const;

		bool TryRecordItemActivation(
			const FBattleAbilityItemEffectRequest& RequestToRecord,
			const EBattleAbilityItemActivationOutcome Outcome,
			FBattleBattlerState& SourceBattler,
			const FItemId& ItemId);

		bool TryAppendItemMutationEvent(
			const EBattleEventType Type,
			const FItemId& ItemId,
			const FBattleBattlerState& Battler,
			const int64 Before,
			const int64 After,
			const int64 Delta);

		bool TryConsumeHeldItem(FBattleBattlerState& Battler, const FItemId& ItemId);

		bool TryResolveHeldItemSwitchIn(
			FBattleBattlerState& Battler,
			const FBattleActivePositionState& Active);

		bool TryRunImmediateHeldItemUpdate(FBattleBattlerState& Battler);

		bool TryCleanupAbilityHooks(
			const FBattleBattlerState& Battler,
			const EBattleTriggerCleanupReason Reason);

		bool TryRegisterAbilityHooks(
			const FBattleBattlerState& Battler,
			const FBattleActivePositionState& Active);

		bool TryDispatchAbilityPhase(
			const FBattleBattlerState& Battler,
			const EBattleTriggerPhase Phase,
			TArray<FBattleTriggerEffectRequest>& OutRequests);

		bool TryGetAbilityEffectRequest(
			const FBattleBattlerState& Battler,
			const EBattleTriggerPhase Phase,
			const EBattleAbilityItemHookPoint HookPoint,
			FBattleAbilityItemEffectRequest& OutRequest);

		bool TryRecordAbilityActivation(
			const FBattleAbilityItemEffectRequest& RequestToRecord,
			const EBattleAbilityItemActivationOutcome Outcome,
			const FBattleBattlerState& SourceBattler);

		bool TryRecordLevitateGroundedActivation(
			const FBattleBattlerState& Battler,
			const EBattleTriggerPhase Phase,
			const EBattleAbilityItemHookPoint HookPoint);

		FBattleConditionState MakeCanonicalConditionState(
			const FConditionId& ConditionId,
			const TOptional<int32>& RemainingTurns,
			const int32 Layers);

		bool TryBuildFieldSideOwner(
			const FConditionId& ConditionId,
			const TOptional<EBattleSide>& Side,
			FBattleTriggerSubject& OutOwner) const;

		const FBattleConditionState* FindFieldSideConditionState(
			const FBattleTriggerSubject& Owner,
			const FConditionId& ConditionId) const;

		bool TryDispatchFieldSidePhase(
			const FBattleTriggerSubject& Owner,
			const EBattleTriggerPhase Phase,
			const FConditionId& FilterConditionId,
			const TOptional<FActiveSlotId>& ActiveSlotId,
			TArray<FBattleTriggerEffectRequest>& OutRequests);

		bool TryIsFieldSideConditionActiveForPhase(
			const FConditionId& ConditionId,
			const TOptional<EBattleSide>& Side,
			const EBattleTriggerPhase Phase,
			const TOptional<FActiveSlotId>& ActiveSlotId,
			bool& bOutActive);

		bool TryRegisterFieldSideCondition(
			const FConditionId& ConditionId,
			const TOptional<EBattleSide>& Side,
			const TOptional<int32>& RemainingTurns,
			const int32 Layers);

		bool TryCleanupFieldSideCondition(
			const FConditionId& ConditionId,
			const TOptional<EBattleSide>& Side,
			const EBattleTriggerCleanupReason Reason);

		bool TryUpdateFieldSideLayers(
			const FConditionId& ConditionId,
			const EBattleSide Side,
			const int32 Layers);

		bool TrySetMagicRoomSuppression(const bool bSuppressed);

		bool TryApplyEntryHazards(
			FBattleBattlerState& Incoming,
			const FBattleActivePositionState& Active);

		FBattleConditionState MakeConditionState(const FBattleMoveEffectDescriptor& Effect);

		static const FBattleConditionState* FindVolatile(
			const FBattleBattlerState& Battler,
			const FConditionId& VolatileId);

		static FBattleConditionState* FindMutableVolatile(
			FBattleBattlerState& Battler,
			const FConditionId& VolatileId);

		static bool HasVolatile(
			const FBattleBattlerState& Battler,
			const FConditionId& VolatileId);

		bool IsVolatileActiveForPhase(
			const FBattlerId BattlerId,
			const FConditionId& VolatileId,
			const EBattleTriggerPhase Phase) const;

		/** The semi-invulnerable state now protecting the battler, or an invalid ID. */
		FConditionId GetActiveSemiInvulnerableState(const FBattlerId BattlerId) const;

		bool TryGetVolatilePayloadMoveId(
			const FBattlerId BattlerId,
			const FConditionId& VolatileId,
			FMoveId& OutMoveId) const;

		bool TryAppendRandomDraw(
			const FBattleResolvedTarget& Target,
			const FBattleRandomDraw& Draw);

		bool TryRegisterVolatile(
			FBattleBattlerState& Battler,
			const FConditionId& VolatileId,
			const FDefinitionId& PayloadId,
			const FBattleTriggerSubject& Source,
			const TArray<FBattleTriggerSubject>& Targets,
			const TOptional<int32>& RemainingTurns,
			const int32 Layers,
			const bool bSuppressed = false);

		bool TryCleanupVolatile(
			const FBattleBattlerState& Battler,
			const FConditionId& VolatileId,
			const EBattleTriggerCleanupReason Reason);

		bool TryCleanupAllOwnedVolatiles(
			const FBattleBattlerState& Battler,
			const EBattleTriggerCleanupReason Reason);

		bool TryCleanupSourceDependentVolatiles(
			const FBattlerId SourceBattlerId,
			const EBattleTriggerCleanupReason Reason);

		bool TrySetVolatileLayers(
			const FBattlerId BattlerId,
			const FConditionId& VolatileId,
			const int32 Layers);

		bool TrySetVolatileSuppressed(
			const FBattlerId BattlerId,
			const FConditionId& VolatileId,
			const bool bSuppressed);

		bool TrySetVolatilePhaseSuppressed(
			const FBattlerId BattlerId,
			const FConditionId& VolatileId,
			const EBattleTriggerPhase Phase,
			const bool bSuppressed);

		bool TryBuildVolatileSource(
			const FConditionId& VolatileId,
			FBattleTriggerSubject& OutSource) const;

		bool HasActedThisTurn(const FBattlerId BattlerId) const;

		int32 GetCurrentPP(const FBattleBattlerState& Battler, const FMoveId MoveId) const;

		FBattleEffectHookResult ApplyCanonicalVolatile(
			const FBattleMoveEffectDescriptor& Effect,
			const FBattleResolvedTarget& Target,
			FBattleBattlerState& Battler);

		FBattleEffectHookResult ApplySimpleSpecialVolatile(
			const FBattleMoveEffectDescriptor& Effect,
			const FBattleResolvedTarget& Target,
			const FConditionId& ExpectedId);

		FBattleEffectHookResult ApplyCharge(
			const FBattleMoveEffectDescriptor& Effect,
			const FBattleResolvedTarget& Target);

		FBattleEffectHookResult ApplyProtect(
			const FBattleMoveEffectDescriptor& Effect,
			const FBattleResolvedTarget& Target);

		FBattleEffectHookResult ApplyCondition(
			const FBattleMoveEffectDescriptor& Effect,
			const FBattleResolvedTarget& Target);
		bool TryEvaluateMajorStatusEligibility(
			const FConditionId& StatusId,
			const FBattleResolvedTarget& Target,
			EBattleSide SourceSide,
			bool bBypassSideProtection,
			bool bIgnoreLevitate,
			EBattleEffectExecutionOutcome& OutOutcome,
			bool bReplacesExistingStatus = false,
			bool bRecordLevitate = true);
		bool TryPreventStatusAbilityEffect(
			const FBattleMoveEffectDescriptor& Effect,
			const FBattleResolvedTarget& Target,
			bool bRecordPrimaryActivation,
			bool& bOutPrevented);
		/**
		 * Gives the victim a status through the holder's ability: eligibility, the victim's own
		 * ability, the status, the holder's activation, and Synchronize when the victim has it.
		 * A status that cannot apply publishes nothing.
		 */
		bool TryInflictStatusByAbility(
			const FBattleBattlerState& Holder,
			const FBattleResolvedTarget& Victim,
			const FConditionId& StatusId,
			EBattleTriggerPhase Phase,
			EBattleAbilityItemHookPoint HookPoint,
			const TOptional<uint16>& HitIndex);
		/** Synchronize: passes the holder's new status back to the battler that inflicted it. */
		bool TryApplySynchronize(
			const FBattleResolvedTarget& HolderTarget,
			FBattlerId InflicterId,
			const FConditionId& StatusId);
		/** Draws the 0-99 roll of a hit-reaction ability and reports it. */
		bool TryDrawHitReaction(
			const FBattleBattlerState& Holder,
			const FBattleResolvedTarget& Victim,
			const TCHAR* Purpose,
			uint16 HitIndex,
			bool& bOutPassed);
		/** Poison Touch: the user's contact hit may poison the target. */
		bool TryApplyPoisonTouch(
			const FBattleMoveDefinition& Move,
			const FBattleResolvedTarget& Target,
			bool bReachedTarget,
			uint16 HitIndex);
		/** Cursed Body and Aftermath (BattleEffectExecutorAbilityHitReaction.cpp). */
		bool TryApplyHitReactionAbility(
			const FBattleMoveDefinition& Move,
			const FBattleResolvedTarget& Target,
			bool bReachedHolder,
			uint16 HitIndex);
		/** Justified, Rattled, and Weak Armor (BattleEffectExecutorAbilityHitStatReaction.cpp). */
		bool TryApplyHitStatReaction(
			const FBattleMoveDefinition& Move,
			const FBattleResolvedTarget& Target,
			bool bReachedHolder,
			uint16 HitIndex);
		/** Resolves the current move's user as an effect target. */
		bool TryBuildUserTarget(FBattleResolvedTarget& OutTarget) const;
		/** Event source naming the active holder's ability. */
		bool TryBuildAbilityEventSource(
			const FBattleBattlerState& Holder,
			FBattleEventSource& OutSource) const;
		/** Damages the move's user through another battler's ability; Magic Guard stops it. */
		bool TryDamageUserByAbility(
			const FBattleBattlerState& Holder,
			int32 Damage);
		/** Own Tempo and Oblivious remove confusion or Taunt their holder already has. */
		bool TryCureVolatileByAbility(
			FBattleBattlerState& Battler,
			const FBattleResolvedTarget& Target);
		/** Whether harsh sunlight is the effective weather for the battler at this slot. */
		bool TryIsSunEffectiveFor(
			const FBattleActivePositionState& Active,
			bool& bOutSunEffective);
		/** Clear Body, Hyper Cutter, Big Pecks: whether the target's ability stops this stat drop. */
		bool TryPreventStatDropByAbility(
			const FBattleMoveEffectDescriptor& Effect,
			const FBattleResolvedTarget& Target,
			bool bRecordActivation,
			bool& bOutPrevented);
		bool TryCureStatusByAbility(
			FBattleBattlerState& Battler,
			const FBattleResolvedTarget& Target,
			EBattleTriggerPhase Phase = EBattleTriggerPhase::AfterHit);
		/** Competitive and Defiant answer one stat drop an opponent caused. */
		bool TryApplyStatDropReactionAfterExternalDrop(
			const FBattleResolvedTarget& Target,
			int32 AppliedDelta,
			TOptional<EBattleSide> SourceSide,
			EBattleTriggerPhase Phase,
			uint16 HitIndex);

		/** Runs the one handler for an effect that is not plain damage or healing. */
		FBattleEffectHookResult DispatchNonHpEffect(
			const FBattleMoveEffectDescriptor& Effect,
			const FBattleResolvedTarget& Target);

		FBattleEffectHookResult ApplyStatStage(
			const FBattleMoveEffectDescriptor& Effect,
			const FBattleResolvedTarget& Target);

		FBattleEffectHookResult SetFieldCondition(
			const FBattleMoveEffectDescriptor& Effect,
			const FBattleResolvedTarget& Target);

		FBattleEffectHookResult SetSideCondition(
			const FBattleMoveEffectDescriptor& Effect,
			const FBattleResolvedTarget& Target);

		FBattleEffectHookResult RemoveCondition(
			const FBattleMoveEffectDescriptor& Effect,
			const FBattleResolvedTarget& Target);

		/** Growth: the stages one effect asks for, doubled in sun (BattleEffectExecutorHealingMoves.cpp). */
		bool TryResolveStageChange(
			const FBattleMoveEffectDescriptor& Effect,
			const FBattleResolvedTarget& Target,
			int32& OutStages);
		/** Remembers whether this effect changed something, for a RequiresPreviousEffect one after it. */
		FBattleEffectHookResult TrackPreviousEffect(const FBattleEffectHookResult& Result);
		/** Whether a RequiresPreviousEffect effect is skipped because the one before it did nothing. */
		bool IsGatedByFailedPreviousEffect(const FBattleMoveEffectDescriptor& Effect) const;

		/** Rest: full HP, or anything that keeps the user awake (BattleEffectExecutorRest.cpp). */
		FBattleEffectHookResult CheckRest(
			const FBattleResolvedTarget& Target,
			const FBattleBattlerState& Battler);
		/** Rest: replaces the user's status with a sleep of fixed length. */
		FBattleEffectHookResult ApplyRest(const FBattleResolvedTarget& Target);

		/** Whom Refresh or Aromatherapy cures now (BattleEffectExecutorStatusCure.cpp). */
		TArray<FBattlerId> FindStatusCureTargets(
			const FBattleMoveEffectDescriptor& Effect,
			const FBattleResolvedTarget& Target) const;
		/** Refresh and Aromatherapy: cures them all, and fails when there is nobody to cure. */
		FBattleEffectHookResult ApplyStatusCure(
			const FBattleMoveEffectDescriptor& Effect,
			const FBattleResolvedTarget& Target);
		/** Removes a battler's major status, active or benched, and reports it. */
		bool TryCureMajorStatusByMove(FBattleBattlerState& Battler);
		/** Reports a major status the move gave or removed; a benched one only to its trainer. */
		bool TryAppendMoveStatusEvent(
			const FBattleBattlerState& Battler,
			const FConditionId& StatusId,
			bool bGained);

		/** Dream Eater on an awake target and Sheer Cold on an Ice type (BattleEffectExecutorDamageRules.cpp). */
		bool TryIsImmuneByDamageRule(
			const FBattleMoveDefinition& Move,
			const FBattleResolvedTarget& Target,
			bool& bOutImmune) const;
		/** Sheer Cold: the lower base accuracy of a user without the move's type. */
		bool TryAdjustOneHitKnockOutAccuracy(
			const FBattleMoveDefinition& Move,
			const FBattleBattlerState& User,
			int32& InOutAccuracy) const;
		/** False Swipe: lowers a hit of the move so that the battler keeps 1 HP. */
		void CapDamageToLeaveOneHP(const FBattleBattlerState& Battler, int32& InOutDamage) const;
		/** Whether a hit counts for the holder's reactions; False Swipe's do even at 0 damage. */
		bool DidHitReachHolder(int64 ActualRemoved, bool bAffectsSubstitute) const;
		/** Fell Stinger: the move knocked its target out and that did not win the battle. */
		bool DidMoveFaintTargetWithOpponentLeft() const;

		/** Flame Burst: the target's allies that can lose HP to the splash (BattleEffectExecutorSplash.cpp). */
		TArray<FBattleResolvedTarget> FindSplashTargets(const FBattleResolvedTarget& Target) const;
		FBattleEffectHookResult ApplySplash(
			const FBattleMoveEffectDescriptor& Effect,
			const FBattleResolvedTarget& Target);
		/** Takes the splash fraction from one ally and reports it. */
		bool TryDamageBySplash(
			const FBattleMoveEffectDescriptor& Effect,
			const FBattleResolvedTarget& AllyTarget);

		/** Haze and Clear Smog: every active battler's stages, or the target's, return to 0
		 * (BattleEffectExecutorStageReset.cpp). */
		FBattleEffectHookResult ApplyStageReset(const FBattleResolvedTarget& Target);

		/** Psych Up, Power Swap, Guard Swap, Belly Drum, Acupressure, and Rototiller
		 * (BattleEffectExecutorStatStageMoves.cpp). */
		FBattleEffectHookResult ApplyCopyStatStages(const FBattleResolvedTarget& Target);
		FBattleEffectHookResult ApplySwapStatStages(
			const FBattleResolvedTarget& Target, EBattleStat StatA, EBattleStat StatB);
		FBattleEffectHookResult ApplySetStatStageWithHPCost(
			const FBattleMoveEffectDescriptor& Effect, const FBattleResolvedTarget& Target);
		FBattleEffectHookResult ApplyModifyRandomStatStage(
			const FBattleMoveEffectDescriptor& Effect, const FBattleResolvedTarget& Target);
		FBattleEffectHookResult ApplyBoostGroundedGrassTypes(
			const FBattleMoveEffectDescriptor& Effect);

		/** Stockpile, Swallow, and Stockpile consumption (BattleEffectExecutorStockpile.cpp). */
		bool TryConsumeStockpile(
			FBattleEffectExecutionResult& Result, const FBattleResolvedTarget& UserTarget);
		FBattleEffectHookResult ApplyStockpile(const FBattleResolvedTarget& Target);
		FBattleEffectHookResult ApplyStockpileHeal(const FBattleResolvedTarget& Target);

		/** Transform: the user takes the target's form (BattleEffectExecutorTransform.cpp). */
		FBattleEffectHookResult ApplyTransform(const FBattleResolvedTarget& Target);

		/** Curse, Perish Song, Uproar, and Nightmare wake cleanup (BattleEffectExecutorSleepAndCountdowns.cpp). */
		bool TryClearNightmareVolatile(FBattleBattlerState& Battler);
		FBattleEffectHookResult ApplyCurse(const FBattleResolvedTarget& Target);
		FBattleEffectHookResult ApplyPerishSong(const FBattleResolvedTarget& FieldTarget);
		bool TryWakeAllSleepingActiveBattlers();

		FBattleEffectHookResult ApplyTargetRedirectionRegistration(
			const FBattleResolvedTarget& Target);

		FBattleEffectHookResult ApplyAllyActionPowerModifierRegistration(
			const FBattleMoveEffectDescriptor& Effect,
			const FBattleResolvedTarget& Target);

		bool TryTakeTriggerContext(FBattleTriggerOperationContext& OutContext);

		bool TryDispatchStatusPhase(
			const FBattleBattlerState& Battler,
			const EBattleTriggerPhase Phase,
			bool& bOutEmitted);

		void DrainTriggerOutputs();

		bool TryCleanupCanonicalStatus(const FBattleBattlerState& Battler);

		bool TryRunSwitchOutStatus(const FBattleBattlerState& Battler);

		/** Natural Cure and Regenerator on a battler about to be forced out. */
		bool TryApplySwitchOutAbility(FBattleBattlerState& Outgoing);

		void SetRuntimeFailure(const EBattleEffectExecutorError Error);

		const FBattleEffectExecutionRequest& Request;
		const FBattleEngineState& State;
		IBattleRandom& Random;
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
		TMap<FBattlerId, int32> DamageInputBuildCounts;
		TSet<FBattlerId> SubstituteProtectedTargets;
		TSet<FBattlerId> PendingDamagingHitConnections;
		TSet<FBattlerId> PendingImmediateItemUpdates;
		/** The first Destiny Bond holder this move knocked out; its bond resolves after every target. */
		TOptional<FBattleEventSource> PendingDestinyBondSource;
		FBattleEffectExecutionResult* ExecutionResult = nullptr;
		TOptional<bool> CachedFirstTurnChargeSkip;
		/** Power of this use's Magnitude roll; 0 before it and for every other move. */
		int32 RolledMovePower = 0;
		/** Percentage of the user's level rolled for a Psywave hit; 0 before it. */
		int32 RolledLevelPercent = 0;
		bool bApplyingDirectMoveDamageHit = false;
		/** Set while Flame Burst's splash is applied, which a Substitute does not stop. */
		bool bApplyingSplashDamage = false;
		/** Battlers whose waiting Fly or Bounce release Smack Down canceled. */
		TArray<FBattlerId> ReleaseCanceledBattlerIds;
		bool bMoveAffectedDifferentBattler = false;
		bool bPreviousEffectApplied = false;
		bool bLifeOrbBoostAppliedThisMove = false;
		bool bSheerForceBoostAppliedThisMove = false;
		bool bRuntimeValid = true;
		EBattleEffectExecutorError RuntimeError = EBattleEffectExecutorError::InvalidHookResult;
		uint64 NextConditionCreationOrdinal = 1;
		uint64 NextTriggerReentrancyToken = 1;
	};
}
