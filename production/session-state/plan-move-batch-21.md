# Move Batch 21 plan: turn-history power

**Written:** 2026-12-24. **Status:** built as planned the same day; complete by automated checks, uncommitted, not
owner-accepted. Results: the handoff's "Batch 21 facts". The fallback battler field was not needed. The rest is the plan as written.
Function names are the reference; line numbers will move.

## Recommendation

Add all six moves in one batch. Five new power rules cover them, and **no new battle state is needed**: every fact can
be read from the locked actions and the ordered event log. That avoids new reset sites, stale-identity fields, snapshot
changes, and replay changes.

## Moves

Checked by script: all six are undefined today and are in the level-up learnsets. Together they reach 27 species.

| Move | No. | Type | Power | PP | Priority | Species | Doubles when |
|---|---|---|---|---|---|---|---|
| Payback | 371 | Dark | 50 | 10 | 0 | 6 | the target has no action left this turn and did not enter this turn |
| Assurance | 372 | Dark | 60 | 10 | 0 | 11 | the target lost HP to damage this turn |
| Revenge | 279 | Fighting | 60 | 10 | -4 | 6 | the target damaged the user with a move this turn |
| Avalanche | 419 | Ice | 60 | 10 | -4 | 1 | same as Revenge |
| Stomping Tantrum | 707 | Ground | 75 | 10 | 0 | 4 | the user's action last turn failed |
| Retaliate | 514 | Normal | 70 | 5 | 0 | 3 | a party member fainted last turn |

- All: Physical, accuracy 100, contact, blocked by Protect, one target, no secondary effect.
- Species: Payback Pelipper, Vulpix, Gastly, Haunter, Gengar, Tauros. Assurance Beedrill, Rattata, Raticate, Spearow, Fearow,
  Meowth, Persian, Mankey, Primeape, Koffing, Weezing. Revenge Machop, Machoke, Machamp, Hitmonlee, Hitmonchan, Pinsir.
  Avalanche Jynx. Stomping Tantrum Mankey, Primeape, Cubone, Marowak. Retaliate Growlithe, Cubone, Marowak.
- Dropped: none. Lash Out is Gen VIII and in no learnset.

## Gen VII behavior

Sources, read 2026-12-24: Pokemon Showdown master (`data/moves.ts`, `sim/battle.ts`, `sim/battle-actions.ts`, `sim/pokemon.ts`,
tests `assurance.js` and `stompingtantrum.js`; its gen7 mod overrides none of the six) and the six Bulbapedia move pages.

| Move | Doubles | Does not double |
|---|---|---|
| Payback | Target already moved, used a Bag item, recharged, or lost its action (sleep, full paralysis, flinch) | Target still to act; target switched or was dragged in this turn. A replacement sent in at the end of a turn is ordinary next turn |
| Assurance | Move damage from anyone, recoil, Life Orb, confusion self-hit, contact and other ability damage, entry hazards on a target that came in this turn | Damage a Substitute took; the HP paid to make a Substitute; Struggle recoil; damage before the target left and came back; last turn's damage |
| Revenge, Avalanche | The battler now targeted took HP from the user with a move this turn, an ally included. Any hit of a multi-hit move | Damage from another battler; indirect damage; a hit the user's Substitute took; a status move; damage before the user left the field |
| Stomping Tantrum | Last turn's move missed, met an immunity or a semi-invulnerable target, had no target, or was a status move that did nothing; or the user was stopped by sleep, freeze, paralysis, flinch, confusion, Taunt, Disable, or no PP | Success; blocked only by Protect; recharge turn; charging turn; the user did not act last turn or entered since; a failure two turns ago |
| Retaliate | A member of the user's own party fainted last turn, end-of-turn damage included | A faint this turn, two turns ago, or on the other side |

- **Spread move before Stomping Tantrum:** one target damaged is a success. If one target used Protect and every other target was missed or
  immune, it failed.
- **Stomping Tantrum and Substitute:** damaging a Substitute is a success. A status move blocked by one is a failure. This last point is my
  reading of Showdown's code; no source states it.
- **Transform:** history belongs to the battler, so transforming changes none of it.
- **Technician:** acts on the resolved power, so it boosts Assurance at 60 and Payback at 50 but not their doubled power. Meowth and
  Persian have this pair.

**Where sources differ or are silent**
- *Payback and Bag items.* Bulbapedia describes the item case; Showdown has no Bag use. Follow Bulbapedia: it doubles.
- *Retaliate.* Showdown applies a 2x modifier, not a base-power change. Same result here: 70 is above Technician's limit.
- *Failed healing moves.* Skipped Showdown tests suggest some should not make Stomping Tantrum double. Follow Showdown's
  running behavior: healing at full HP is a failure.
- *Disobedience.* No source covers it (see "Owner choices").

## History: what exists, what is added

| Fact | Read from |
|---|---|
| Target has no action left | `FBattleEngineState::LockedActions` (no unstarted, unfinished action for that battler) and `EnteredActiveOnTurnId` |
| Target damaged this turn | `HPChanged` with a negative delta on the target this turn |
| User damaged by this target | `HPChanged` with a `HitIndex`, Cause Move, source = target, this turn |
| User's action failed last turn | The user's own Fight action events of turn `TurnId - 1` |
| Party member fainted last turn | `Fainted` events of turn `TurnId - 1` whose target has the user's `TrainerId` |

`FindItemsConsumedThisTurn` (`BattleEngineAbilityItemRecovery.cpp`, Pickup) already answers a rule question from
`OrderedEvents` by `TurnId`. Event facts that make this work:
- Direct hits alone carry a `HitIndex`; recoil, contact damage, and Life Orb do not.
- A hit on a Substitute publishes `Damage` without `HPChanged`.
- Substitute's own cost publishes `HPChanged` (Cause Move, source = target, no `HitIndex`), so it must be excluded by move
  id. Struggle recoil needs the same exclusion.

**Reset:** none. The scan runs backwards, stops at the first event older than the turn it needs, and stops at the
`LeftActiveSlot` or `EnteredActiveSlot` event of the battler in question. Leaving the field and a new turn therefore clear the history.
Retaliate does not stop at a switch.

**Failure rule for Stomping Tantrum** (last turn, the user's action):
1. No `ActionStarted`: not failed.
2. No `MoveUsed`: failed, unless it was a recharge turn. Recharge is denied in the action-start checkpoint, so its
   `ActionCanceled` has the same `ResolutionId` as `ActionStarted`; every pre-move denial is a later resolution.
3. `ActionCanceled` with Cause Targeting: failed.
4. Damaging move: any `Damage` with a `HitIndex` is a success. Status move: any state change published by the move is a success.
5. Otherwise failed when a `Missed`, `Immunity`, `Unreachable`, `EffectBlocked`, `EffectFailed`, `EffectCapped`, or
   `EffectPrevented` event exists. Only `Protected`, or nothing (a charging turn), is not failed.

**Effects on other systems**
- *Stale identity:* `ExpectedEventCount` and the locked-action identities already cover both inputs.
- *Snapshot and replay:* no new field or event; the schema stays at whatever Batch 9 leaves. Equal runs give equal logs.
- *RNG:* no new draw.
- *Fallback:* if a needed distinction turns out not to be in the events, add one explicit battler field for that fact only, with
  every reset site and identity comparison, and record it here.

## Files

| New file (`Game/Source/PokemonSolarus/Private/`) | Owns |
|---|---|
| `Battle/BattleTurnHistory.h/.cpp` | Pure read-only questions over ordered events and locked actions. No state, events, or RNG |
| `Tests/BattleTurnHistoryTests.cpp` | Atomic tests of each question on hand-built events |
| `Tests/BattleMoveBehaviorTurnHistoryTests.cpp` | The scenarios below |
| `Tests/BattleMoveBehaviorPowerTestSupport.h/.cpp` | `FPowerCase`, `ExpectedDamage`, `CheckPowers`, moved out of `BattleMoveBehaviorPowerRuleTests.cpp` so both files share them |

**Extend**
- `BattleDefinitions.h`, `EBattleMovePowerRule` (last value today: `UserRaisedStages = 11`):
  `DoubleIfTargetAlreadyActed = 12`, `DoubleIfTargetDamagedThisTurn = 13`, `DoubleIfDamagedByTargetThisTurn = 14`,
  `DoubleIfLastMoveFailed = 15`, `DoubleIfPartyMemberFaintedLastTurn = 16`.
- `BattleMovePower.h/.cpp`: five boolean facts; `TryResolvePower` cases through `DoubleIf`; the last value in `IsKnownRule`.
- `BattleEffectExecutorMovePower.cpp`, `TryResolveMovePower`: ask `BattleTurnHistory` only for the rule in use.
- `BattleDataTableAdapter.cpp` `TryParsePowerRule`. No change expected in `BattleDefinitionCatalog.cpp` or the move comparators, which
  already handle `PowerRule`.
- Harness (`BattleMoveBehaviorScenarioTestSupport`): opponent first-turn move, opponent switch turn, player reserve move, and in
  Doubles a move and Speed per battler.
- `BattleMovePowerTests.cpp`; the Battle, Tests, SourceData, and MoveSweep README files.
- No new behavior in `BattleEffectExecutor.cpp` or any other file above 1,000 lines.

**Opponent AI:** no change. `GetNeutralPower` leaves the new facts false, so the AI scores the authored power. It does not predict
turn order or damage, as with Batch 20's rules.

## Data and import

- Append six rows to `moves.json` (`Flags`: `MakesContact`, `BlockedByProtect`, plus whatever the generator gives comparable contact
  rows; `TargetClass` SelectedOpponent; one Damage effect; the `PowerRule`) and six to `move_presentations.json`. Keep existing rows byte-stable.
- Generate with `generate_pokeapi_move_batch.py` from the pinned PokeAPI commit. Add the moves' effect ids to its `POWER_RULES`
  after reading them from the CSV, and check that no other catalog move shares an id. Text: version group 18.
- `battle_source_validation.py`: add the five names to `BASE_POWER_RULES`. Extend `tests/test_dex_part2_state_power.py`.
- Import profile `dex_part2_damage`: probe, import, verify, editor closed. Learnsets need no change.

## MoveBehavior scenarios

Each checks exact damage against the expected power, from both sides of the condition.

- **Payback:** target slower 50; target faster 100; target asleep and faster 100; target switched in this turn 50; end-of-turn
  replacement that then moves first 100; Technician at 50 and not at 100.
- **Assurance:** no damage 60; target hurt earlier by its own recoil, Life Orb, or confusion 120; ally hit it first (Doubles) 120; hazards on
  a switch-in 120; target made a Substitute this turn 60 (damage to the Substitute); damage last turn only 60.
- **Revenge and Avalanche:** user hit first 120; target used a status move 60; user behind a Substitute 60; multi-hit 120; hit by
  the other opponent only (Doubles) 60; acts after a slower target because of priority -4.
- **Stomping Tantrum:** first turn 75; after a success 75; after a miss, an immunity, full paralysis, flinch, and a capped Swords Dance 150 each;
  after Protect, a recharge turn, and a charging turn 75 each; failure, success, then use 75; user switched out and back 75.
- **Retaliate:** no faint 70; party member knocked out last turn 140; fainted at end of turn from poison 140; two turns ago 70;
  opponent's faint 70.
- **Transform (Batch 9 landed):** one row, a transformed user or target keeps its history.
- **Atomic only:** Bag action before Payback, Struggle recoil and Assurance, disobedience, the spread and Protect mix, ally damage and Revenge.

## Sweep

- Run `Invoke-MoveSweep.ps1 -Moves` with the six names, not `-Changed`.
- `move_sweep_rules.py`'s Technician rule already accepts any `PowerRule`.
- `oracle/damage_oracle.mjs` uses the authored power. It must double Payback in setups where the defender acts first, and Assurance or
  Revenge where a setup damages the target or the user in the same turn. Check the runner's Speeds and setup moves before changing it.
- The sweep does not prove the conditions; MoveBehavior does. Add that to the README's known limits.
- Fix or explain every FAIL and FAULT.

## Overlap with Ability Batch 9

Batch 9 also changes `BattleDefinitions.h`, `BattleDataTableAdapter.cpp`, `BattleDefinitionCatalog.cpp`, `BattleState.*`,
`BattleEvent.*`, the switch pipeline, `moves.json`, `move_presentations.json`, `battle_source_validation.py`, `move_sweep_rules.py`,
the harness, and the README files. Before building, confirm:
1. enum value 12 is still free and nothing else took a `PowerRule` slot;
2. Substitute, switch, faint, and denial events still have the shapes listed above, and end-of-turn faints keep the ending turn's id;
3. the new `Transformed` event counts as a success in the failure rule.

## Order and validation

1. Enum, facts, `BattleTurnHistory`, adapter, and their atomic tests, with all header edits together. 2. Validator, generator, rows, Python tests.
3. Probe, import, verify. 4. Harness and scenarios. 5. Sweep.
6. `Invoke-Validation.ps1 -Filter PokemonSolarus.Battle.MoveBehavior`, then `-Filter PokemonSolarus.Battle`, and one `-ForceUnity` build.
7. README files, handoff, `active.md`, and `completed-milestones.md`: complete by automated checks, uncommitted, not owner-accepted.

PIE stays the owner's and does not gate the batch.

## Owner choices (built with these defaults; the owner has not reviewed them)

1. **Payback after the target's trainer used a Bag item:** doubles (Bulbapedia, Gen V onward).
2. **Stomping Tantrum after disobedience:** doubles, like every other action stopped before the move.
3. **Retaliate with a partner trainer:** only the user's own party counts, as in Showdown's multi battles.
4. **Opponent AI:** scores the undoubled power.
5. **Battle text:** none added; neither source mentions a message for the doubled power.
