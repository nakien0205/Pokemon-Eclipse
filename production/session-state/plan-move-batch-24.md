# Move Batch 24 plan: turn timing

**Written:** 2026-12-25. **Status:** built 2026-12-25 as 24a and 24b; results in `handoff-battle-usum-moves.md` → "Batch 24 facts". Scope and defaults accepted by the owner 2026-12-25. Checked against HEAD `1fff44d5` plus the uncommitted damage-boost item work.
Function names are the reference; line numbers will move.

## Recommendation

Ten moves with ten different timing rules is too much for one batch. Build two, each finished and validated before the next:

- **24a, checks at the moment of use (5 moves, 19 species):** Fake Out, Sucker Punch, Fury Cutter, Jump Kick, High Jump Kick.
  They read existing state and events; no new condition, no new lock.
- **24b, reactions and locks (5 moves, 23 species):** Counter, Mirror Coat, Focus Punch, Rollout, then Pursuit.

Together they reach 35 species. Build Pursuit last: it is the only move that changes the action queue, and it can become its own 24c. Without it, 24b reaches 12 species.

**Pursuit does not need an architecture change** for ordinary switches. The queue is sorted once per turn, so Pursuit can be placed directly in front of the switch
at that moment, and no move ever runs inside a switch. **Interrupting U-turn does need one** and is left out (see "Not in this batch").

## Moves

Counted by script: all ten are undefined today, have no presentation row, and are in the level-up learnsets.

| Move | No. | Type | Category | Power | Acc. | PP | Priority | Batch | Species | Learners |
|---|---|---|---|---|---|---|---|---|---|---|
| Sucker Punch | 389 | Dark | Physical | 70 | 100 | 5 | +1 | a | 8 | Rattata, Raticate, Diglett, Dugtrio, Gastly, Haunter, Gengar, Kangaskhan |
| Fury Cutter | 210 | Bug | Physical | 40 | 95 | 20 | 0 | a | 6 | Sandshrew, Sandslash, Paras, Parasect, Farfetchd, Scyther |
| Fake Out | 252 | Normal | Physical | 40 | 100 | 10 | +3 | a | 3 | Meowth, Persian, Kangaskhan |
| Jump Kick | 26 | Fighting | Physical | 100 | 95 | 10 | 0 | a | 3 | Doduo, Dodrio, Hitmonlee |
| High Jump Kick | 136 | Fighting | Physical | 130 | 90 | 10 | 0 | a | 1 | Hitmonlee |
| Pursuit | 228 | Dark | Physical | 40 | 100 | 20 | 0 | b | 12 | Beedrill, Rattata, Raticate, Spearow, Fearow, Mankey, Primeape, Doduo, Dodrio, Hitmonchan, Scyther, Tauros |
| Rollout | 205 | Rock | Physical | 30 | 90 | 20 | 0 | b | 11 | Sandshrew, Sandslash, Jigglypuff, Geodude, Graveler, Voltorb, Electrode, Lickitung, Omanyte, Omastar, Snorlax |
| Mirror Coat | 243 | Psychic | Special | 0 | 100 | 20 | -5 | b | 2 | Voltorb, Electrode |
| Counter | 68 | Fighting | Physical | 0 | 100 | 20 | -5 | b | 1 | Hitmonchan |
| Focus Punch | 264 | Fighting | Physical | 150 | 100 | 20 | -3 | b | 1 | Hitmonchan |

All are blocked by Protect. All make contact except Mirror Coat. Focus Punch is a Punch move. There is no PP trap: the pinned PokeAPI files, Showdown gen7/gen8, and Serebii's
Gen VII pages agree on every value (Serebii prints power 1 for Counter and Mirror Coat; author 0).

## Sources

- **Values:** PokeAPI at the pinned commit `575291cd`. **Behavior:** Showdown `data/moves.ts` with the gen8 and gen7 overrides, `sim/`, and its tests for these moves.
- **Cross-check:** Serebii's Gen VII attackdex, USUM flavor text, PokeAPI effect text. These are short and settle only the main rule of each move.
- **Bulbapedia was not read:** it answers with a bot check. Points marked † rest on Showdown alone.

## Gen VII behavior

- **Fake Out:** 100% flinch as a secondary effect (Shield Dust and Inner Focus stop it). It fails unless it is the user's first action since entering. A turn lost to sleep or a flinch still uses up the chance†.
- **Sucker Punch:** fails unless the target still has an unstarted Fight action with a damaging move this turn. Struggle counts as damaging†; a recharging target does not count†.
- **Fury Cutter:** 40, 80, then 160 while it hits on consecutive turns. A miss, Protect, immunity, another action, or leaving the field resets it†. A hit on a Substitute counts†.
  PokeAPI's text ("16x, whether consecutively or not") describes old generations; do not follow it.
- **Jump Kick, High Jump Kick:** on a miss, Protect, or type immunity the user loses 1/2 of max HP, rounded down, and can faint. No crash when there is no target†. Magic Guard prevents it†, Rock Head does not†.
  Reckless boosts both moves†.
- **Counter, Mirror Coat:** deal 2x the HP lost to the last Physical / Special move hit by an opponent this turn, at least 1.
  - Only the last hit of a multi-hit move counts†. Allies' hits and hits on the user's Substitute do not†. Fixed-damage moves count by category†.
  - They fail with nothing to return. They ignore type effectiveness, but immunity applies (Counter against Ghost, Mirror Coat against Dark).
  - In Doubles the target is the attacker's slot, so a replacement standing there is hit†. Follow Me overrides it†.
- **Focus Punch:** a damaging move that hits the user itself before it acts stops the move, and no PP is spent†. Status moves, residual damage, and hits on its Substitute do not break focus†.
  The user cannot flinch while focusing†. The real games announce "tightening its focus" after switches and before moves.
- **Rollout:** 30, 60, 120, 240, 480 over five turns, then starts over. Doubled if the user used Defense Curl since entering, even when Defense was already at its maximum†.
  - The user is locked in while it hits. PP is spent on the first turn only. No confusion at the end.
  - A miss, Protect, immunity, or a turn on which the user cannot act ends the lock and resets the power.
- **Pursuit:** when an opponent of the user is about to switch out by choice, the user strikes first.
  - Power 80, cannot miss†. It hits the switching battler whatever target was chosen†, once; the user has no action left that turn.
  - Normal checks still apply: sleep, paralysis, and flinch can stop it.
  - If the switching battler faints, the switch is cancelled and it is replaced at the end of the turn†.
  - Roar, Whirlwind, Dragon Tail, and Circle Throw never trigger it†.
  - In Doubles, two Pursuit users both strike the first battler to switch. If it faints, the second waits for the second switch†.

## Design, 24a

**Use rules (Fake Out, Sucker Punch; Focus Punch in 24b).** Only one move flag bit (31) is left, so add an optional row key modelled on `PowerRule`:

- `Public/Battle/BattleDefinitions.h`: `EBattleMoveUseRule` = `None 0`, `FirstActionOnField 1`, `TargetReadyingAttack 2`, and in 24b `UserNotHitThisTurn 3`; field `UseRule` on `FBattleMoveDefinition`.
  `BattleDataTableRows.h`: `FName UseRule`. Parse it in `BattleDataTableAdapter.cpp` beside `TryParsePowerRule`.
- **Add `UseRule` to both move comparisons** that already list `PowerRule`: `BattleEngineMoveEffects.cpp` (~95) and `BattleEffectExecutor.cpp` (~139). Missing one weakens the stale-identity check with no error.
- New `Private/Battle/BattleMoveUseRule.h/.cpp`: facts struct, `TryEvaluate`, and row-shape check. Pure.
- New `Private/Battle/BattleEffectExecutorUseRule.cpp`: `FStateExecutionContext::TryApplyUseRuleFailure`, called in `FBattleEffectExecutor::TryPrepareAgainstState` right after `TryApplyDampPrevention`, the same shape.
  On failure it publishes one `EffectFailed` for the target and returns before any gate or draw. PP is already spent, which is correct here.
- Facts: Fake Out asks a new `FBattleTurnHistory::HasStartedEarlierAction(BattlerId, CurrentActionId)` (an `ActionStarted` event since the last field change). Sucker Punch reads `State.LockedActions` for the
  resolved target (after redirection), the move's category, and `Condition.Recharge`.

**Fury Cutter.** `EBattleMovePowerRule::ConsecutiveHits`. New `FBattleTurnHistory::CountConsecutiveHitTurns(BattlerId, MoveId, Cap)` walks back one turn at a time, counting turns with a `Damage` event
that has a `HitIndex` and this move as its source; it stops at a gap or field change. Power is 40 << min(count, 2). Nothing is stored, so there is nothing to reset. Dispatch in `ReadTurnHistoryFact` and `FBattleMovePowerRules::TryResolvePower`.

**Crash damage.** The row gets a second effect: `Recoil`, target User, 1/2, with a new effect flag `OnMoveFailure`.

- Reusing `Recoil` makes Reckless work with no change (`bAuthoredRecoil`).
- The ordinary recoil steps in `BattleEffectExecutor.cpp` must skip a flagged effect (each `EBattleMoveEffectKind::Recoil` site, including ~1425, 1471, 2064, 2430, 2494, 2529).
- New `BattleEffectExecutorCrashDamage.cpp`: `TryApplyPostMoveCrash`, called between `TryExecute` and `TryApplyPostMoveUserFaint`. It runs when the move had a target and every entry of `CompletedHitsPerDamageTarget` is 0.
  Follow `BattleEffectExecutorUserFaint.cpp`: `Damage` then `HPChanged`, no `HitIndex`, the same faint flags. Magic Guard records its activation as in the recoil branch; Rock Head is not consulted.
- Placing it before the held-item step lets a Sitrus Berry react.

## Design, 24b

**Counter and Mirror Coat.** Two direct-damage kinds in `BattleDirectDamage.h/.cpp`, chosen by effect flags `ReturnsPhysicalDamage` and `ReturnsSpecialDamage`, magnitude 2/1.

- New `FBattleTurnHistory::FindLastOpposingHit(BattlerId, Category, Catalog)` returns attacker, slot, and HP lost. It reuses the event test in `WasHitThisTurn` and compares sides.
- `TryGetDirectDamageFacts` supplies the amount; `TryResolveDamage` returns max(1, 2 x amount).
- **Target:** author `RandomLegalOpponent`, which asks the player for no target. In `BattleEngineMoveTargets.cpp`, next to `TrySelectWinningProposal`, call one function in a new `BattleReturnDamageTarget.h/.cpp`
  that adds a redirection proposal to the attacker's slot when there is no Follow Me proposal. This avoids a twelfth target class (about 25 switches). The cost is one target draw that does not matter.
- `TryApplyUseRuleFailure` also handles "nothing to return" and "the attacker's slot is empty", keyed on the direct-damage kind.

**Focus Punch.** `UseRule: UserNotHitThisTurn`. New query `WasHitByDamagingMoveThisTurn(BattlerId)`: an HP loss with a `HitIndex`, any source. Do not use `WasDamagedThisTurn`; it counts residual and contact damage.

- **Gate:** in `CommitCurrentMoveAfterPreMoveGates` (`BattleEnginePreMove.cpp`), in the branch that already denies Choice Band and empty PP: `EffectPrevented`, `ActionCanceled`, `ActionCompleted`, no PP, no `MoveUsed`.
- **Flinch needs no code.** A flinch only comes with a hit that already breaks focus, and both stop the move without spending PP. The one visible difference is Steadfast, which no Focus Punch user has.

**Rollout.** Plain volatile `Condition.Rollout` with the same meaning as `Condition.Rampage`: `RemainingTurns` = turns still owed (4 after the first hit), `LayerCount` 1 = resolved this turn.

- New `BattleRollout.h/.cpp` (rules) and `BattleEffectExecutorRollout.cpp` (`TryApplyPostMoveRollout`, beside `TryApplyPostMoveRampage`). No length draw, no confusion.
- Power rule `RolloutHits`: 30 << (5 - `RemainingTurns`), or 30 with no lock; doubled with `Condition.DefenseCurl`. The catalog allows this rule only when `Condition.Rollout` exists. The rule also identifies the locking move, so no flag bit is spent.
- New `BattleMoveLock.h/.cpp`: `TryGetLockedMove` and `IsLockedTurn` cover both conditions. Replace the rampage-only reads in `BattleEngineQueueBoundary.cpp` (~978), `BattleEnginePreMove.cpp` (~664),
  `BattleEngineMoveTargets.cpp` (`GetTargetResolutionExtraPP`), and the cleanup in `BattleEngineEndTurn.cpp` (~1631). Rampage results must not change. Reuse the unavailable reason `RampageLocked`.
- **Doubles:** the locked move keeps its target slot. After the move loop in the request builder, filter `LegalMoveTargets` and `LegalActiveTargets` to the slot Rollout last hit (from the event history), unless that slot has no living battler.
- `Move.DefenseCurl` gains `ApplyCondition Condition.DefenseCurl` with `OptionalIfPresent`, exactly like Minimize. This is the only existing row the batch changes.

**Pursuit.** Three small parts:

1. **Order.** New pure `BattleSwitchInterception.h/.cpp`. `FBattleActionQueueResolver::TryLock` calls it after sorting and the tie draw, before `QueueOrdinal` is assigned. It moves each candidate marked `bInterceptsSwitch` directly in front of
   the first voluntary Switch by an opposing battler, keeping the order of several Pursuit users. `TryBuildLockedActionsFromPreparationState` sets the mark from the move's power rule.
2. **Target.** The moved candidate must aim at the switching battler. Target resolution reads `Decision.GetActiveTargetId()`, so rebuild the locked decision with `TryCreateFight` and that slot, and update `SelectedTargetBattlerId`.
   `AcceptedSelections` keeps what the player chose.
3. **Power and accuracy.** `DoubleIfTargetSwitchingOut` is true when the target has an unstarted, unfinished Switch in `State.LockedActions`. The same fact sets `bAlwaysHits` beside the Minimize case in `BattleEffectExecutorDamage.cpp`.

Why this is safe: the queue is still frozen at lock and ordinals are still 1 to n. Quick Claw, speed-tie, accuracy, and damage draws stay in the transactions that own them. Pursuit is an ordinary action with its own checkpoints, so each
one captures fresh identity. `ActionOrderLocked` already publishes the final order for replay. A knocked-out switcher is stopped by the existing `ActorUnavailable` path, which also asks for the replacement.

**Known limit:** with two Pursuit users in Doubles, if the first knocks out the switcher, the second acts at once on the other opponent. That is right when that opponent is also switching; otherwise Showdown would let it act at its normal time.

## Not in this batch: Pursuit against U-turn

U-turn's switch is chosen in the middle of its own action, while the engine waits in `AwaitingPivot`. Striking there means running a second action inside an unfinished one. That changes checkpoint atomicity and
event order, which is an ADR trigger in `workflow-guide.md` → Architecture Decisions. No species in the learnsets has U-turn, and Volt Switch, Parting Shot, and Baton Pass are not in the catalog.
Until it is needed, Pursuit hits the incoming battler at power 40 in its normal turn.

## Data and import

- Append ten rows to `moves.json` and `move_presentations.json`. In 24b add `Condition.Rollout` and `Condition.DefenseCurl` to `conditions.json` (Kind `Volatile`) and edit Defense Curl. Keep all other rows byte-stable. Learnsets need no change.
- `generate_pokeapi_move_batch.py`: map effects 120, 129, 118 to the new power rules and 159, 249, 171 to use rules. It skips Counter and Mirror Coat (target 1); write those and the crash effects by hand.
- `battle_source_validation.py`: new enum names, `UseRule` in `OPTIONAL_ROW_FIELDS`, and shape checks. New tests: `tests/test_dex_part2_use_rules.py` (a) and `tests/test_dex_part2_turn_reactions.py` (b).
- Import profile: `dex_part2_damage` for 24a, `dex_part2_focus_energy` for 24b (it includes conditions). Probe, import, verify, editor closed.

## Tests

The harness needs Batch 22's split first (see Dependencies). Add to it: a Bag turn, a spread battler that switches, and a read of who acted in which order.

**24a:** `BattleMoveBehaviorUseRuleTests.cpp`, `BattleMoveBehaviorConsecutiveHitTests.cpp`, `BattleMoveBehaviorCrashDamageTests.cpp`

- **UseRule.FakeOut:** turn 1 works and flinches; turn 2 fails; works again after switching out and in; fails after a sleeping turn; Inner Focus; Shield Dust; Substitute; Psychic Terrain.
- **UseRule.SuckerPunch:** against an attack, a status move, a switch, a Bag action, a target that already moved, a charging turn, a recharging target, Protect, Struggle; PP is spent on failure.
- **ConsecutiveHit.FuryCutter:** 40/80/160/160 by exact damage; reset by miss, Protect, another move, sleep, and switching; growth through Substitute; Technician at 40 but not at 80.
- **CrashDamage:** miss, Protect, Ghost, semi-invulnerable target; exact HP with an odd maximum; knocks out the user; Magic Guard; Rock Head still hurt; Reckless; none on a hit or a Substitute hit; Sitrus Berry; none when the target is gone.

**24b:** `BattleMoveBehaviorReturnDamageTests.cpp`, `BattleMoveBehaviorFocusPunchTests.cpp`, `BattleMoveBehaviorRolloutTests.cpp`, `BattleMoveBehaviorPursuitTests.cpp`

- **ReturnDamage:** Physical and Special for each move; last hit of a multi-hit move; Seismic Toss; Struggle; Substitute; no hit fails; Ghost and Dark immunity; Protect; Doubles: ally's hit ignored, last attacker chosen, Follow Me, attacker fainted.
- **FocusPunch:** hits when untouched; stopped by a hit with PP kept; not stopped by a status move, poison damage, or a hit on its Substitute; stopped by an ally's Earthquake in Doubles; Stomping Tantrum's failure check sees it; Iron Fist.
- **Rollout:** five powers by exact damage and the restart; PP 1 for five turns; Defense Curl, also at +6; miss, Protect, and full paralysis end it; only Rollout offered while locked; Pressure costs once; Doubles target kept; Rampage tests still pass.
- **Pursuit:** 80 against a switch by a faster and a slower user; 40 otherwise; cannot miss at -6 accuracy; knockout cancels the switch and asks for a replacement; asleep user lets the switch through; PP spent once and one action only;
  opponent and player as the switcher; Roar does not trigger it; Doubles: other target chosen, two users, two switchers, ally's switch ignored.

**Atomic:** each new turn-history query, use-rule evaluation, power tables, the interception function (all queue shapes up to four actions, ordinals 1 to n, no extra draws), catalog rejection of bad rows, stale identity when `UseRule` differs.

## MoveSweep

- Every sweep case is one turn with an idle opponent (Harden or Agility). Sucker Punch, Counter, and Mirror Coat would always fail there. In `move_sweep_plan.py` give Sucker Punch a damaging opponent move, and skip Counter and Mirror Coat with a stated reason.
- `move_sweep_move_facts.py`: add `use_rule`, the crash flag, and the two return flags to `_FIXED_DAMAGE`.
- `move_sweep_rules.py`: the `RockHead` and `MagicGuard` "no recoil" rules must exclude crash moves, or they pass without testing anything. `Reckless` applies as it is; confirm that the calculator boosts both kicks.
- Fury Cutter, Rollout, and Pursuit are only checked at base power; Fake Out's and Focus Punch's timing is not checked. Add these limits to the README.

## Opponent AI

**It must not read the player's choice.** Today it cannot: `TrySelectStrategicCandidate` receives only the filtered snapshot, and the new facts are read when a move executes, after both choices are locked. Keep it that way:
no locked-action or turn-history read in `BattleOpponentStrategicSelector.cpp`. Add one test: the AI's choice is the same whether the player attacks, uses a status move, or switches.

- `GetNeutralPower`: Pursuit 40, Fury Cutter 40, Rollout 30.
- `GetDirectDamageScoringPower`: Counter and Mirror Coat score 1, so they are picked only when nothing else is better.
- Sucker Punch (70), Fake Out (40), and Focus Punch (150) keep their written power. The AI will therefore overuse Focus Punch and may repeat a failed Fake Out.

## Dependencies

- **Damage-boost items (uncommitted):** finish first. That work changes `BattleEffectExecutorDamage.cpp`, `BattleEffectExecutorContext.h`, the validator, the importer, and the sweep planner, all of which this batch edits.
- **Batch 22:** no rule here needs its moves. This batch needs its harness split (`BattleMoveBehaviorScenarioTestSupport.cpp` has 980 lines); if 22 is not built, do that split first. Batch 22 reserves effect kinds 19 to 21 and effect flag bits 12 to 14.
- **Batch 23:** no rule here needs its moves. Its plan reserves power rule 17, effect kinds 22 to 25, and effect flag bits 15 to 21. It also edits the same places: the pre-execution step in `TryPrepareAgainstState` (Burn Up),
  `BattleEffectExecutorDamage.cpp`, `BattleDirectDamage.cpp`, `BattleEngineActionStart.cpp` (Smack Down), and the opponent AI. If 23 is built first, add to its code; do not make a second version.
- **Enum values that leave 22 and 23 free, built or not:** power rules `ConsecutiveHits 18`, `RolloutHits 19`, `DoubleIfTargetSwitchingOut 20`; effect flags `OnMoveFailure` bit 22, `ReturnsPhysicalDamage` 23, `ReturnsSpecialDamage` 24.
  Known-value checks that use a simple upper bound (`BattleMovePower.cpp`) must not accept an unused number. No new event type, effect kind, or target class.

## Risks

1. **Pursuit's order change** touches every battle's queue. With no Pursuit candidate the function must return the input unchanged; test that first.
2. **Shared lock code.** Rollout generalizes Rampage's lock in four files. Run the Rampage tests after that step, before adding Rollout.
3. **Turn history as the only record.** Wrong event filters give wrong results silently. Each query needs tests with recoil, contact damage, and residual damage in the log.
4. **Feedback text.** `BattleGameModeActionFeedback.cpp` rejects some event combinations it does not know. Check a failed damaging move, crash damage that knocks out the user, and a cancelled Focus Punch; a rejection stops the battle.
5. **Large file:** `BattleEffectExecutor.cpp` is above 2,000 lines and may only gain dispatch lines.

## Order and validation

1. Confirm the harness split; run `PokemonSolarus.Battle.MoveBehavior` once. 2. 24a enums and headers together, then use rules, history queries, crash step, with atomic tests.
3. Validator, rows, Python tests (`python -I`). 4. Probe, import, verify. 5. Scenarios. 6. `Invoke-MoveSweep.ps1 -Moves` with the batch's names.
7. `Game/Tools/Validation/Invoke-Validation.ps1 -Filter PokemonSolarus.Battle.MoveBehavior`, then `-Filter PokemonSolarus.Battle`, and one `-ForceUnity` build.
8. README files, handoff, and `active.md`.

Repeat steps 2 to 8 for 24b in this order: Counter and Mirror Coat, Focus Punch, shared lock, Rollout, Pursuit. One headless editor at a time. PIE stays the owner's and does not gate the batch.

## Owner decisions

**Owner, 2026-12-25:** accepted every recommended default below. Do not reopen.

1. **Scope:** build 24a, then 24b with Pursuit last. **Recommended: yes.**
2. **Pursuit against U-turn:** leave it out until a species can learn such a move. **Recommended: yes.**
3. **Fake Out after a turn spent on a Bag item:** no source settles it. **Recommended: it fails**, because the game text says it works only on the first turn in battle.
4. **Two Pursuit users in Doubles:** accept the known limit above. **Recommended: yes.**
5. **Battle text:** add none now, as in Batches 21 and 22. Focus Punch's "tightening its focus" matters most, because without it the player gets no warning. **Recommended: later, first in the text pass.**
6. **Opponent AI:** score Focus Punch at 150 for now. **Recommended: yes**; only Hitmonchan has it, and judging risk is its own task.

## Recheck before building

- **Enums:** last values of `EBattleMovePowerRule` (16), `EBattleMoveEffectFlags` (bit 11), `EBattleMoveFlags` (bit 30), `EBattleMoveEffectKind` (18), `EBattleTargetClass` (11), and what Batches 22 and 23 really took.
- **Functions:** `TryPrepareAgainstState`, `ReadTurnHistoryFact`, `TryGetDirectDamageFacts`, `TryLock`, `TryBuildLockedActionsFromPreparationState`, `CommitCurrentMoveAfterPreMoveGates`, `FBattleRampageRules::TryGetLockedMove`.
- **Assumptions not proven by a run:**
  - A Bag action's `ActionStarted` event names the acting battler as its source (needed for decision 3).
  - A capped Defense raise still lets the next effect of Defense Curl apply, as Minimize does at +6.
  - Nothing compares a locked decision with `AcceptedSelections` (a search found none).
- **Data:** 345 moves and 46 conditions today; all ten names still undefined; Defense Curl's row unchanged.
