# Handoff: Battle engine toward USUM — move batches

**Written:** 2026-11-17, updated 2026-12-11 (pin removal, Batches 12-18 on this branch). Read this, `active.md`,
and the memory notes, then continue from **Next**.

## Owner decisions (settled; do not reopen)

- Goal: a battle engine complete up to USUM **content**. Skip Mega Evolution,
  Z-Moves, Primal Reversion, and Ultra Burst.
- Mechanics that already exist keep their Gen IX rules. Everything newly added
  follows Gen VII (USUM) rules.
- Hail is wanted. My reading (not yet confirmed): add Gen VII Hail as its own
  weather with chip damage and leave the existing Gen IX Snow untouched. Confirm
  before implementing.
- Mechanics are proven by automated scenario tests; ask the owner for PIE only
  when on-screen presentation changes. PIE itself stays the owner's.

## State at handoff

| Batch | Content | Status |
|---|---|---|
| 9 | 8 direct-damage moves + new `BattleDirectDamage` engine rules | Owner-accepted (PIE) |
| 10 | 16 flinch + 14 multi-hit moves (data only) | Owner-accepted (automated checks) |
| 11 | 51 secondary-effect, status, drain, recoil moves (data only) | Owner-accepted (automated checks) |
| 12 | 15 high-critical-hit moves + new `HighCriticalRatio` flag (stage +1, 1/8) | Owner-accepted (automated checks) |
| 13 | 11 spread moves with per-target secondaries + Discharge fixed to all-adjacent (data only) | Owner-accepted (automated checks) |
| 14 | 20 moves on existing descriptors: 1/3 recoil, 3/4 drain, trapping, Detect, self boosts, two-turn, spread (data only) | Owner-accepted (automated checks) |
| 15 | 26 moves on existing shapes: Fang moves, self drops, spread, airborne reach, Giga Impact, Whirlpool, Whirlwind, status stat moves (data only, profile `dex_part2_existing_shapes`) | Owner-accepted (automated checks) |
| 16 | 8 target-effect moves: Petal Blizzard, Block, Feint, Heal Pulse, Swagger, Flatter, Dragon Tail, Circle Throw (data only, profile `dex_part2_target_effects`) | Owner-accepted (automated checks) |
| 17 | Focus Energy + `Condition.FocusEnergy` (critical stage +2 while held); first batch with engine work since 12 (profile `dex_part2_focus_energy`, imports conditions too) | Accepted (automated checks) |
| 18a | Self-Destruct, Explosion + new `UserFaintsOnUse` move flag (user faints after the effect list, even on a miss, Protect, or immunity) (profile `dex_part2_self_ko`) | Owner-accepted (automated checks) |
| 18b | Thrash, Petal Dance, Outrage + `RampageLock` flag + `Condition.Rampage` (2-3 locked turns, menu locked, final-turn confusion) (profile `dex_part2_rampage`, imports conditions) | Owner-accepted (PIE, 2026-12-15) |

- Source catalog: 319 moves, 317 presentations, 43 conditions. Undefined learnset
  moves: 124 of 403 in the Dex 051–150 range, 144 across all learnsets.
- Batches 9-17 are committed on `battle/usum-moves-batch9-11` with the content pins
  removed (2026-12-11). Batch 18 was ported here from the old worktree without its
  pins and committed after owner PIE (2026-12-15). Continue on this branch; the old
  worktree `.claude/worktrees/battle-usum-moves-next-ba50e9` is superseded.
- Battle Automation: 552 of 572 pass (MoveBehavior 21/21). The 20 failures predate
  this work (listed in `active.md` → Known issues). Python tooling tests: all 98 pass.

## How a move batch is done (recipe)

1. Pick moves: classify undefined learnset moves by PokeAPI effect, Gen VII values.
   `Game/SourceData/Battle/generate_pokeapi_move_batch.py <csv dir> <out.json> <slugs...>`
   builds rows for already-supported families. Fetch the CSVs from PokeAPI commit
   `575291cdb197a7e3a320297be276c9de4ef8401a` (`data/v2/csv/`). Project Pokémon
   blocks automated fetches (403), so descriptions come from `move_flavor_text`
   (version group 18, English, CRLF line breaks).
2. Append rows to `Initial/moves.json` and `Initial/move_presentations.json` in the
   existing 2-space format (byte-stable; files must end `\n]\n`).
3. Run `python -I battle_source_validation.py`; it must report `"valid": true`.
   No hashes, counts, pin tables, or C++ manifest lists need editing (removed
   2026-12-11; the validator checks rules and the C11A manifest reads the catalog).
   Reuse the existing two-table import profile `dex_part2_damage`
   (`moves` + `move_presentations`); add a profile only for a new table mix.
4. Add Python tests only for a new authoring rule (a new descriptor shape or
   flag), not for the batch's rows. A provenance file is optional.
5. (No C++ count or manifest edits.)
6. Add behavior rows in a new behavior-family test file on the shared harness
   `Private/Tests/BattleMoveBehaviorScenarioTestSupport.*` (forced dice via
   `BattleTest::FPurposeBattleRandom`), like `BattleMoveBehaviorTargetEffectsTests.cpp`.
7. Import with the editor closed: `UnrealEditor-Cmd.exe <uproject> -run=pythonscript
   -script=<import_initial_battle_data.py>` with `C10B_IMPORT_PROFILE=<profile>`,
   `C10B_EVIDENCE_ROOT=Game/Saved/AutomationReports/<unique>`, and
   `C10B_IMPORT_MODE` = `probe`, then `import`, then `verify`.
8. Sweep the batch's interactions: `Game/Tools/MoveSweep/Invoke-MoveSweep.ps1 -Changed`
   (or `-Moves ...` after committing). Every FAIL or FAULT in `out/report.md` must be
   fixed or explained; GAP rows name abilities/items the engine lacks (2026-12-15:
   Sturdy, Battle/Shell Armor, Pressure, Cursed Body, Flame Body, Damp, Scrappy). The
   sweep's first finding, Grassy/Misty Terrain halving final damage instead of base
   power, was fixed 2026-12-15 (`TryGetTerrainTargetPowerModifierQ12`).
9. Validate: `Invoke-Validation.ps1 -Filter PokemonSolarus.Battle.MoveBehavior`, then
   `-Filter PokemonSolarus.Battle` (expect only the 20 known failures). The test step
   now runs fine when launched by Claude.
10. Update `Game/SourceData/Battle/README.md`, then record acceptance in
   `production/acceptance/completed-milestones.md` and `active.md`.

## Gotchas

- The `-run=pythonscript` commandlet writes `unreal.log` lines only to
  `Game/Saved/Logs/PokemonSolarus.log`, not stdout; read results there.
- `MoveBehavior` single-battle rows can play several turns, resolve the last end of
  turn, and seed the player's major status; seeding a status needs its trigger
  registration (`FBattleMajorStatusRules::TryRegisterTriggers`) or the action is rejected.
  A frozen battler thaws naturally on a 0 draw, so scenarios force the thaw draw high.
- Shell Armor and Battle Armor are in the data, but nothing sets
  `bDefenderBlocksCritical`, so they do not block critical hits yet.

- Bash heredocs containing backticks or some quote patterns get mangled by the
  tool; write scripts with the Write tool and run them with `python -I`.
- Unreal Editor must be closed for the import and the build (Live Coding blocks it).
  Never close it yourself without the owner confirming work is saved.
- Spread secondaries roll per target (proven by `MoveBehavior.SpreadSecondary` in a
  Double battle). `FPurposeBattleRandom` now uses several entries for one purpose in
  order, so a scenario can force different draws for each target.
- `DoublesPowerAgainstAirborneSemiInvulnerableTarget` only works with
  `ReachesAirborneSemiInvulnerableTarget` (the move fails otherwise); the validator
  now enforces the pair.
- Multi-stat secondaries (Ancient Power, Silver Wind, Ominous Wind) roll once for all
  stats; separate descriptors would roll separately, so they need engine support.
- Battle text has no "Hit N times!" message for multi-hit moves (a presentation gap).
- The opponent AI scores direct-damage moves with stand-in power (see
  `GetDirectDamageScoringPower` in `BattleOpponentStrategicSelector.cpp`).
- `Initial/moves.json` is not one `json.dumps` format: older rows differ. Append new
  rows per row (2-space indent, scalar lists such as `Flags` inline as `["A", "B"]`)
  after the final `}`; first assert the last batch's rows re-serialize byte for byte.
- The default `MoveBehavior` opponent move is Harden, which raises Defense: a scenario
  checking the target's Defense, or physical damage after a slower user, must give the
  opponent a stage-neutral move (Tackle).
- Doubled power is not doubled damage (the formula's +2 and modifier rounding do not
  double): Gust against Bounce lands at 1.75x-2x of plain damage, not 2x +/-1.
- `MoveBehavior` single rows can force several secondary draws in order
  (`Dice.SecondaryDraws`) and bench a Snorlax for the opponent (`bOpponentReserve`).
- The MoveBehavior harness (`FScenario`, `TryRun`, `Check`, the spread helpers) lives in
  `BattleMoveBehaviorScenarioTestSupport.h/.cpp` (split out in Batch 16; forced-Unity
  build checked). Rows can seed opponent stat stages (`OpponentStartStages`) and read
  whether the target may switch next turn (`bReadTargetSwitchLegality`, which locks one
  extra selection after the outcome is read).
- Recharge does not change the decision request: the recharging user still picks its
  move, and the action is denied at action start, so a two-turn scenario covers it.

## Next: Batch 19

Batch 18 (18a Self-Destruct, Explosion; 18b Thrash, Petal Dance, Outrage) is accepted and
committed (owner PIE passed 2026-12-15). Propose Batch 19 with a recommendation and
multiple-choice options.

**Batch 18b facts:** `RampageLock` (bit 25) and the plain volatile `Condition.Rampage`. Pure
rules in `Private/Battle/BattleRampage.h/.cpp` (roll 2-3 via
`Rule.Volatile.Rampage.Duration`, `ResolveLockedTurn`, `TryGetLockedMove` = holder's
`LastMoveId`). The volatile's `RemainingTurns` counts locked turns still owed; its
`LayerCount` is 1 when the lock was resolved this turn. `TryApplyPostMoveRampage`
(`BattleEffectExecutorRampage.cpp`, after the self-KO step) starts the lock when the move
connected (`bMoveAffectedDifferentBattler`), keeps it after a connecting non-final turn, and
otherwise removes it, applying confusion through the ordinary ApplyCondition checks on the
final turn. `TryBuildDecisionRequest` offers only the locked move (skipping Choice/PP/gate
checks) and marks other moves, otherwise-legal switch slots, Switch, Bag, and Run with the
new reason `RampageLocked` (24). Pre-move spends no PP on a locked turn. `ResolveEndTurn`
drops a lock with `LayerCount` 0 (the holder never acted) and re-arms the rest. Rules came
from Showdown's `lockedmove` (miss/immune/Protect on a non-final turn ends the lock without
confusion; the final turn always confuses). Deferred: confusion when the user cannot act on
its final turn; a locked turn with no target keeps the lock; no "due to fatigue" text.
UI: the move selector maps `RampageLocked` (new display reason) and accepts a legal locked
move at 0 PP; Bag/Switch/Run reasons have rampage texts. The same session fixed an older
gap: the move selector rejected Taunted, Encored, Disabled, and ChoiceLocked moves, so a
Taunted player hit a selector error; `TryMapMoveUnavailableReason` now maps all five lock
reasons (test `Step1.Presentation.Adapter.MoveLockReasons`). The reason texts are agent
placeholders in `BattlePresentationAdapter*.cpp`; the owner may reword them.

**Batch 18a facts:** `UserFaintsOnUse` (bit 24) is checked by
`FStateExecutionContext::TryApplyPostMoveUserFaint` (`BattleEffectExecutorUserFaint.cpp`),
called right after `TryExecute` and before held-item intents, forced switches, and Life
Orb. It sets HP to 0 and publishes Damage + HPChanged on the user, so the existing faint
resolver handles it; a double KO is the existing simultaneous-faint Defeat. The user does
not faint when pre-move gates stop it or target resolution finds no target (the executor
never runs). Damp is deferred (`Ability.Damp` has no rule). The generator maps PokeAPI
effect 8 to the flag. The MoveBehavior harness gained `BattleOutcome`, `OutcomeCause`,
`UserHPAfter` (spread), and a const `FSpreadOutcome::For`.

**Batch 17 facts:** Focus Energy is Substitute's shape on `Condition.FocusEnergy`, a plain
volatile (cleared on switch-out, a second use fails). `TryBuildCriticalInput` adds
`StageModifier` 2 while the user holds it. The MoveBehavior harness gained
`PlayerFirstTurnMove`, `PlayerVolatiles`, and `PlayerMoveFailures`. Deferred: Laser Focus
(needs a timed volatile ending after the next turn and refreshing on reuse; one learnset)
and the "is getting pumped!" battle line (a presentation gap; Minimize has the same gap).

**Remaining options after Batch 18** (every remaining move needs engine work): (B) Dig and
Dive (new semi-invulnerable conditions hit by Earthquake and Surf, plus Whirlpool's Dive
doubling); (C) Hail (confirm the reading under Owner decisions first), then Blizzard's
hail accuracy; (D) timed volatiles (Laser Focus, plus other turn-limited self effects);
(E) fix the 20 stale failing Battle tests first for a clean regression baseline.

**The rest need engine work.** Largest groups: about 60 single-target damage
moves with special rules (variable power: Gyro Ball, Low Kick, Flail, Reversal, Electro
Ball, Heavy Slam; conditional power: Hex, Brine, Payback, Assurance, Venoshock, Wake-Up
Slap, Acrobatics; Fake Out, Sucker Punch, Pursuit, Counter, Mirror Coat, Focus Punch,
Rollout, Fury Cutter, crash damage for Jump Kick and High Jump Kick, Psyshock and
Psystrike, Freeze-Dry, Twineedle, Tri Attack); about 45 unique moves (Rest, Endure, Baton Pass, Belly Drum, Stockpile/Spit Up/Swallow, Curse, Substitute-like
and copy moves, Transform, Soak, Psych Up, Spite); heal moves (Roost, Moonlight,
Synthesis); field moves (Haze, Hail, Mud Sport, Water Sport, Gravity, Wide Guard, Quick
Guard); Dream Eater; Sheer Cold (Gen VII Ice immunity); multi-stat secondaries (Ancient
Power, Silver Wind, Ominous Wind roll once for all stats).

**Later batches (new engine work), in suggested order:** Dig and Dive; Hail; multi-stat secondaries; then the variable- and
conditional-power families.
