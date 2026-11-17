# Handoff: Battle engine toward USUM — move batches

**Written:** 2026-11-17, updated after Batch 14 for Batch 15. Read this, `active.md`,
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

- Source catalog: 279 moves, 277 presentations. Undefined learnset moves:
  153 of 403 in the Dex 051–150 range, 184 across all learnsets.
- Battle Automation: 540 of 560 pass. The 20 failures predate this work (listed
  in `active.md` → Known issues).
- Python tooling tests: 116 of 118 pass. Two failures in
  `tests/test_dex_part2_single_stat_stages.py` predate this work (stale 132/80 pins).
- Batches 9-11 are committed on `battle/usum-moves-batch9-11` (main checkout);
  Batches 12-13 are committed on `claude/battle-usum-moves-next-ba50e9` (worktree
  `.claude/worktrees/battle-usum-moves-next-ba50e9`), and Batch 14 is committed on the
  same branch. Continue on that branch.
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

## Next: Batch 15

Batch 14 is accepted. Batch 15 is not chosen yet: propose it to the owner with a
recommendation and multiple-choice options before building.

**Recommended Batch 15: one more data-only batch (26 moves).** 184 learnset moves are
undefined (153 in the Dex 051–150 range). A classification of all 184 by PokeAPI meta
category found these 26 buildable from descriptors and flags already in the catalog. The
generator produced rows for all 26 with no skips; the hand mapping listed is still needed.

| Group | Moves | Shape to reuse / hand mapping |
|---|---|---|
| Two secondaries | Fire Fang, Ice Fang, Thunder Fang (10% status + 10% flinch) | Generator output as is; add a MoveBehavior row proving the two rolls are independent |
| Status secondary | Flame Wheel (10% burn, `ThawsUser`), Nuzzle (100% paralysis) | Generator output as is |
| Target stat secondary | Low Sweep (100% Speed -1), Moonblast (30% Sp. Atk -1) | Generator output as is (Mud Shot shape) |
| Certain self drop | Superpower (Atk/Def -1), Hammer Arm (Speed -1), Leaf Storm (Sp. Atk -2) | Generator writes 100/100 chances; hand-map to certain 1/1 like Close Combat (not a secondary in Gen VII) |
| Spread | Hyper Voice (sound), Powder Snow (10% freeze), String Shot (status, Speed -2) | Generator output as is (Batch 13/14 shape) |
| Airborne reach | Gust (+ doubling pair, like Twister), Sky Uppercut (reach only), Hurricane (Thunder's reach + weather-accuracy flags, 30% confusion) | Add the flags by hand |
| Recharge | Giga Impact | Append Hyper Beam's `Recharge` descriptor |
| Trap | Whirlpool | Generator output as is (Batch 14 trap shape) |
| Status moves | Eerie Impulse, Play Nice (always hits, ignores Protect), Tickle | Generator output as is |
| Self boosts | Hone Claws, Quiver Dance, Work Up, Shell Smash (-1 Def/Sp. Def, +2 Atk/Sp. Atk/Speed) | Generator output as is |
| Force switch | Whirlwind | Copy Roar's `Switch` descriptor (generator leaves it empty); not a sound move |

Before building, check the Gen VII facts the classification did not: Gust/Hurricane
power against Bounce users, Whirlpool versus Dive (Dive is undefined, so no doubling
yet), and that `RainAlwaysHitsSunAccuracyFifty` accepts Hurricane (accuracy 70).

**The rest of the 184 need engine work.** Largest groups: 63 single-target damage moves
with special rules (variable power such as Gyro Ball, Low Kick, Flail; conditional power
such as Hex, Brine, Payback; Fake Out, Sucker Punch, Pursuit, Counter, Focus Punch, Dig,
Dive, crash damage for Jump Kick), 25 unique self moves (Focus Energy has 23 learnsets,
Rest, Endure, Baton Pass, Belly Drum, Stockpile), 22 unique target moves (Spite,
Transform, Soak, Psych Up), field moves (Haze, Hail, Mud Sport, Water Sport, Gravity),
heal-by-weather (Moonlight, Synthesis), Roost, Dream Eater, Sheer Cold (Gen VII Ice
immunity), Freeze-Dry, Psyshock, Twineedle (poison per hit).

**Later batches (new engine work), in suggested order:**

- **Self-KO / locking / two-turn underground or underwater moves**: Explosion,
  Self-Destruct (user faints), Outrage, Thrash, Petal Dance (2-3 turn lock, then
  confusion), Dig and Dive (new semi-invulnerable conditions, hit by Earthquake/Surf
  for double damage).
- **Hail** (after the owner confirms the reading above); then Blizzard's hail accuracy.
- **Multi-stat secondaries** (Ancient Power, Silver Wind, Ominous Wind): one roll for
  all stats.

Separately, fixing the 20 stale failing Battle tests would give a clean regression
baseline before larger engine changes.
