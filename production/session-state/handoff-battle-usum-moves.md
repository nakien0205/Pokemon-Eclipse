# Handoff: Battle engine toward USUM — move batches

**Written:** 2026-11-17 at the end of a long session. Read this, `active.md`, and
the memory notes, then continue from **Next**.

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

- Source catalog: 233 moves, 231 presentations. Undefined learnset moves:
  195 of 403 in the Dex 051–150 range, 230 across all learnsets.
- Battle Automation: 535 of 555 pass. The 20 failures predate this work (listed
  in `active.md` → Known issues).
- Python tooling tests: all pass (70) after the 2026-12-11 pin removal.
- Nothing is committed. The worktree also holds unrelated owner/Codex changes
  (UI feedback files, overworld assets); leave them alone.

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

- Bash heredocs containing backticks or some quote patterns get mangled by the
  tool; write scripts with the Write tool and run them with `python -I`.
- Unreal Editor must be closed for the import and the build (Live Coding blocks it).
  Never close it yourself without the owner confirming work is saved.
- Spread moves with a secondary (Rock Slide, Twister, Icy Wind, Heat Wave, Bulldoze,
  Muddy Water, Acid, Bubble, Lava Plume, Sludge Wave, Poison Gas) are deferred: earlier
  batches authored Discharge single-target, and spread-with-secondary support is unproven.
- Multi-stat secondaries (Ancient Power, Silver Wind, Ominous Wind) roll once for all
  stats; separate descriptors would roll separately, so they need engine support.
- Battle text has no "Hit N times!" message for multi-hit moves (a presentation gap).
- The opponent AI scores direct-damage moves with stand-in power (see
  `GetDirectDamageScoringPower` in `BattleOpponentStrategicSelector.cpp`).

## Next

1. Batch 11 is accepted; start the next batch.
2. Next batches, in suggested order:
   - **High-critical-hit moves** (Slash, Night Slash, Stone Edge, Leaf Blade, Psycho Cut,
     Cross Chop, Karate Chop, Crabhammer, Razor Leaf, Air Cutter, Shadow Claw, Crush…):
     needs one small engine flag (critical stage +1 in `TryBuildCriticalInput`).
   - **Spread moves with secondaries** (list above): needs proof that
     `AllResolvedTargets` secondaries work per target.
   - **Self-KO / locking / two-turn moves** (Explosion, Self-Destruct, Outrage, Thrash,
     Petal Dance, Dig, Dive, Bounce): new engine work.
   - **Hail** (after confirming the reading above).
3. Separately, fixing the 20 stale failing Battle tests would give a clean regression
   baseline before larger engine changes.
