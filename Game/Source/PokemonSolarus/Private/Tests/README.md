# Battle Tests

This folder contains Battle unit tests, contract tests, atomic/checkpoint tests, canonical integration tests, presentation tests, and shared test infrastructure.

It is intentionally broad. Do not treat the directory as one test suite that must be read whenever Battle code changes.

## Agent routing rule

> Search by subsystem first. Read the smallest relevant unit or contract tests, then add affected integration or atomic tests only when the change crosses those boundaries.

Typical routing:

```text
changed Battle subsystem
    ↓
smallest matching unit/contract tests
    ↓
affected canonical integration tests, if applicable
    ↓
atomic/checkpoint tests, only if transactional boundaries are involved
```

## Test families

### Unit and contract tests

These are usually the first stop for an isolated Battle-rule or public-contract change.

Examples include:

* `BattleAbilityTests.cpp`
* `BattleActionQueueTests.cpp`
* `BattleBagItemTests.cpp`
* `BattleCaptureTests.cpp`
* `BattleDamageCalculatorTests.cpp`
* `BattleDefinitionCatalogTests.cpp`
* `BattleEngineContractTests.cpp`
* `BattleHitDamageTests.cpp`
* `BattleMajorStatusTests.cpp`
* `BattleSnapshotDecisionTests.cpp`
* `BattleStatCalculatorTests.cpp`
* `BattleSwitchingTests.cpp`
* `BattleTargetingTests.cpp`
* `BattleTriggerFrameworkTests.cpp`
* `BattleTypeChartTests.cpp`
* `BattleVolatileTests.cpp`
* `BattleWildFlowTests.cpp`

Search for the subsystem name instead of browsing this list manually.

Other focused families cover setup, identifiers, items, field/side conditions, move rules, replay, replacement, partner flow, redirection, and related mechanics.

### Move behavior scenarios (automated PIE-style checks)

`BattleMoveBehaviorScenarioTests.cpp` and `BattleMoveBehaviorTargetEffectsTests.cpp`
(`PokemonSolarus.Battle.MoveBehavior.*`), on the shared harness in
`BattleMoveBehaviorScenarioTestSupport.*` (`FScenario`, `TryRun`, `Check`, and the Double
battle `FSpreadScenario`, `TryRunSpread`, `CheckSpread`), play one real turn on the production catalog for each scenario row and checks
what a player would see happen: HP removed, hit count, flinch (target skips
its move), immunity, misses, and the critical stage and draw range
(`MoveBehavior.HighCritical`: 1/24 vs 1/8, always-crit). `BattleTest::FPurposeBattleRandom` in
`BattleTestRandom.h` forces dice by rule purpose (accuracy, critical, damage
roll, secondary chance, multi-hit count), so a row can say "roll 30 misses" or
"five hits" without scripting draw order; several entries for one purpose are
used in order (the last repeats). `MoveBehavior.SpreadSecondary` uses that in a
Double battle to prove spread moves roll each target's secondary separately
(draws 0 then 99 affect only the first target). A row can also play several turns
(`Turns`, for two-turn moves), resolve the last end of turn (`bResolveLastEndTurn`, for
residual damage such as partial trapping), and seed the player's major status
(`PlayerStatus`, with its triggers). Batch 14 rows live in `MoveBehavior.RecoilDrainTrap`,
`MoveBehavior.ProtectAndSelfStats`, and `MoveBehavior.TwoTurnAndSpread`. A single-battle
row can also force several secondary draws in order (`Dice.SecondaryDraws`) and give the
opponent a benched Snorlax for forced switches (`bOpponentReserve`). Batch 15 rows live in
`MoveBehavior.SecondariesAndSelfDrops`, `MoveBehavior.ReachRechargeSwitch`, and
`MoveBehavior.StatusStatsAndSpread`. A row can seed the opponent's stat stages
(`OpponentStartStages`) and read whether the target may switch next turn
(`bReadTargetSwitchLegality`, for trapping moves). Batch 16 rows live in
`BattleMoveBehaviorTargetEffectsTests.cpp`: `MoveBehavior.TrapAndProtectionBreak`,
`MoveBehavior.HealAndConfusingBoosts`, and `MoveBehavior.ForcedSwitchAndAllAdjacent`.
Batch 17 rows live in `BattleMoveBehaviorFocusEnergyTests.cpp` (`MoveBehavior.FocusEnergy`);
a row can have the player use another move on turn 1 (`PlayerFirstTurnMove`) and read the
player's volatiles (`PlayerVolatiles`) and the move's failed effects (`PlayerMoveFailures`).
Batch 18a rows live in `BattleMoveBehaviorSelfKOTests.cpp` (`MoveBehavior.SelfKO` and
`MoveBehavior.SelfKOSpread`); rows read the battle outcome (`BattleOutcome`, `OutcomeCause`)
and a spread row reads the user's HP (`UserHPAfter`).
Batch 18b rows live in `BattleMoveBehaviorRampageTests.cpp` (`MoveBehavior.RampageLock` and
`MoveBehavior.RampageDisruption`); rows can force the rampage length (`Dice.Rampage`) and
per-turn accuracy draws (`Dice.AccuracyDraws`), give the player a spare move and a bench
Pokémon (`PlayerSpareMove`, `bPlayerReserve`), and read the player's next-turn request
(`bReadPlayerNextTurn`), PP spent (`PlayerMovePPSpent`), and confusion (`bPlayerConfused`).
Put a new batch's rows in their own behavior-family file on the harness. On failure the
test logs the run's event list. When a move batch lands, add rows here instead of asking the owner
for a mechanics PIE check; the owner's PIE pass then only covers presentation.

```text
Game/Tools/Validation/Invoke-Validation.ps1 -Filter PokemonSolarus.Battle.MoveBehavior
```

### Move interaction sweep

`BattleMoveSweepTests.cpp` (`PokemonSolarus.Battle.MoveSweep.Plan`) plays every case of the
plan that `Game/Tools/MoveSweep/move_sweep_plan.py` writes (one case per interaction class of a
move) on the same harness, twice each, and writes `Game/Tools/MoveSweep/out/engine.json`. It
fails only on engine faults (a case that cannot run, HP/PP/stages out of range, a replay that
differs); the Python side judges behavior against the plan and the damage oracle. Without a
plan it passes with a note. `BattleMoveSweepPlan.*` reads the plan. The harness options it uses:
`FSide::HeldItem`, `PlayerStartStages`, `PlayerHPDivisor`, `Dice.OtherDraws` (named rule
purposes such as contact abilities), the spread scenario's `User`/`Others`/`DamageRoll`, and the
outcome fields `TargetDamageDealt`, `bUnreachable`, `TargetVolatiles`, and `b*HoldsItem`.

### National Dex Ability batches

`BattleAbilityContactBatch3Tests.cpp`, `BattleAbilityFlashFireBatch3Tests.cpp`,
`BattleAbilityStatReactionBatch3Tests.cpp`, `BattleAbilityStatusBatch3Tests.cpp`,
`BattleAbilityArenaTrapBatch3Tests.cpp`, `BattleAbilitySpeedBatch3Tests.cpp`,
and `BattleAbilityCriticalReactionBatch3Tests.cpp` register the 26 focused
`PokemonSolarus.Battle.AbilityBatch3.*` cases. Shared synthetic fixtures live in
`BattleAbilityBatch3TestSupport.*`. Run the full Batch 3 prefix, then the
affected Batch 1/2 and Battle integration filters named in the Batch 3
provenance report. Inspect every exported `index.json` test state and counters;
the approved scope revision includes C09B and requires it to pass. Run the
C11A field/side lifecycle case separately to verify the Defog removal repair.
The C11A switching case directly checks owner-visible Pivot and Shift requests
and other-trainer privacy. Passing the 26 focused cases alone does not establish
the Production gate. Status Berry ordering is exercised with supported Lum
Berry; the owner approved deferring Cheri/Chesto-specific checks until those
item behaviors are separately authorized. The provenance links compact filter
lists and verifies their exported names against the exact required test sets.

### Atomic and checkpoint tests

Files beginning with `BattleAtomic*` verify Battle operations that must preserve transactional, rollback, checkpoint, stale-identity, and exact-publication behavior.

Shared infrastructure includes:

* `BattleAtomicCheckpointTestCommon.*`
* `BattleAtomicCheckpointTestFaults.*`
* `BattleAtomicCheckpointTestHarness.h`
* `BattleAtomicMoveCheckpointTestSupport.*`
* `BattleAtomicSwitchTestSupport.*`

Read these when a change affects an atomic Battle operation, checkpoint preparation/commit, rollback behavior, staged RNG or events, or exact-once publication.

Do **not** load them automatically for an isolated calculator, type-chart, or ordinary rule change.

### Canonical integration tests

Files beginning with `BattleCanonical*` prove behavior across larger Battle-system boundaries.

Current groups include:

* condition integration;
* canonical content/catalog coverage;
* Doubles behavior;
* modifiers;
* partner behavior;
* replay invariants;
* Singles core/effects;
* wild Battle behavior.

Shared support is in:

* `BattleCanonicalIntegrationTestSupport.*`

Use these after focused tests when a change affects one of the canonical end-to-end scenarios or crosses subsystem boundaries.

### UI and presentation tests

Presentation-related Battle tests include:

* `BattleCommandUITests.cpp`
* `BattleHUDProductionLifecycleTests.cpp`
* `BattlePresentationAdapterTests.cpp`
* `BattleRuntimePresentationTests.cpp`
* `BattlePokemonTransitionCoordinatorTests.cpp`
* `BattlePokemonTransitionCameraTests.cpp`
* `BattlePokemonTransitionAuthoredContentTests.cpp`
* `BattlePokemonTransitionAudioTests.cpp`
* `BattlePokemonTransitionBallTests.cpp`
* `BattlePokemonTransitionReleaseVFXTests.cpp`
* `BattleMoveEffectPresenterTests.cpp`
* `BattleMoveEffectPresenterShotTests.cpp`
* `BattleHUDMoveEffectTextBoxTests.cpp`
* `BattlePokemonHitReactionTests.cpp`

Use these for functional UI code-behind, presentation adaptation, HUD lifecycle, or Battle runtime-to-UI integration.

They do not make UI code authoritative for Battle mechanics.

### Cross-cutting lifecycle and replay tests

Some mechanics have focused lifecycle/replay coverage in addition to their ordinary unit tests, for example:

* ally action-power modifiers;
* held-item move effects;
* move redirection;
* replay contracts.

Read these when changing that exact feature or when the change alters replay-visible/lifecycle behavior.

### Shared test infrastructure

Common helpers include:

* `BattleTestFactories.h`
* `BattleTestRandom.h`
* `BattleScriptedActionSelector.h`

Read a helper when a relevant test uses it or when test setup itself is the problem. Do not inspect shared infrastructure merely because it exists.

## Choosing the first tests to inspect

For most changes:

1. Search this folder for the subsystem or public type being changed.
2. Open the smallest matching unit/contract test file.
3. Add directly affected lifecycle or canonical integration tests if behavior crosses those seams.
4. Add `BattleAtomic*` coverage only when transactional/checkpoint behavior is affected.
5. Use shared support files only as required by those tests.

## Related directories

* `../Battle/` — Battle implementation under test.
* `../../Public/Battle/` — public contracts the tests exercise.
* `../UI/` and `../../Public/UI/` — functional Battle presentation code.
* `Game/SourceData/Battle/tests/` — Python tests for Battle source validation/import tooling.

## Do not read or run by default

Do not automatically:

* read every test/support file;
* run every Battle test because one rule changed;
* load every `BattleAtomic*` test for a non-atomic change;
* load every canonical integration test before identifying the affected scenario.

Start narrow and expand only when the changed behavior crosses a tested boundary.
