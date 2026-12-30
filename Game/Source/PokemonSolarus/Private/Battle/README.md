# Battle Implementation

This folder contains the private implementation of the Battle system.

Use it to answer:

> Which Battle implementation file or file family owns this behavior?

Do not read every Battle source file. Start from the narrowest owning contract or behavior family. Use `Public/Battle/` first when a relevant public contract exists; otherwise begin with the private owner named below. Then identify the smallest matching private implementation family and focused tests.

## Agent routing rule

For a Battle change:

```text
narrowest owning contract or behavior family
(Public/Battle when applicable)
    ↓
smallest matching Private/Battle implementation family
    ↓
Private/Tests matching subsystem tests
```

If intended behavior is unclear, use `production/session-state/active.md` to identify the current accepted authority. Consult `plan/battle_mechanics/` only when the current task specifically depends on the completed Battle mechanics packages.

Do not load replay, checkpoint, atomic, or broad BattleEngine infrastructure unless the task actually crosses those boundaries.

## Major responsibility groups

### BattleEngine orchestration

`BattleEngine.cpp` is the main engine construction/facade implementation, but Battle operations are split across focused `BattleEngine*` files.

Do not assume all Battle behavior belongs in `BattleEngine.cpp`.

Important focused engine files include:

* `BattleEngineMoveTargets.cpp` — engine-side target-resolution checkpoint.
* `BattleEngineMoveEffects.cpp` — move-effect resolution orchestration.
* `BattleEngineOpponentPolicy.cpp` — Singles opponent-policy validation,
  transaction staging, queue preparation, and atomic publication.
* `BattleOpponentMoveUsability.cpp` — moves the opponent AI must treat as doing nothing: Dream Eater on
  an awake target, Sheer Cold on an Ice type, Burn Up by a user without its type, and Synchronoise when no type is
  shared (`RequiresSharedTypeWithUser`).
* `BattleOpponentStrategicSelector.cpp` — immutable observer-filtered Step 7
  candidate scoring and exact-top-tie selection.
* `BattleEngineVoluntarySwitch.cpp` — voluntary-switch execution/checkpoint.
* `BattleEngineBagActions.cpp` — Bag-item and Capture action execution.
* `BattleEngineReplay.cpp` — BattleEngine replay export.
* `BattleEngineCheckpointState.cpp` — checkpoint/stale-identity support.
* `BattleResolutionCommit.cpp` — atomic resolution commit support.

Search `BattleEngine*` for the operation being changed instead of opening the whole family.

The strategic selector intentionally keeps target interpretation, checked
rational score construction, lexicographic comparison, and exact-top-tie
resolution in one private workflow. Those helpers share one bounded score and
have no second consumer; splitting them would expose intermediate policy state
without creating an independent owner. Revisit this organization if another
accepted policy or subsystem needs to consume the score separately.

### Event-driven action feedback boundary

BattleEngine remains the sole producer of action events, authoritative HP, and
turn-boundary state. The UI consumer presents those facts in
`Private/UI/BattleGameModeActionFeedback.cpp`; it does not add a BattleEngine
rule or damage shortcut. For a feedback or acknowledgement issue, inspect the
existing event producers first, then the UI consumer and its real-runtime tests:

* `BattleEnginePreMove.cpp`, `BattleEngineMoveTargets.cpp`, and
  `BattleEngineMoveEffects.cpp` — publish the resolved move, hit, immunity, miss,
  damage, and HP facts;
* `BattleEngineEndTurn.cpp` — creates the next selecting request after the
  feedback-gated turn boundary; and
* `Private/UI/BattleGameModeActionFeedback.cpp` plus
  `Private/Tests/BattleActionFeedbackTests.cpp` — observer-safe presentation
  and acknowledgement sequencing.

### Effect execution

Start with the `BattleEffectExecutor*` family when the task concerns applying move effects or effect-driven state changes.

The implementation is intentionally split.

Important files include:

* `BattleEffectExecutor.cpp` — core executor behavior and coordination.
* `BattleEffectExecutorState.cpp` — staged execution-state/context behavior.
* `BattleEffectExecutorDamage.cpp` — hit/damage and damage-rule integration.
* `BattleEffectExecutorMovePower.cpp` — resolves a move's power from the staged battle state before the damage modifiers.
* `BattleEffectExecutorConditions.cpp` — condition-related effect execution.
* `BattleEffectExecutorAbilityItems.cpp` — Ability/item behavior during effect execution.
* `BattleEffectExecutorTriggers.cpp` — executor-side trigger registration, dispatch, and cleanup.
* `BattleEffectExecutorItemMoves.cpp` — held-item move operations.
* `BattleEffectExecutorItemDamageBoost.cpp` — adds the user's damage-boost item to a hit.
* `BattleEffectExecutorSwitching.cpp` — forced-switch and switch-related effect execution.
* `BattleEffectExecutorActionModifiers.cpp` — action-power modifier execution.
* `BattleEffectExecutorRampage.cpp` — the post-move rampage step of a `RampageLock` move (Outrage, Thrash, Petal Dance): starts, continues, or ends `Condition.Rampage` and applies the final-turn confusion. The pure rules (roll, locked-turn resolution, locked move) live in `BattleRampage.h/.cpp`. `BattleMoveLock.h/.cpp` is what the rest of the engine asks about any lock, Rampage or Rollout: which move is locked, whether this turn is a locked one, and which target it keeps. Through it `BattleEngineQueueBoundary.cpp` locks the decision request, `BattleEnginePreMove.cpp` skips PP on locked turns, and `BattleEngineEndTurn.cpp` drops a lock its holder never acted on.
* `BattleEffectExecutorUserFaint.cpp` — the post-move self-KO, run right after the effect list: `UserFaintsOnUse` (Self-Destruct, Explosion) even when the move missed or was blocked, `UserFaintsOnHit` (Final Gambit, Memento) only when it reached its target. Authoring rule for the second: `BattleUserFaintRules.h/.cpp`.
* `BattleChargeTurnEffects.h/.cpp` — which effects run on the turn a two-turn move charges (`OnChargeTurn`, Skull Bash) and where a row may author them. `BattleEffectExecutor.cpp` runs them before the charge starts.
* `BattleEffectExecutorEscape.cpp` — Teleport: reports the escape. `BattleEngineMoveEscape.h/.cpp` decides whether the user may leave and ends the projected battle in the move checkpoint.
* `BattleEffectExecutorNoEffect.cpp` — Splash: a move that works and does nothing.
* `BattleEffectExecutorUseRule.cpp` — fails a move before its effects run when its use rule is not met (Fake Out, Sucker Punch) or it has no damage to return (Counter, Mirror Coat). PP is already spent. Pure rules: `BattleMoveUseRule.h/.cpp`; focused tests are `Private/Tests/BattleMoveUseRuleTests.cpp`. Focus Punch is the one rule checked earlier, in `BattleEnginePreMove.cpp`, so it spends no PP.
* `BattleEffectExecutorCrashDamage.cpp` — half of the user's maximum HP when a crash move hits nobody (Jump Kick, High Jump Kick). Pure rules: `BattleCrashDamage.h/.cpp`.
* `BattleEffectExecutorRollout.cpp` — the post-move step of a `RolloutHits` move: starts, continues, or ends `Condition.Rollout`. Pure rules (turn count, Defense Curl): `BattleRollout.h/.cpp`.
* `BattleEffectExecutorStatStageMoves.cpp` — stat-stage transfer, setup, and filtered-stage moves: `CopyStatStages` (Psych Up, copies `Condition.FocusEnergy`), `SwapOffensiveStatStages`/`SwapDefensiveStatStages` (Power Swap, Guard Swap), `SetStatStageWithHPCost` (Belly Drum), `ModifyRandomStatStage` (Acupressure, `Rule.Move.RandomStatStage`), and `BoostGroundedGrassTypes` (Rototiller). Authoring rules: `BattleStatStageMoveValidation.h/.cpp`.
* `BattleEffectExecutorStockpile.cpp` — Stockpile, Swallow, post-move Spit Up consumption, and `TryConsumeStockpile` (reverts remembered Defense/Special Defense raises with `Cause = Rule` and `Condition.Stockpile` source). Pure rules and `LayerCount` packing: `BattleStockpile.h/.cpp`.
* `BattleEffectExecutorHitControl.cpp` — Batch 27 executor hooks: `CheckVolatileImmunity` (Magnet Rise / Telekinesis Ground immunity), `ApplyLockOnTarget` (Lock-On / Mind Reader), `TryRemoveAirborneVolatiles`, and `TryApplyGravityStart` (Gravity start event, landing Fly/Bounce, removing airborne volatiles). Pure rules and `LockOnTarget` authoring validation: `BattleHitControl.h/.cpp`.
* `BattleEffectExecutorGuardsAndStates.cpp` — Batch 28 executor hooks: `HasRemainingQueuedAction`, `TryAdvanceStallChainOnly` (Quick/Wide Guard sharing Protect's stall chain without rolling), `ApplyEndure`, `TryApplyEndureFaintPrevention` (Endure before False Swipe, Sturdy, and Focus Sash), `TryApplyHitVolatileReactions` (Rage, Grudge, and noting a Destiny Bond knockout), `TryApplyPendingDestinyBond` (faints the user after every target is hit), `TryApplyPostMoveChargeConsume`, and `TrySyncCopiedLaserFocus` (Psych Up, Transform). Pure rules and IDs: `BattleGuardsAndStates.h/.cpp`.
* `BattleEffectExecutorSleepAndCountdowns.cpp` — Batch 29 executor hooks: `TryClearNightmareVolatile`, `ApplyCurse` (non-Ghost self stages vs. Ghost half-max-HP cost + `Condition.Curse`), `ApplyPerishSong` (Gen VII Soundproof blocks user's own use; Mold Breaker ignores opposing Soundproof), `TryWakeAllSleepingActiveBattlers`, and `TryApplyPostMoveUproar`. End-turn handlers and Perish Song simultaneous-faint batching live in `BattleEngineSleepAndCountdownsEndTurn.h/.cpp`; pure rules and authoring checks live in `BattleSleepAndCountdowns.h/.cpp`.
* `BattleEffectExecutorTypesAndAbilities.cpp` — Batch 30 executor hooks: `ApplyChangeTargetType` (Soak), `ApplyCopyTargetTypes` (Reflect Type), `ApplyChangeUserTypeToFirstMove` (Conversion), `ApplyChangeUserTypeToResistLastMove` (Conversion 2, `Rule.Move.Conversion2Type`), `ApplyChangeUserTypeByTerrain` (Camouflage), `ApplySetTargetAbilityToInsomnia` (Worry Seed, wakes sleeping targets and clears Nightmare), `ApplySuppressTargetAbility` (Gastro Acid, sets `bAbilitySuppressed`), and `ApplyCopyTargetAbility` (Role Play). Pure rules and authoring checks live in `BattleTypeAndAbilityRules.h/.cpp`.
* `BattleEffectExecutorUserStatusEvent.cpp` — the one event helper Rampage and Rollout share when their lock starts or ends.

Do not read every executor file unless the effect crosses those responsibilities.

### Actions, ordering, targeting, and redirection

Start here when the problem concerns action selection, queue ordering, target legality, or redirection:

* `BattleActionQueue.cpp`
* `BattleActionSelector.cpp`
* `BattleTargeting.cpp`
* `BattleMoveRedirection.cpp`

For engine integration of move target resolution, also inspect:

* `BattleEngineMoveTargets.cpp`

`BattleTargeting.cpp` owns reusable targeting rules; `BattleEngineMoveTargets.cpp` owns their BattleEngine checkpoint integration.

### Hit, damage, stats, and types

Start with the narrowest matching implementation:

* `BattleHitResolver.cpp`
* `BattleDamageCalculator.cpp`
* `BattleFinalDamageCalculator.cpp`
* `BattleStatCalculator.cpp`
* `BattleStatStages.cpp`
* `BattleTypeChart.cpp`
* `BattleMoveHitRules.cpp`
* `BattleMoveWeatherRules.cpp`
* `BattleDirectDamage.cpp` — pure direct-damage rules (fixed amount, user level, current-HP fraction, one-hit knockout, returned damage, HP difference, random share of the user's level, user's HP). The executor hit loop calls them instead of the calculator; `BattleEffectExecutorRandomLevelDamage.cpp` makes Psywave's roll; focused tests are `Private/Tests/BattleDirectDamageTests.cpp`.
* `BattleMovePower.cpp` — pure power rules for moves whose power depends on HP, Speed, status, held item, raised stats, or turn history (`EBattleMovePowerRule`). `BattleEffectExecutorMovePower.cpp` collects the battle facts and calls them; focused tests are `Private/Tests/BattleMovePowerTests.cpp`.
* `BattleDamageRuleFlags.cpp` — where a row may author the flags that change one move's damage rules (Chip Away, Psyshock, Freeze-Dry, False Swipe, Dream Eater, Sheer Cold, Fell Stinger). `BattleEffectExecutorDamageRules.cpp` applies those that need battle state.
* `BattleMoveEffectiveness.cpp` — the exact type effectiveness of a move against a set of types, with Scrappy, Freeze-Dry, forced grounding, and no type. The executor, the snapshot, and the opponent AI all call it.
* `BattleMagnitude.cpp` — Magnitude's table from the 0-99 roll to a power; `BattleEffectExecutorMagnitude.cpp` draws once per use.
* `BattleEffectExecutorRandomStatus.cpp` (Tri Attack) and `BattleEffectExecutorSplash.cpp` (Flame Burst) each own one effect kind. `BattleAddedEffectValidation.cpp` holds the authoring rules for them, `UserLosesMoveType`, `GroundTarget`, `NoEffect`, and `EndWildBattle`. Focused tests for this group: `Private/Tests/BattleDamageRuleTests.cpp` and `BattleTypeLossRuleTests.cpp`.
* `BattleTurnHistory.cpp` — read-only questions about this turn and last turn (has the target acted, was it damaged, did the user's last action fail, did a party member faint, was an earlier action started, how many turns in a row did a move hit, who hit the user last), answered from the ordered events and locked actions. It stores nothing; Payback, Assurance, Revenge, Avalanche, Stomping Tantrum, Retaliate, Fake Out, Fury Cutter, Counter, Mirror Coat, Focus Punch, and Rollout use it. Focused tests are `Private/Tests/BattleTurnHistoryTests.cpp`.
* `BattleReturnDamageTarget.cpp` — finds the hit that Counter or Mirror Coat gives back and proposes its attacker's slot as the target.
* `BattleSwitchInterception.cpp` — moves Pursuit in front of an opponent's chosen switch when the turn's queue is locked, aims it at that battler, and answers whether a battler is about to switch out. Focused tests are `Private/Tests/BattleSwitchInterceptionTests.cpp`.
* `BattleMoveSharedChance.cpp` — the authoring rule for effects that share one chance roll (`SharesPreviousChance`: Ancient Power, Silver Wind, Ominous Wind). `BattleEffectExecutor.cpp` reuses the roll.
* `BattleHealingMoveRules.cpp` — how weather changes a healing move's amount (Moonlight, Synthesis) and a stat boost (Growth). `BattleEffectExecutorHealingMoves.cpp` applies it and handles `RequiresPreviousEffect`.
* `BattleRestoringMoveValidation.cpp` — the authoring rules for the healing, cure, and stage-reset effects and their flags.
* `BattleEffectExecutorRest.cpp`, `BattleEffectExecutorStatusCure.cpp` (Refresh, Aromatherapy, benched party members included), and `BattleEffectExecutorStageReset.cpp` (Haze for every battler, Clear Smog for its target) each own one effect kind.
* `BattleEffectiveTypes.cpp` — a battler's types right now: its species' types without Fire after Burn Up and without Flying while Roost is active. A battler can have no type at all (both `Invalid`), which every matchup treats as neutral. Read this, not the species, wherever a type matters; an observer's code reads `ResolveObserved`.
* `BattleTypeLoss.cpp` — Burn Up's marker (`Condition.BurnedUp`): who has it, who can use the move, and copying it with Transform. `BattleEffectExecutorTypeLoss.cpp` fails the move before it runs or takes the type away after a hit.
* `BattleForcedGrounding.cpp` — the one place that asks whether a battler is held on the ground (Smack Down's `Condition.SmackDown`, Ingrain, or Gravity via `IsGravityActive`). `BattleEffectExecutorGroundTarget.cpp` applies Smack Down: it removes Magnet Rise and Telekinesis, adds the marker, ends Fly or Bounce, and marks the target's waiting second turn as `bReleaseCanceled`, which `BattleEngineActionStart.cpp` ends without a start.
* `BattleEffectExecutorFieldPower.cpp` — the power cut of Water Sport and Mud Sport, which live in `Field.Effects` (`EBattleConditionKind::FieldEffect`).
* `BattleEngineResidualHealing.cpp` — end-of-turn healing of Aqua Ring and Ingrain. `BattleIngrain.cpp` is the one place that asks whether a battler is rooted (grounded, and not dragged out).

  Focused tests: `Private/Tests/BattleRestoringMoveRuleTests.cpp` and `BattleLastingEffectRuleTests.cpp`.

For a basic damage-formula bug, do not begin in `BattleEngine*`.

For final damage modifiers, inspect `BattleFinalDamageCalculator.cpp` rather than assuming `BattleDamageCalculator.cpp` owns the full damage pipeline.

### Conditions and triggers

Start with the matching condition implementation for isolated rules.

Relevant families include:

* `BattleMajorStatus*`
* `BattleVolatile*`
* `BattleFieldSideConditions*`
* `BattleTriggerFramework.cpp`

Use `BattleEngineTriggerRuntime.*` when the issue concerns how BattleEngine integrates trigger registration, lifecycle, cleanup, or dispatch.

Do not load trigger runtime for an isolated condition-rule change unless lifecycle integration is involved.

### Abilities and items

Start with the matching behavior family:

* `BattleAbility*`
  `BattleAbility.cpp` owns canonical IDs and hook registration;
  `BattleAbilityDamage.cpp` owns pure Batch 1 damage and recoil rules;
  `BattleAbilitySpeed.cpp`, `BattleAbilityAccuracy.cpp`,
  `BattleAbilityMoveProtection.cpp`, `BattleAbilityCritical.cpp`,
  `BattleAbilityEscape.cpp`, and `BattleAbilityContact.cpp` own the focused
  pure Batch 2 rules. Batch 3 adds pure rules in `BattleAbilityContact.cpp`,
  `BattleAbilitySpeed.cpp`, `BattleAbilityFlashFire.cpp`,
  `BattleAbilityStatReaction.cpp`, `BattleAbilityStatus.cpp`,
  `BattleAbilityArenaTrap.cpp`, and `BattleAbilityCriticalReaction.cpp`.
  `BattleFlashFireState.h` owns the private charge value;
  `BattleStatusAbilityCure*` coordinates staged status cures. The matching
  `BattleEffectExecutorAbilityContact.cpp`,
  `BattleEffectExecutorStatReaction.cpp`,
  `BattleEffectExecutorStatusAbilities.cpp`, and
  `BattleEffectExecutorCriticalAbility.cpp` apply those rules at the existing
  transaction boundaries. `BattleEngineAbilityTrapping.cpp` answers voluntary
  switch and wild Run eligibility without publishing an Ability reveal.
  The Gen VII ability expansion (Batch 1, 2026-12) adds pure rules in
  `BattleAbilityDamageTaken.cpp` (Battle/Shell Armor, Sturdy, Multiscale,
  Marvel Scale), `BattleAbilityTypeAbsorb.cpp` (Water/Volt Absorb, Dry Skin),
  and `BattleAbilityDamp.cpp`, applied by
  `BattleEffectExecutorAbilityMoveImmunity.cpp` (absorb and one-hit-KO
  immunity), `BattleEffectExecutorAbilityDamageTaken.cpp` (critical block,
  Sturdy survival, defender damage modifiers), and
  `BattleEffectExecutorAbilityDamp.cpp` (pre-execution prevention). Dry Skin's
  weather residual runs in `BattleEngineEndTurn.cpp`. Batch 2 adds
  `BattleAbilityStatDrop.cpp` (Clear Body, Hyper Cutter, Big Pecks) applied by
  `BattleEffectExecutorAbilityStatDrop.cpp`, and `BattleAbilityOvercoat.cpp`
  (powder immunity, sandstorm residual); Immunity, Insomnia, Water Veil, Leaf
  Guard, Own Tempo, and Oblivious extend `BattleAbilityStatus.cpp` and
  `BattleEffectExecutorStatusAbilities.cpp`. Batch 3 adds
  `BattleAbilityAttackerModifiers.cpp` (Hustle, Solar Power, Sheer Force, Sand
  Force, Analytic), `BattleAbilityMoveRolls.cpp` (Serene Grace, Skill Link,
  Sheer Force secondary removal), `BattleAbilityBypass.cpp` (Scrappy,
  Infiltrator, Unaware), and `BattleAbilityWeatherResidual.cpp` (Solar Power
  sun loss, Sand Force sandstorm immunity); Hustle, Wonder Skin, and No Guard
  extend `BattleAbilityAccuracy.cpp`. They are applied by
  `BattleEffectExecutorAbilityAttacker.cpp` (attacker damage modifiers, turn
  order for Analytic), `BattleEffectExecutorAbilityMoveRolls.cpp` (secondary
  chance, forced multi-hit count, Sheer Force skip),
  `BattleEffectExecutorAbilityBypass.cpp` (screens, Substitute, Unaware
  stages, Scrappy effectiveness), and
  `BattleEffectExecutorAbilityMoldBreaker.cpp` (finds whether Mold Breaker
  ignores a defender hook). Batch 4 adds `BattleAbilityHitReaction.cpp`
  (Cursed Body, Aftermath, Liquid Ooze) applied by
  `BattleEffectExecutorAbilityHitReaction.cpp`; Flame Body and Poison Touch
  extend `BattleAbilityContact.cpp` and `BattleEffectExecutorAbilityContact.cpp`;
  Stench extends the `*AbilityMoveRolls.cpp` pair. Every ability that gives
  another battler a major status, and Synchronize, goes through
  `BattleEffectExecutorAbilityInflictStatus.cpp`. Liquid Ooze's Leech Seed part
  runs in `BattleEngineEndTurn.cpp`. Batch 5 adds `BattleAbilityStatBoost.cpp`
  (Justified, Rattled, Weak Armor, Steadfast, Moxie, Download); Defiant extends
  `BattleAbilityStatReaction.cpp`, Quick Feet and Sand Rush extend
  `BattleAbilitySpeed.cpp`, and Sand Rush's sandstorm immunity extends
  `BattleAbilityWeatherResidual.cpp`. `BattleEffectExecutorAbilityHitStatReaction.cpp`
  applies the per-hit stat changes. Outside move execution,
  `BattleEngineAbilityStatChange.h` is the shared path that applies one ability
  stat change and publishes its activation and stage events; it is used by
  `BattleEngineStatDropAbilityReaction.h` (Competitive, Defiant),
  `BattleEngineAbilityMoxie.h` (after a move's faints),
  `BattleEngineAbilityDownload.h` (entry), and Steadfast in
  `BattleEnginePreMove.cpp`. Batch 6 adds `BattleAbilitySwitchOut.cpp` (Natural
  Cure, Regenerator), `BattleAbilityEndTurnCure.cpp` (Shed Skin, Hydration),
  `BattleAbilityWeatherSuppression.cpp` (Cloud Nine), `BattleAbilityPressure.cpp`,
  and `BattleAbilityMagnetPull.cpp`; Rain Dish extends
  `BattleAbilityWeatherResidual.cpp` and Early Bird extends
  `BattleAbilityStatus.cpp`. Leaving the field goes through
  `BattleEngineAbilitySwitchOut.h` (switches) and
  `BattleEffectExecutorAbilitySwitchOut.cpp` (moves).
  `BattleEngineAbilityEndTurnCure.cpp` applies the end-of-turn cures,
  `BattleEngineAbilityPressure.cpp` counts the extra PP, and
  `BattleWeatherSuppression.h` is the one place that asks whether Cloud Nine is
  active. Drizzle and Drought share `TryEvaluateWeatherEntry`. Batch 7 adds
  `BattleAbilityHeldItem.cpp` (Sticky Hold, Unnerve, Harvest, Pickup),
  `BattleAbilityScouting.cpp` (Forewarn, Anticipation), and
  `BattleAbilityAllySupport.cpp` (Friend Guard, Healer); Unburden extends
  `BattleAbilitySpeed.cpp`. They are applied by
  `BattleEffectExecutorAbilityStickyHold.cpp`,
  `BattleEffectExecutorAbilityFriendGuard.cpp`,
  `BattleEngineAbilityScouting.h` (entry: Frisk, Forewarn, Anticipation),
  `BattleEngineAbilityHealer.cpp`, and `BattleEngineAbilityItemRecovery.cpp`
  (end of turn: Harvest, Pickup). `BattleUnnerve.h` is the one place that asks
  whether a battler may eat its Berry, and `BattleEngineEntryRandom.h` lets a
  switch checkpoint stage the random draw of an entry ability. Batch 8 adds
  `BattleAbilitySoundproof.cpp` and `BattleAbilityTrace.cpp`; Iron Fist extends
  `BattleAbilityAttackerModifiers.cpp`, Snow Cloak `BattleAbilityAccuracy.cpp`, and
  Ice Body and the hail immunities `BattleAbilityWeatherResidual.cpp`.
  `BattleEngineAbilityTrace.h` copies an opponent's ability on entry;
  `FBattleBattlerState::ResetFieldForm` restores the battler's own one. Batch 9 adds
  `BattleTransform.h/.cpp`, the pure rules for taking another battler's form (the battler's own
  species, stats, and moves wait in `FBattleBattlerState::OwnForm`), used by
  `BattleEffectExecutorTransform.cpp` (the move Transform) and
  `BattleEngineAbilityImposter.h` (Imposter's entry and the rule for which positions face each
  other). Read `GetOwnSpeciesFormId`, `GetOwnStats`, `GetOwnMoves`, and `GetOwnAbilityId` for
  anything that outlives the battle.
* `BattleAbilityItemContracts*`
* `BattleItem*` — `BattleItemDamageBoost.h/.cpp` is the table of held items that only raise damage (type boosters, Plates, Incenses, Muscle Band, Wise Glasses, Expert Belt); a new one is one row there and one in `items.json`.
* `BattleBagItem*`
* `BattleHeldItemMoveEffects*`

Then follow into `BattleEffectExecutor*` or `BattleEngine*` only when the behavior requires lifecycle/effect/action integration.

For example:

```text
Ability definition/rule
    → BattleAbility*
    → trigger integration if needed
    → matching executor/engine seam if needed
```

Do not treat every Ability or item change as a BattleEngine change.

### Switching, fainting, and partner behavior

These responsibilities are separate.

Start with:

* `BattleSwitching*` — reusable switching legality/resolution rules.
* `BattleEngineVoluntarySwitch.cpp` — voluntary-switch engine checkpoint.
* `BattleEngineSwitchPipeline.cpp` — shared switch-application pipeline.
* `BattleFaintOutcomeResolver.cpp` — faint transitions, replacements, and outcome resolution.
* `BattlePartnerFlow.cpp` — partner-specific Battle flow.

Use the smallest owner matching the problem instead of opening the entire switching/fainting stack.

### Encounters, Capture, and wild flow

Start with:

* `BattleEncounterPolicy.cpp` — compiled encounter-policy behavior.
* `BattleCapture.cpp` — Capture calculations and rules.
* `BattleWildFlow.cpp` — reusable Run and configured WildFlee rules.
* `BattleEngineWildActions.cpp` — BattleEngine execution/checkpoint for Run and configured WildFlee actions.

Capture action execution also crosses:

* `BattleEngineBagActions.cpp`

Use `BattleWildFlow.cpp` for reusable Run/WildFlee rules; use `BattleEngineWildActions.cpp` when the problem concerns execution, checkpointing, cleanup, or BattleEngine integration.

### RNG, replay, checkpoints, and atomicity

Start here only when the task actually involves deterministic RNG, replay-visible behavior, stale checkpoints, transactional mutation, or publication ordering.

Relevant files include:

* `BattleRandom.cpp`
* `BattleReplay.cpp`
* `BattleEngineReplay.cpp`
* `BattleResolutionCommit.cpp`
* `BattleEngineCheckpointState.cpp`

Also route through the relevant `BattleEngine*` checkpoint being changed.

Do not read this infrastructure for an ordinary deterministic rule bug.

If the change affects state/RNG/event publication atomicity, stale-plan behavior, replay semantics, or resolution commit guarantees, consult:

`docs/registry/architecture/adr-0002-battle-encounter-runtime-authority-and-atomic-resolution-commit.md`

### Definitions, catalogs, and runtime data

Start with:

* `BattleDefinitionCatalog.cpp` — validated runtime definition catalog.
* `BattleDataTableAdapter.cpp` — reflected DataTable rows → Battle definitions.
* `BattleDataTableRuntimeSource.cpp` — production DataTable-backed runtime source.

For editable Battle content, do **not** begin here.

Route instead to:

`Game/SourceData/Battle/`

The editable source data is authored there and imported into Unreal DataTables.

## Tests

Matching Battle tests are under:

`Game/Source/PokemonSolarus/Private/Tests/`

Use `../Tests/README.md` to select the smallest relevant test family.

Typical routing:

```text
private implementation being changed
    ↓
matching focused unit/contract test
    ↓
lifecycle/canonical test only if the boundary is affected
    ↓
BattleAtomic* only if transactional/checkpoint behavior is affected
```

Do not read or run the complete Battle test suite by default.

## Related directories

* `Game/Source/PokemonSolarus/Public/Battle/` — public Battle contracts.
* `Game/Source/PokemonSolarus/Private/Tests/` — focused Battle tests.
* `Game/SourceData/Battle/` — editable Battle source data and import/validation tooling.
* `plan/battle_mechanics/` — completed Battle mechanics implementation packages; consult only when the current task depends on them.
* `docs/registry/architecture.yaml` — compact architecture registry.
* `Game/Source/PokemonSolarus/Private/UI/` — presentation implementation; not Battle-mechanics authority.

## Do not read by default

Do not automatically read:

* every `BattleEngine*` file;
* every `BattleEffectExecutor*` file;
* every Battle implementation file;
* the complete Battle test suite;
* every Battle plan package;
* replay/atomic infrastructure for an ordinary rule change;
* UI/presentation code for a mechanics-only change;
* imported Unreal DataTables when editable source data is the actual concern.

Identify the owning public contract, choose the smallest private implementation family, inspect its focused tests, and expand context only when the behavior crosses another boundary.
