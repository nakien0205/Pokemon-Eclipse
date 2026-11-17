# Handoff: Battle engine toward USUM — move batches

**Written:** 2026-11-17, updated after Batch 15 for Batch 16. Read this, `active.md`,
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

- Source catalog: 305 moves, 303 presentations. Undefined learnset moves:
  135 of 403 in the Dex 051–150 range, 158 across all learnsets.
- Battle Automation: 543 of 563 pass (MoveBehavior 13/13). The 20 failures predate
  this work (listed in `active.md` → Known issues).
- Python tooling tests: 124 of 126 pass. Two failures in
  `tests/test_dex_part2_single_stat_stages.py` predate this work (stale 132/80 pins).
- Batches 9-11 are committed on `battle/usum-moves-batch9-11` (main checkout);
  Batches 12-14 are committed on `claude/battle-usum-moves-next-ba50e9` (worktree
  `.claude/worktrees/battle-usum-moves-next-ba50e9`). Batch 15 is in that worktree,
  **uncommitted** (commit only when the owner asks). Continue on that branch.
  The main checkout also holds unrelated owner/Codex changes (UI feedback files,
  overworld assets); leave them alone.

## How a move batch is done (recipe)

1. Pick moves: classify undefined learnset moves by PokeAPI effect, Gen VII values.
   `Game/SourceData/Battle/generate_pokeapi_move_batch.py <csv dir> <out.json> <slugs...>`
   builds rows for already-supported families. Fetch the CSVs from PokeAPI commit
   `575291cdb197a7e3a320297be276c9de4ef8401a` (`data/v2/csv/`). Project Pokémon
   blocks automated fetches (403), so descriptions come from `move_flavor_text`
   (version group 18, English, CRLF line breaks).
2. Append rows to `Initial/moves.json` and `Initial/move_presentations.json` in the
   existing 2-space format (byte-stable; files must end `\n]\n`).
3. In `battle_source_validation.py`: new `*_IMPORT_FAMILIES` + add to
   `APPROVED_IMPORT_PROFILES`, `EXPECTED_COUNTS`, `ACCEPTED_*_HASHES` (+ merge into
   `ACCEPTED_SOURCE_HASHES`), a pin table (Batch 11 uses canonical row SHA-256),
   the presentation id set, and a `_validate_*` call. Add the profile to
   `import_initial_battle_data.py` (`selected_import_families` + error text).
4. Write `dex_051_150_part2_batchN_provenance.json` and
   `tests/test_dex_part2_<name>.py`. Update count/gap pins in older Python tests
   (grep for the previous counts), and change the previous batch's
   `result_source_sha256` check to slice at the new batch's first move.
5. C++ pins: `ExpectedMoves` and the move manifest + coverage count in
   `Private/Tests/BattleCanonicalIntegrationTestSupport.cpp`, plus
   `BattleCanonicalContentTests.cpp` and `BattleRuntimeDataSourceTests.cpp`.
6. Add behavior rows to `Private/Tests/BattleMoveBehaviorScenarioTests.cpp`
   (forced dice via `BattleTest::FPurposeBattleRandom`).
7. Import with the editor closed: `UnrealEditor-Cmd.exe <uproject> -run=pythonscript
   -script=<import_initial_battle_data.py>` with `C10B_IMPORT_PROFILE=<profile>`,
   `C10B_EVIDENCE_ROOT=Game/Saved/AutomationReports/<unique>`, and
   `C10B_IMPORT_MODE` = `probe`, then `import`, then `verify`.
8. Validate: `Invoke-Validation.ps1 -Filter PokemonSolarus.Battle.MoveBehavior`, then
   `-Filter PokemonSolarus.Battle` (expect only the 20 known failures). The test step
   now runs fine when launched by Claude.
9. Update `Game/SourceData/Battle/README.md`, then record acceptance in
   `production/acceptance/completed-milestones.md` and `active.md`.

## Gotchas

- A fresh worktree checks the source out as CRLF (`core.autocrlf=true`), which breaks
  every pinned hash. Convert `Game/SourceData/Battle/**` back to LF (the index is LF;
  `git diff` stays empty) before running the Python tests or appending rows.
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
- Changing a row that is already pinned (as Batch 13 did to Discharge) breaks every
  later batch's historical byte check; `tests/source_history.py` undoes such a
  correction before those checks.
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
- `BattleMoveBehaviorScenarioTests.cpp` is at 1,793 lines (organization decision for
  Batch 15: one behavior family sharing one harness, kept whole under the 2,000-line
  guardrail). Before adding Batch 16 rows, move the harness (`FScenario`, `TryRun`,
  `Check`, the spread helpers) into a private support header/source and put new rows in
  their own test file, per `docs/engineering/code-file-organization.md`.
- Recharge does not change the decision request: the recharging user still picks its
  move, and the action is denied at action start, so a two-turn scenario covers it.

## Next: Batch 16

Batch 15 is accepted. Batch 16 is not chosen yet: propose it to the owner with
a recommendation and multiple-choice options before building.

**Batch 15 facts checked (USUM):** Gust doubles and Sky Uppercut and Hurricane reach
against Fly and Bounce users (both use `Condition.FlySemiInvulnerable`); Whirlpool's
Dive doubling and Hurricane/Gust against Sky Drop wait for those moves (recorded as
`deferred` in the provenance); `RainAlwaysHitsSunAccuracyFifty` accepts Hurricane
(accuracy 70, proven in rain and sun). Whirlwind and Play Nice ignore Protect.

**Recommended Batch 16: the last data-only sweep (8 moves), each with a behavior row.**
A reclassification of the 158 undefined moves by PokeAPI effect found only these that
may need no engine change. Every one must be proven by a `MoveBehavior` row; if a row
fails because the engine lacks the path, drop that move to the engine list instead of
patching the engine inside a data batch.

| Moves (learnsets) | Shape to reuse | Check |
|---|---|---|
| Petal Blizzard (3) | All-adjacent spread damage (Bulldoze target class, no secondary) | Hits ally and both opponents in a Double |
| Block (1) | Mean Look's `Condition.Trap` | Target cannot switch |
| Feint (8) | `BreaksProtection` flag (implemented in `CheckProtection`/`ApplyProtectionBreaking`, used by no move yet); priority +2 | Hits through Protect and lifts it |
| Heal Pulse (4) | `Heal` 1/2 on `ResolvedTarget` (the validator allows it; no move uses it yet) | Heals the target by half its max HP |
| Swagger (5), Flatter (4) | Certain target `ModifyStatStage` (+2 Attack / +1 Sp. Atk) then certain `Condition.Confusion` | Both apply; Gen VII confuses even at +6 |
| Dragon Tail (3), Circle Throw (2) | Damage, then Roar's `Switch` on `ResolvedTarget` (U-turn proves damage + Switch on the user only); priority -6 | Forced switch after the hit; no switch without a reserve |

Options to offer: (A) the 8-move sweep above (recommended: cheap, and it proves three
unused engine paths); (B) Focus Energy (23 learnsets, the most-learned undefined move)
plus Laser Focus, a new critical-stage volatile; (C) self-KO and locking moves
(Explosion, Self-Destruct, Outrage, Thrash, Petal Dance) or Dig and Dive (new
semi-invulnerable conditions hit by Earthquake/Surf); (D) Hail (confirm the reading
under Owner decisions first), then Blizzard's hail accuracy.

**The rest of the 158 need engine work.** Largest groups: about 60 single-target damage
moves with special rules (variable power: Gyro Ball, Low Kick, Flail, Reversal, Electro
Ball, Heavy Slam; conditional power: Hex, Brine, Payback, Assurance, Venoshock, Wake-Up
Slap, Acrobatics; Fake Out, Sucker Punch, Pursuit, Counter, Mirror Coat, Focus Punch,
Rollout, Fury Cutter, crash damage for Jump Kick and High Jump Kick, Psyshock and
Psystrike, Freeze-Dry, Twineedle, Tri Attack); about 45 unique moves (Focus Energy,
Rest, Endure, Baton Pass, Belly Drum, Stockpile/Spit Up/Swallow, Curse, Substitute-like
and copy moves, Transform, Soak, Psych Up, Spite); heal moves (Roost, Moonlight,
Synthesis); field moves (Haze, Hail, Mud Sport, Water Sport, Gravity, Wide Guard, Quick
Guard); Dream Eater; Sheer Cold (Gen VII Ice immunity); multi-stat secondaries (Ancient
Power, Silver Wind, Ominous Wind roll once for all stats).

**Later batches (new engine work), in suggested order:** Focus Energy; self-KO and
locking moves; Dig and Dive; Hail; multi-stat secondaries; then the variable- and
conditional-power families.

Separately, fixing the 20 stale failing Battle tests would give a clean regression
baseline before larger engine changes.
