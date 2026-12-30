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
Batch 19a rows live in `BattleMoveBehaviorHailTests.cpp` (`MoveBehavior.Hail.*`: Residual, Replacement,
WeatherDependentMoves).
Batch 19b rows live in `BattleMoveBehaviorSemiInvulnerableTests.cpp`
(`MoveBehavior.SemiInvulnerable.*`: TwoTurnAttack, Reach, WeatherAndTerrain).
Batch 20a rows live in `BattleMoveBehaviorSharedChanceTests.cpp` (`MoveBehavior.SharedChance.*`: Roll,
AbilitiesAndSubstitute). Batch 20b rows live in `BattleMoveBehaviorPowerRuleTests.cpp`
(`MoveBehavior.PowerRule.*`: HP, Speed, StatusAndItem, RaisedStages); each row names the expected power
and the test compares the exact damage. The pure rules and the catalog checks are in
`BattleMovePowerTests.cpp` (`MovePower.*`: Rules, Authoring).
Batch 21 rows live in `BattleMoveBehaviorTurnHistoryTests.cpp` (`MoveBehavior.TurnHistory.*`: Payback,
Assurance, RevengeAndAvalanche, StompingTantrum, Retaliate). Both power files share
`BattleMoveBehaviorPowerTestSupport.*` (`FPowerCase`, `ExpectedDamage`, `CheckPowers`), which reads
`LastUseDamage`, the damage of the move's last use by either player battler. `OpponentSwitchTurn`,
`PlayerReserveMove`, and `OpponentReserveMove` extend the single scenario, a knockout at the end of a turn is
replaced before the next one, and `Actions` gives single battlers of a spread scenario their own move and
Speed. The history questions themselves are in `BattleTurnHistoryTests.cpp` (`TurnHistory.*`:
HasNoActionLeft, Damage, LastActionFailed, PartyMemberFainted).
Batch 22a rows live in `BattleMoveBehaviorHealingTests.cpp` (`MoveBehavior.Healing.*`: WeatherHeal, Growth, Haze,
Rest), `BattleMoveBehaviorStatusCureTests.cpp` (`MoveBehavior.StatusCure.*`: Refresh, Aromatherapy), and
`BattleMoveBehaviorRoostTests.cpp` (`MoveBehavior.Roost.Types`). Batch 22b rows live in
`BattleMoveBehaviorResidualHealingTests.cpp` (`MoveBehavior.ResidualHealing.*`: AquaRing, Ingrain) and
`BattleMoveBehaviorFieldPowerTests.cpp` (`MoveBehavior.FieldPower.Sports`). The pure rules are in
`BattleRestoringMoveRuleTests.cpp` (`RestoringMove.*`) and `BattleLastingEffectRuleTests.cpp` (`LastingEffect.*`).
Rows can give a reserve a major status (`PlayerReserveStatus`, `OpponentReserveStatus`) and read who acted on each
turn (`PlayerUsedMoveByTurn`), sleep-length and drag draws (`SleepLengthDraws`, `ForcedSwitchDraws`), and events only
the owning trainer sees (`OwnTrainerOnlyEvents`). The harness is split: setup in `BattleMoveBehaviorScenarioSetup.*`,
reading results in `BattleMoveBehaviorScenarioReadout.*`, and Double battles in
`BattleMoveBehaviorSpreadScenarioTestSupport.cpp`.
Batch 23a rows live in `BattleMoveBehaviorDamageRuleTests.cpp` (`MoveBehavior.DamageRule.*`: ChipAway, Psyshock,
FreezeDry, FalseSwipe, DreamEater, SheerCold, Twineedle, FellStinger), `BattleMoveBehaviorMagnitudeTests.cpp`
(`MoveBehavior.Magnitude.*`), `BattleMoveBehaviorRandomStatusTests.cpp` (`MoveBehavior.RandomStatus.*`: Tri Attack), and
`BattleMoveBehaviorSplashDamageTests.cpp` (`MoveBehavior.SplashDamage.FlameBurst`). Batch 23b rows live in
`BattleMoveBehaviorClearSmogTests.cpp`, `BattleMoveBehaviorBurnUpTests.cpp` (`BurnUp.*`: Use, Types), and
`BattleMoveBehaviorSmackDownTests.cpp` (`SmackDown.*`: Grounds, EndsFly). The pure rules are in `BattleDamageRuleTests.cpp`
(`DamageRule.*`) and `BattleTypeLossRuleTests.cpp` (`TypeLoss.*`). What the opponent AI does with these moves is in
`BattleOpponentStrategicPolicyTests.cpp` (`DamageRuleMoves`, `ChangedTypes`).
Batch 24a rows live in `BattleMoveBehaviorUseRuleTests.cpp` (`MoveBehavior.UseRule.*`: FakeOut, SuckerPunch),
`BattleMoveBehaviorConsecutiveHitTests.cpp` (Fury Cutter), and `BattleMoveBehaviorCrashDamageTests.cpp`. Batch 24b rows
live in `BattleMoveBehaviorReturnDamageTests.cpp` (`ReturnDamage.*`: Counter, Mirror Coat),
`BattleMoveBehaviorFocusPunchTests.cpp`, `BattleMoveBehaviorRolloutTests.cpp`, and `BattleMoveBehaviorPursuitTests.cpp`.
The pure rules are in `BattleMoveUseRuleTests.cpp` (`MoveUseRule.*`, `CrashDamage.*`), `BattleTurnHistoryTests.cpp`,
`BattleMovePowerTests.cpp`, `BattleDirectDamageTests.cpp`, and `BattleSwitchInterceptionTests.cpp`, which locks every mix of
move, Pursuit, switch, and Bag for up to four battlers. `BattleOpponentChoiceNeutralityTests.cpp` proves that the
opponent AI's choice does not change with the player's choice. New scenario fields: Bag turns (`PlayerBagTurn`,
`OpponentBagTurn`), cancelled actions and the order actions started in, and for Double battles a target per action,
switching battlers, and the user's legal targets.
Batch 25 rows live in `BattleMoveBehaviorTeleportTests.cpp` (`MoveBehavior.Teleport.*`: Player, Wild; and Splash),
`BattleMoveBehaviorHPDamageTests.cpp` (`HPDamage.*`: Endeavor, Psywave), `BattleMoveBehaviorUserFaintTests.cpp`
(`UserFaint.*`: FinalGambit, Memento), `BattleMoveBehaviorSkullBashTests.cpp`, and `BattleMoveBehaviorItemMoveTests.cpp`
(Covet, Switcheroo, Pay Day). The pure rules are in `BattleOneTurnMoveRuleTests.cpp` (`OneTurnMove.*`),
`BattleDirectDamageTests.cpp`, and `BattleTurnHistoryTests.cpp`. `bWild` makes a scenario a wild battle that allows Run.
Batch 26 rows live in `BattleMoveBehaviorStageTransferTests.cpp` (`MoveBehavior.StageTransfer.*`: PsychUp,
PowerAndGuardSwap), `BattleMoveBehaviorStageSetupTests.cpp` (`StageSetup.*`: BellyDrum, Acupressure),
`BattleMoveBehaviorFilteredStagesTests.cpp` (`FilteredStages.*`: Rototiller, VenomDrench), and
`BattleMoveBehaviorStockpileTests.cpp` (`Stockpile.*`: StockpileLayers, SpitUp, Swallow). The pure rules and event
shape checks are in `BattleStatStageMoveRuleTests.cpp` (`StatStageMove.*`: StockpileRules, Authoring, Events),
`BattleMovePowerTests.cpp` (`StockpileLayers`), `BattleMoveUseRuleTests.cpp` (`HasStockpile`), and
`BattleTurnHistoryTests.cpp` (`StatStagesCopied`/`StatStagesSwapped` and `Rule`-caused revert after `EffectFailed`).
`FOutcome` reports `StageCopyEvents` and `StageSwapEvents`; `FSpreadScenario` accepts `Ally` and `OpponentRightStatus`.
Batch 27 rows live in `BattleMoveBehaviorIdentificationTests.cpp` (`MoveBehavior.Identification.*`:
Foresight, Odor Sleuth, Miracle Eye), `BattleMoveBehaviorLockOnTests.cpp` (`MoveBehavior.LockOn.*`:
Lock-On, Mind Reader), `BattleMoveBehaviorMagnetRiseTests.cpp` (`MoveBehavior.MagnetRise.*`),
`BattleMoveBehaviorTelekinesisTests.cpp` (`MoveBehavior.Telekinesis.*`), and
`BattleMoveBehaviorGravityTests.cpp` (`MoveBehavior.Gravity.*`). Pure rules and authoring checks are
in `BattleHitControlRuleTests.cpp` (`PokemonSolarus.Battle.HitControl.*`). What the opponent AI sees and does
against an identified or floating target is in `BattleOpponentStrategicPolicyTests.cpp` (`HitControlTargets`) and
`BattleOpponentStrategicRuntimeTests.cpp` (`IdentifiedGhost`, `MagnetRiseTarget`). `FOutcome` also reports
`PlayerNextGravityBlockedMoves` and `FieldEffects`, and `BattleMoveBehaviorScenarioTestSupport.cpp`
adds `PlayerTurnMoves` to the player's starting move slots and falls back to the first legal move
when the scripted move is unavailable on a read-only next turn (e.g. Struggle under Gravity).
Batch 28 rows live in `BattleMoveBehaviorRageDestinyGrudgeTests.cpp` (`MoveBehavior.GuardsAndStates.*`: Rage,
DestinyBond, Grudge), `BattleMoveBehaviorChargeLaserFocusTests.cpp` (Charge, LaserFocus), and
`BattleMoveBehaviorGuardsEndureTests.cpp` (Endure, QuickAndWideGuard, LuckyChant). Pure rules and authoring checks are
in `BattleGuardsAndStatesRuleTests.cpp` (`PokemonSolarus.Battle.GuardsAndStates.*`); an obedience refusal ending these
states is in `BattleAtomicActionStartTests.cpp`. `FOutcome` also reports `ProtectedEvents`, `OpponentMoveRemainingPP`,
`PlayerSideConditions`, and `OpponentSideConditions`.
Batch 29 rows live in `BattleMoveBehaviorCurseTests.cpp` (`MoveBehavior.SleepAndCountdowns.Curse`),
`BattleMoveBehaviorNightmareYawnTests.cpp` (`MoveBehavior.SleepAndCountdowns.NightmareAndYawn`),
`BattleMoveBehaviorPerishSongTests.cpp` (`MoveBehavior.SleepAndCountdowns.PerishSong`), and
`BattleMoveBehaviorUproarSnoreTests.cpp` (`MoveBehavior.SleepAndCountdowns.UproarAndSnore`). Pure rules
and trigger specs are in `BattleSleepAndCountdownsRuleTests.cpp` (`PokemonSolarus.Battle.SleepAndCountdowns.*`).
`FSpreadScenario` accepts `OpponentBenchStatus`, and `FSpreadOutcome` reports `SwitchEvents`.
Batch 30 rows live in `BattleMoveBehaviorTypeChangeTests.cpp` (`MoveBehavior.TypesAndAbilities.TypeChanges`: Soak,
Reflect Type, Conversion, Conversion 2, Camouflage, Synchronoise) and `BattleMoveBehaviorAbilityChangeTests.cpp`
(`MoveBehavior.TypesAndAbilities.AbilityChanges`: Worry Seed, Gastro Acid, Role Play). Pure rules, event shapes,
`TurnHistory::IsMoveChange`, and `BattleOpponentMoveUsability` for Synchronoise are in
`BattleTypeAndAbilityRuleTests.cpp` (`PokemonSolarus.Battle.TypesAndAbilities.*`). `FOutcome` reports
`TypeChangeEvents`, `AbilityChangeEvents`, and `AbilitySuppressEvents`, and `FScenario` accepts `PlayerSlot0Move`.
Ability Batch 1 rows live in `BattleMoveBehaviorDefenderAbilityTests.cpp`
(`MoveBehavior.Ability.*`: CriticalImmunity, Sturdy, TypeAbsorb, DrySkin, Damp, DamageTaken);
rows can seed the opponent's major status (`OpponentStatus`) and compare a holder's damage
with the same species holding a neutral ability. Ability Batch 2 rows live in
`BattleMoveBehaviorStatusAbilityTests.cpp` (`MoveBehavior.Ability.*`:
MajorStatusPrevention, VolatilePrevention, StatDropPrevention, Overcoat). Ability Batch 3
rows live in `BattleMoveBehaviorAttackerAbilityTests.cpp` (`MoveBehavior.Ability.*`:
AttackerModifiers, MoveRolls, Accuracy, Bypass, MagicGuardRecoil). Ability Batch 4 rows live in
`BattleMoveBehaviorHitReactionAbilityTests.cpp` (`MoveBehavior.Ability.*`: ContactStatus,
CursedBody, Aftermath, LiquidOoze, Stench, Synchronize). Ability Batch 5 rows live in
`BattleMoveBehaviorStatBoostAbilityTests.cpp` (`MoveBehavior.Ability.*`: Defiant,
HitStatReaction, Steadfast, Moxie, Download, QuickFeetSandRush); a spread scenario can give the
right opponent its own `OpponentRight` side and read `UserStages`. Ability Batch 6 rows live in
`BattleMoveBehaviorRecoveryAbilityTests.cpp` (`MoveBehavior.Ability.*`: NaturalCure, Regenerator,
EndTurnStatusCure, RainDish, EarlyBird) and `BattleMoveBehaviorFieldControlAbilityTests.cpp`
(Drought, CloudNine, MagnetPull, Pressure). `PlayerSwitchTurn` makes the player switch out on one
turn, `PlayerMoveStartPP` sets its starting PP, and `UserMovePPSpent` reads a spread move's PP.
Ability Batch 7 rows live in `BattleMoveBehaviorItemAbilityTests.cpp` (StickyHold, Unburden, Harvest,
Pickup, Unnerve), `BattleMoveBehaviorScoutingAbilityTests.cpp` (Frisk, Forewarn, Anticipation), and
`BattleMoveBehaviorAllySupportAbilityTests.cpp` (FriendGuard, Healer). Both outcomes report ability
activations and revealed moves and items in `Abilities` and held items by name; `PlayerReserve`,
`OpponentReserve`, `OpponentSpareMove`, `OpponentHPDivisor`, and `PlayerSwitchBackTurn` extend the single
scenario, and starting statuses, `OtherDraws`, and `bResolveLastEndTurn` extend the spread one.
Ability Batch 8 rows live in `BattleMoveBehaviorMoveFlagAbilityTests.cpp` (Soundproof, IronFist),
`BattleMoveBehaviorHailAbilityTests.cpp` (IceBody, SnowCloak, OvercoatHail), and
`BattleMoveBehaviorTraceAbilityTests.cpp` (TraceCopy, TraceSwitching, TraceDouble); `Abilities` also
reports the abilities Trace made public.
Ability Batch 9 rows live in `BattleMoveBehaviorTransformTests.cpp` (`MoveBehavior.Transform.*`: Copy,
NextTurn, Failure, Ability, Volatile, Restore) and `BattleMoveBehaviorImposterAbilityTests.cpp`
(`MoveBehavior.Ability.*`: ImposterEntry, ImposterFailure, ImposterCopiedEntry, ImposterDouble).
`Forms` holds every battler's state after the run and the published transformations;
`PlayerTurnMoves` and `OpponentTurnMoves` script a different move per turn. Capture, replay, the
opponent's choices, and checkpoint identity of a transformed battler are in
`BattleTransformRuntimeTests.cpp`, and its battle text in `BattleActionFeedbackTests.cpp`
(both `PokemonSolarus.Battle.Transform.*`).
Item Batch 1 rows live in `BattleMoveBehaviorDamageBoostItemTests.cpp` (`MoveBehavior.Item.*`: TypeBoost,
GeneralBoost, BoostInteractions); the item table's pure rules are in `BattleItemDamageBoostTests.cpp`
(`PokemonSolarus.Battle.ItemDamageBoost.*`).
Put a new batch's rows in their own behavior-family file on the harness. On failure the
test logs the run's event list. When a move batch lands, add rows here instead of asking the owner
for a mechanics PIE check; the owner's PIE pass then only covers presentation.

```text
Game/Tools/Validation/Invoke-Validation.ps1 -Filter PokemonSolarus.Battle.MoveBehavior
```

`PokemonSolarus.Battle.DebugNextBattle.DesignerAsset` reads widget layout and pixels, so the default
headless run skips it. Run it with `-Filter PokemonSolarus.Battle.DebugNextBattle -Rendered`.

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
* `BattleInfoRedesignTests.cpp` (`Info.ReferenceRedesignRendered` checks pixels and needs `-Rendered`)
* `BattleProductionPlaySessionTestSupport.*` (opens FoundationMap for one test and ends that session afterwards)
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
