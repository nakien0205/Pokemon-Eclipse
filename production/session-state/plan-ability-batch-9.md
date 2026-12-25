# Ability Batch 9 plan: Imposter and Transform

**Written:** 2026-12-24. **Status:** implemented 2026-12-24 (automated checks, uncommitted, not owner-accepted). The result is in
`handoff-battle-usum-moves.md` under "Batch 9 facts".
Read first: `AGENTS.md`, `docs/engineering/code-file-organization.md`, and in
`handoff-battle-usum-moves.md` the "Owner decisions", "Ability batch recipe", and Batch 8 (Trace) facts.
Function names are the reference here; line numbers will have moved.

## Recommendation

Do one small batch with two linked parts and one text fix:

- **9a** the move Transform (engine core)
- **9b** the ability Imposter (the same core, triggered on entry)
- **9c** the public facts and minimum text the screen needs for a transformed battler
- **9d** remove the false "It doesn't affect ..." message after Static, Poison Point, and Effect Spore

This is the last ability with a holder that the engine can do without gender. Its value is narrow: one
species, Ditto. But Ditto cannot be used at all today: its only learnset move is Transform, which is not in the
catalog, and the debug menu requires one supported move. After 9a and 9b there is no worthwhile ability
batch left unless the owner brings gender into scope.

## Checked state (2026-12-24)

- 114 ability rows, 110 engine kinds. The four rows without a kind: Rivalry and Cute Charm (need gender),
  Illuminate and Gluttony (no effect with the current moves and items, as the handoff says).
- Every kind is referenced by rule code. Speed Boost is the only row no species holds.
- All 153 species rows were compared with Showdown's Gen VII data and PokeAPI. The only difference is Ditto,
  which lacks Imposter. Koffing and Weezing correctly leave out Stench and Neutralizing Gas (Gen VIII).
- Ditto and Abra are the only species with no defined learnset move. Abra needs Teleport, a move-batch job.

## Candidates considered

| Candidate | Value now | Work and blocker | Verdict |
|---|---|---|---|
| Imposter + Transform | 1 species, unusable today | New effect kind, form state, entry hook, public facts | **Do** |
| False immunity text | 16 holders, whenever their 30% contact roll hits a type-immune attacker | One argument and one test | **Do (9d)** |
| Gender: Rivalry, Cute Charm, Oblivious's infatuation part | 6 + 4 species with little effect; Oblivious (4) gains only from the others. Also unblocks Captivate (8 learnsets); no learnset has Attract | Gender ratio per species, setup, state, snapshot, replay, debug menu, HUD symbol, infatuation volatile | Owner deferred it; leave |
| About 100 Gen VII abilities outside the 153 species | **No holder in the game** | Varies | Leave (`AGENTS.md` milestone rule) |
| Mutual last knockout | Rare | Already settled by the GDD, see decision 5 | Leave |
| Opponent AI under Cloud Nine | 3 holders. The AI reads raw weather only for the accuracy of Thunder, Hurricane, and Blizzard and for freeze in sun | Small, in `BattleOpponentStrategicSelector.cpp`; must use only a revealed ability | Leave |
| Abilities that record no reveal | Seven Batch 3 abilities, Stench, Intimidate blocked by Clear Body or Hyper Cutter | Only matters once something displays reveals | Leave |
| Battle text for abilities and weather | Player-visible, many abilities | A presentation job: wording and pacing are the owner's | Suggest as a separate task |

## Gen VII behavior

Sources, read 2026-12-24: Bulbapedia "Transform (move)" and "Imposter (Ability)"; Pokemon Showdown master
`sim/pokemon.ts` (`transformInto`, `setAbility`, `clearVolatile`), `data/moves.ts`, `data/abilities.ts`, and
`test/sim/moves/transform.js`. Showdown's gen7 mod does not override any of this.

**Transform:** Normal, Status, 10 PP, priority 0, no accuracy check.

| Rule | Behavior |
|---|---|
| Fails | Target or user already transformed; target behind a Substitute, even for an Infiltrator user |
| Misses | Target in a semi-invulnerable turn (Fly, Bounce, Dig, Dive); No Guard still connects |
| Not stopped by | Protect, Detect, type immunity, accuracy or evasion stages |
| Copied | Species form, types, the five non-HP stats (as calculated, without stage or status changes), all seven stat stages, current ability, moves |
| Copied PP | min(5, the move's base PP), and the same number as maximum |
| Critical stage | Focus Energy matches the target's: gained if the target has it, lost if not |
| Kept | Current and maximum HP, level, name, major status, held item, other volatiles, catch rate, own species for capture |
| Copied ability | Starts at once (Intimidate, Drizzle, Download, ...), but not if it equals the ability the user already had |
| Ends | On leaving the field, fainting, or the end of the battle. Own moves return with their own PP (Transform has spent 1) |
| Encore | Cannot lock Transform (`Unencoreable`) |

**Imposter:** on entry, the holder transforms into the opponent directly opposite, under the same failure rules.
It tries once per entry, never when the ability is gained on the field. Mold Breaker does not ignore it and
Trace cannot copy it (`CanTraceCopy` already lists it). It has no accuracy check and uses no random draw.
In Doubles, an empty opposite position means no transformation; it does not pick the other opponent.

**Where sources differ or are silent**
- Focus Energy: Showdown copies it from Gen VI (code and test); Bulbapedia's copied-traits table does not
  mention it. Follow Showdown.
- Level-up while transformed: Bulbapedia says the copied stats are recalculated for the new level. Not
  planned: see `ApplyBetweenActionsStatRefresh` below. State this as a known simplification.
- Bulbapedia says Imposter copies in the opposite position; Showdown mirrors positions to do that. The engine
  has no written rule for which `Left`/`Right` positions face each other (decision 4).

## Design

**Swap in place, remember the original.** Species, stats, and moves are read directly from
`FBattleBattlerState` in about twenty files. So the transformed values go into the existing fields, and the
battler's own values into one saved record. This is the `AbilityId` / `ReplacedAbilityId` pattern of Batch 8;
type, damage, speed, PP, and decision code then need no change.

In `BattleState.h`:
- `struct FBattleOwnFormState { FSpeciesFormId SpeciesFormId; FPokemonBattleStats PermanentStats; TArray<FBattleMoveSlotState> Moves; }`
- `TOptional<FBattleOwnFormState> OwnForm;` is set only while transformed; `IsTransformed()`.
- Accessors `GetOwnSpeciesFormId()`, `GetOwnMoves()`, next to `GetOwnAbilityId()`.
- Replace `ResetAbilityState()` with `ResetFieldForm()`, which also restores the saved form. Every existing
  call site already marks a battler entering or leaving the field, so rename them all. MaxHP is
  never swapped.

### New files (one responsibility each)

| File (`Game/Source/PokemonSolarus/Private/`) | Owns |
|---|---|
| `Battle/BattleTransform.h/.cpp` | Pure rules: may it transform (`TryEvaluate` on plain facts), copied PP, and `ApplyForm(User, Target)` on two battler states. No events, triggers, or RNG |
| `Battle/BattleEffectExecutorTransform.cpp` | The move: `FStateExecutionContext::ApplyTransform` |
| `Battle/BattleEngineAbilityImposter.h` | Entry: opposite position, `TryResolveEntry` on the `BattleEngineAbilityTrace.h` shape |
| `Tests/BattleMoveBehaviorTransformTests.cpp` | Move scenarios |
| `Tests/BattleMoveBehaviorImposterAbilityTests.cpp` | Ability scenarios |

### Existing code to extend

**9a**
- `BattleDefinitions.h`: `EBattleMoveEffectKind::Transform = 18` (check that Batch 20 did not take it). No new
  move flag: only bit 31 is free.
- `BattleDataTableAdapter.cpp` `TryParseEffectKind`; `BattleDefinitionCatalog.cpp` and
  `BattleEffectExecutor.cpp` kind range checks (both use `RegisterAllyActionPowerModifier` as the last kind),
  `IsEffectTargetShapeCompatible` (ResolvedTarget only), `MutationEventType`.
- `BattleEffectExecutorConditions.cpp`: dispatch in `ApplyNonHpEffect`. `CheckEffectEligibility` already
  blocks through a Substitute, but let the pure rule check it too, because Imposter does not pass through it.
- `BattleEvent.h/.cpp`: public event `Transformed = 61` (source: the user; target: the battler copied). Two
  valid shapes: Cause Move with an action, and Cause Rule without one (Imposter). Extend
  `IsKnownEventType`'s upper bound. Do not publish one stat event per copied stage.
- `BattleEngineMoveEffects.cpp`: after a transform that changed the ability, run
  `TryResolveAbilityEntries` for the user (the `ForcedAbilityEntrants` list already does this for Roar).

**9b**
- `BattleAbility.h/.cpp`: `Imposter = 111` with id, kind, canonical list, and SwitchIn hook.
- `TryResolveEntrantAbilities` (`BattleEngineSwitchPipeline.h`): an Imposter branch, then resolve the owner
  again as the Trace branch does, only when the ability really changed. That branch's comment "it is never
  Trace, so this recurses once" stops being true: Imposter can copy Trace, which then copies again. Two
  levels is the maximum; update the comment.
- `FBattleEntryRandomStage::TryBegin`: also open for an Imposter entrant. It may copy Forewarn, which draws.

**Both: the consistency traps**
1. *Trace after Transform.* `BattleEngineAbilityTrace::TryResolveEntry` sets
   `Owner.ReplacedAbilityId = OwnAbilityId` unconditionally. For a transformed holder that would overwrite
   Imposter with Trace, lose the battler's own ability, and fail `ValidateInvariants`. Both must set it only
   when it is still empty.
2. *Choice Band.* `ValidateInvariants` rejects a `ChoiceLockedMoveId` that is not in `Moves`. A holder that uses
   Transform is locked into Transform, so clear the lock on transforming (Showdown does the same).
3. *`ValidateInvariants`.* Check `GetOwnAbilityId()` against the **own** species; check own moves and PP too.
4. *Triggers.* Clean up the old ability's triggers, register the new ones, and run
   `BattleEngineStatusAbilityUpdate::TryCureBeforeItemOrAction` as Trace does (a poisoned user that copies
   Immunity is cured). Never cure or block by the copied type.
5. *Ability side state.* On an ability change clear `FlashFireCharge` and `bLostHeldItemSinceEntry`
   (Showdown tests that Unburden's boost is not gained by Transform).
6. *Capture.* `TryBuildPendingCaptureRecord` must use the own species and moves, and the catch-rate lookup in
   `BattleEngineBagActions.cpp` the own species. The flee-policy lookup in `BattleEngineCommon.cpp` too.
7. *`BuildPartyProjection`.* Own species, own stats (live MaxHP), and own moves, like `GetOwnAbilityId()`.
8. *Stale identity.* Add the own-form record to `ArePreMoveBattlersIdentical`; add a transformed marker to
   `FVoluntarySwitchBattlerIdentity`, which compares neither species nor moves today.
9. *`ApplyBetweenActionsStatRefresh`.* While transformed, store the new stats in the own form and apply only level,
   MaxHP, and current HP live. (Search the function that emits `StatRefreshApplied`.)
10. *Encore and Disable.* A lock on a move that is no longer known is already ignored by
    `TryResolveMoveGate` facts and removed at end of turn. Prove it; no change expected.

**9c, public facts and screen**
- `FBattleObservedBattler`: add `OwnSpeciesFormId`. `SpeciesFormId` stays the current form. Write it in
  `WriteObservedBattler` and raise `FBattleReplayRecord::CurrentSchemaVersion` from 7 to 8 (tests compare
  against the constant).
- `IsActiveSpeciesKnownForEffectiveness`: treat a transformed battler's form as known, because the
  transformation is public.
- UI code resolves names from `SpeciesFormId`. Switch only the **name** lookups to `OwnSpeciesFormId`
  (`BattleGameModeActionFeedback.cpp`, `...SpecialEffectFeedback.cpp`, `...BagFlow.cpp`, `...SwitchFlow.cpp`,
  `...PokemonTransition.cpp`, `BattlePresentationAdapter*.cpp`). Party and Bag cards also use it for the icon.
- `BattleGameModePokemonTransition.cpp` should send out the own form. `TryApplyInitialSprites` runs again on every
  decision request with `SpeciesFormId`, so the field sprite changes at the next decision without new
  visual code. A transformation animation is the owner's work and is not in this batch.
- Add one message for `Transformed`: "{0} transformed into {1}!" (agent placeholder text), and make a failed
  Transform show the existing "But it failed!".

**9d, false text**
- `BattleEffectExecutorAbilityContact.cpp` passes `Kind != EBattleAbilityKind::FlameBody` as `bReportPrevention` to
  `TryInflictStatusByAbility`, so the three older abilities publish an `Immunity` event when the attacker's
  type blocks the status. `BattleGameModeActionFeedback.cpp` takes any Immunity event of the action as "the
  move was immune": it shows "It doesn't affect <attacker>..." and also drops "It's super effective!".
- Pass false for all, then delete the parameter. Update the two expectations in
  `BattleAbilityHitBatch2Tests.cpp` that pin Static's Immunity and Safeguard EffectPrevented events.

## Data and import

- `abilities.json`: `Ability.Imposter`. `species_forms.json`: append it to Ditto's `AbilityIds`.
- `moves.json`: `Move.Transform`, Status, Power 0, `bAlwaysHits` true, Accuracy 0, `BasePP` 10, Priority 0,
  `TargetClass` SelectedOpponent (the project's convention for ordinary single-target moves), `Flags`
  `["Unencoreable"]`, one effect: Kind Transform, Target ResolvedTarget. Leaving out `BlockedByProtect` is what
  lets it pass Protect (see `Move.Block`).
- `move_presentations.json`: PokeAPI `move_flavor_text`, move 144, version group 18, CRLF line break.
- `battle_source_validation.py`: add Transform to `EFFECT_KINDS` and the target map; require it to be the only
  effect of a status move. One Python test for that rule.
- No new import profile: run `dex_part2_damage` (moves, move_presentations), then `dex_part1`
  (species_forms, abilities, display_names), each probe, import, verify, with the editor closed.
- Learnsets need no change: Ditto already lists Transform.

## MoveBehavior scenarios

Extend `FOutcome` with the player's current species, ability, stages, and move list with PP.

*Transform*
1. Copies species, types, five stats, and moves; keeps HP, MaxHP, level, status, and item.
2. Each copied move has 5 of 5 PP; Transform itself spent 1 PP (2 against Pressure).
3. Copies raised and lowered stages, and replaces the user's own.
4. The next turn offers only the copied moves; one of them gets STAB from the copied type.
5. Fails against a Substitute, also with Infiltrator; fails when the user or the target is transformed.
6. Works through Protect; misses a target in Dig; connects with No Guard.
7. Copied Intimidate lowers the target's Attack; the same ability on both sides does not start again.
8. Copied Immunity cures poison; a copied Poison type does not.
9. Focus Energy is gained with the target's and lost without it. Unburden's boost is not gained.
10. Choice Band: no lock after Transform; the next copied move locks.
11. Switching out and back restores species, stats, ability, moves, and PP. Fainting restores them too.
12. Disable and Encore set before the transformation do not block the copied moves.

*Imposter*
13. Lead entry, voluntary switch, replacement after a knockout, and a Roar entry each transform once.
14. Entry hazards act on Ditto's own type before the transformation.
15. No transformation against a Substitute or a transformed opponent, and no later retry that stay.
16. Ditto against Ditto, both Imposter: exactly one transforms.
17. Copying Forewarn draws inside a switch; copying Trace ends with a valid state and restores Imposter.
18. Doubles: copies the opposite opponent, and does nothing when that position is empty.

*Outside MoveBehavior:* capture of a transformed wild Ditto records Ditto with its own move and catch rate; two
equal runs give identical replays; a stale checkpoint is rejected; the opponent AI completes a turn before and
after transforming; the action feedback of a successful and a failed Transform does not stop the turn; the
debug menu now accepts Ditto; Static against an Electric attacker shows no immunity line.

## Sweep

- Add `Ability.Imposter` to both `NEUTRAL_ABILITIES` and `FIELD_CHANGERS` in `move_sweep_rules.py`.
- Transform has no damage to judge and changes the user, so the sweep cannot prove it. Add it to the known limits
  in the MoveSweep README. Sweep the contact moves instead (for 9d), and one move per category as a check that
  the form refactor changed nothing. Every FAIL needs a fix or an explanation.

## Overlap with Move Batch 20

Batch 20's plan names or implies these files that Batch 9 also changes: `BattleDefinitions.h`, `BattleEffectExecutor.cpp`,
`BattleEngineMoveEffects.cpp`, `BattleDataTableAdapter.cpp`, `BattleDefinitionCatalog.cpp`,
`battle_source_validation.py`, `moves.json`, `move_presentations.json`, the imported move tables,
`move_sweep_rules.py`, the scenario harness, and both README files. Re-read them before starting.
Its new power rules (Gyro Ball, Electro Ball, Punishment, Stored Power) read Speed and stages, which work on
a transformed battler because the values are swapped in place; add one such row if they landed.

Batch 9 alone changes `BattleState.*`, `BattleEvent.*`, `BattleSnapshot.h`, `BattleReplay.*`, `BattleAbility.*`,
the switch pipeline, capture, and the UI name lookups. Make all header edits together to save rebuilds.

**File sizes:** `BattleEffectExecutor.cpp`, `BattleEffectExecutorConditions.cpp`, and `BattleEngineBagActions.cpp` are
over 2,000 lines, and `BattleState.cpp`, `BattleEngineSwitchPipeline.h`, and `BattleAbility.cpp` over 1,000. They get
only dispatch lines or changes to what they already own; the new behavior lives in the new files.

## Order and validation

1. Form state, accessors, and the `ResetFieldForm` rename, with no behavior change. Run `PokemonSolarus.Battle`.
2. 9a, then 9b, each with its scenarios. 3. 9c and 9d. 4. Import, sweep, Python tests.
5. `Invoke-Validation.ps1 -Filter PokemonSolarus.Battle.MoveBehavior`, then `-Filter PokemonSolarus.Battle`
   (expect no failures), one `-ForceUnity` build for the new files, and
   `-Filter PokemonSolarus.Battle.DebugNextBattle -Rendered`.
6. Update the Battle, Tests, SourceData, and MoveSweep README files, the handoff, and `active.md`.

PIE stays the owner's and does not gate the batch. Deferred on-screen check: pick Ditto in the debug menu, use Transform;
expect the message, the opponent's sprite at the next decision, the name still "Ditto", and four moves at 5 PP.
A stuck turn or an error text is a failure.

## Owner decisions

Settled 2026-12-24: the owner approved every recommendation below. Do not reopen.

1. **Scope: 9a to 9d as above?** Recommended: yes. The alternative is to stop ability work here and leave Ditto
   unusable.
2. **Name of a transformed Ditto?** Recommended: keep "Ditto" and show the copied sprite, as in Gen VII.
3. **Add the line "Ditto transformed into Charizard!" without an animation?** Recommended: yes, wording editable later.
4. **Doubles: which positions face each other?** Recommended: Left faces Left and Right faces Right, in one helper.
   No current Double battle screen depends on it.
5. **Mutual last knockout.** Recommended: keep today's Defeat and close the open question.
   `design/gdd/game-concept.md` already says simultaneous final fainting is a Defeat. Gen VII gives the win to the side whose
   Pokemon faints last, which would change recoil and Life Orb knockouts as well as Aftermath, not Aftermath alone.
