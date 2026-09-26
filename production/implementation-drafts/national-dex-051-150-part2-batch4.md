# National Dex 051–150 Part 2 — Batch 4 implementation draft

**Mode:** Production. **Status:** Draft for independent review; no implementation, import, build, test, or PIE is authorized by this document.

## Objective and live authority

Make exactly 14 currently referenced USUM level-up/evolution moves usable in Single Battle using existing Damage, always-hit, and action-priority contracts. The batch includes seven always-hit attacks, six ordinary damaging priority attacks, and Vital Throw, which is always-hit at priority -1. It proposes no new exclusion. The existing Ally Switch exclusion and every learnset reference remain intact. The owner selected separate batch approvals and Project Pokémon USUM presentation descriptions in the Batch 1 scope ledger. Batch 3 is completed and owner-accepted after a reported PIE pass; its historical draft preconditions are stale and must not be rerun as a gate.

The active session state remains StartTown PLAYABLE. This is the owner's separately requested Part 2 Production planning task, not authorization to alter StartTown or the active state. Live Battle source is under `Game/SourceData/Battle/Initial`; `dex_051_150_provenance.json` is directly under `Game/SourceData/Battle`, despite the path in the request. The current acceptance record is `production/acceptance/completed-milestones.md` (Batch 3 entry). The current source is 153 learnsets, 112 definitions, 60 presentations, one Ally Switch exclusion, and 403 distinct moves referenced by the 100 range species. Of these, 98 are defined, 305 are undefined, and 304 are undefined and unexcluded. All 153 learnsets reference 453 distinct moves, 351 undefined. The exact set is `(LevelUpMoves ∪ EvolutionMoves for the 100 manifest species) − Initial/moves.json:Name − Initial/single_battle_move_exclusions.json:Name`; compare full, case-sensitive IDs. The 14 IDs below are all in that set. If accepted and implemented exactly, totals become 126 definitions, 74 presentations, 291 raw undefined in range, 337 raw undefined overall, and 290 undefined/unexcluded in range. These are planned counts only; the current counts do not change by approving a draft.

Current SHA-256 source pins (UTF-8 source bytes): `moves.json` `80FF7E7D6021DFC1095F18CDE05C6BF38CEC73D571372E299BC1CC698297E6C0`; `move_presentations.json` `EA5CE95FD305F91FB980D1A52F1397DE4C79ED1719A27175E9AC35BD7F5DDD1C`; `move_learnsets.json` `42780CD36A035A909739C3E304C31F1B4C5CB369EC2CF9B6C5FB13F1362DFE56`; `single_battle_move_exclusions.json` `9EBC6B723307F8F5D4AE02F389B905E5518C024E376E3170371CF2B584C0A162`. Recompute before any future implementation rather than forcing the worktree to match these pins. Dirty work exists in source, imported assets, tests, UI, and other files; preserve it.

## Exact Batch 4 implementation classification

Every row has one `Damage` effect at order 0, chance 1/1, target `ResolvedTarget`, and neutral values for every other effect field. All have `TargetClass=SelectedOpponent`, `bUsesPP=true`, `bAllowsPPBoosts=true`, `BlockedByProtect`, and no other effect. `C` below adds `MakesContact`. For always-hit rows, `bAlwaysHits=true`, `Accuracy=0`; for priority rows, `bAlwaysHits=false` and the tabled numeric accuracy. A true always-hit skips the accuracy/evasion draw, not type immunity, Protect, Substitute, or ordinary semi-invulnerability. No move-ID branch or BattleEngine edit is authorized.

| Move ID suffix | PokeAPI effect | Type/category | Power/PP/accuracy | Priority | Contact |
|---|---:|---|---|---:|---|
| AerialAce | 18 | Flying/Physical | 60/20/always | 0 | C |
| AuraSphere | 18 | Fighting/Special | 80/20/always | 0 | — |
| FeintAttack | 18 | Dark/Physical | 60/20/always | 0 | C |
| MagicalLeaf | 18 | Grass/Special | 60/20/always | 0 | — |
| MagnetBomb | 18 | Steel/Physical | 60/20/always | 0 | — |
| ShadowPunch | 18 | Ghost/Physical | 60/20/always | 0 | C |
| ShockWave | 18 | Electric/Special | 60/20/always | 0 | — |
| AquaJet | 104 | Water/Physical | 40/20/100 | +1 | C |
| BulletPunch | 104 | Steel/Physical | 40/30/100 | +1 | C |
| ExtremeSpeed | 104 | Normal/Physical | 80/5/100 | +2 | C |
| IceShard | 104 | Ice/Physical | 40/30/100 | +1 | — |
| MachPunch | 104 | Fighting/Physical | 40/30/100 | +1 | C |
| VacuumWave | 104 | Fighting/Special | 40/30/100 | +1 | — |
| VitalThrow | 79 | Fighting/Physical | 70/10/always | -1 | C |

The numeric/target/effect authority is pinned [PokeAPI `moves.csv`](https://raw.githubusercontent.com/PokeAPI/pokeapi/575291cdb197a7e3a320297be276c9de4ef8401a/data/v2/csv/moves.csv) at commit `575291cdb197a7e3a320297be276c9de4ef8401a`, SHA-256 `8aafd37bf78f19471495c05b201545180f50f0a08a2a2a844d69f9837dd39ac9`; the matching `move_changelog.csv`, `move_flags.csv`, and `move_flag_map.csv` hashes are respectively `86c1511f6a0e29dcc5a885c5b8f125ffd502afbec9f69c7f2b85a3e0e8b001f8`, `1ebc43dfcbc635afcf4d34913158dbfd4cccbca0a496055c4a03e7ee5b9bc4d4`, and `399cf005933418f406b94729903bd1528e9088bddc3bc1966be6c442a625da1b`. Pinned [effect prose](https://raw.githubusercontent.com/PokeAPI/pokeapi/575291cdb197a7e3a320297be276c9de4ef8401a/data/v2/csv/move_effect_prose.csv), SHA-256 `f6d9bf0d28433a010a8b8b6a0a14d1ef72fbfcb997717f71b0e34483b7ee9697`, distinguishes effect 18 always-hit, effect 104 ordinary priority damage, and effect 79 Vital Throw's always-hit. The pinned USUM changelog must be checked before authoring; Project Pokémon's numeric `Accuracy` field must not override PokeAPI when it conflicts.

Use the [Project Pokémon USUM move pages](https://projectpokemon.org/home/pokedex/moves/usum/index-r18994/) for `DisplayName` and `ShortDescription`, extracting the `dd` paired with the `Description` `dt`, trimming only leading/trailing Unicode whitespace and preserving interior CRLF, spaces, punctuation and Unicode. Hash the UTF-8 bytes without BOM. The exact page slug and description SHA-256 pins are:

| ID suffix | USUM page slug | Description SHA-256 |
|---|---|---|
| AerialAce | aerial-ace-r18597 | 69f19f3a2760adbf15325c2acf9d1cebc2cb73d05e4e44220b53a48caf3560ff |
| AuraSphere | aura-sphere-r18661 | 25608603da75fb4fe8148c67fa8baac189494f6d1d77c0273d4c05fd4bcdac06 |
| FeintAttack | feint-attack-r18450 | f2b653b8ae1e665909655bc01b285c5d07766d284011808b639b4918f2ad8105 |
| MagicalLeaf | magical-leaf-r18610 | 7ee2dbf78d54c80027c26849a10974f99ba981b8c6c0a921313728fa17fdcb71 |
| MagnetBomb | magnet-bomb-r18708 | 18b58d8d12040dde5106a379725850112fb4d7e0b645060820dea9f6ca52b918 |
| ShadowPunch | shadow-punch-r18590 | 4b45871b3d92dc0721d01096e3c4fb12e2413413c6192a1287daa70ba5c50f41 |
| ShockWave | shock-wave-r18616 | 04b096dbbec4b8335e44cdbd320af65dc7f326b453406fa57157fe0dbbc89d76 |
| AquaJet | aqua-jet-r18718 | dedece0ae9f059c945754b90fd9eb2ca78b28215d31d7b7d51b41df2b4adb1f1 |
| BulletPunch | bullet-punch-r18683 | 5995fce3e7026d3352b636b73f10a040ec9a5db548ab9c9aaf34adc3fc4a8ed1 |
| ExtremeSpeed | extreme-speed-r18510 | c2094dd474f44a5a7446a9405faefaa5a1cfe4e69b9350db0bd5114a0eaabdf4 |
| IceShard | ice-shard-r18685 | ef51504b043bd32837587ce6fcdca20895e743a0bc30fa87ffbec899fa0789b5 |
| MachPunch | mach-punch-r18448 | 3b67e24cad13fa97f4dee4aeda95435f8ce22a8ce54d404ee8a57368f2a648b7 |
| VacuumWave | vacuum-wave-r18675 | a6082faeaeaee00c54c17b728b880c7b584a2d2820498005c29cace328c05f08 |
| VitalThrow | vital-throw-r18498 | 778b5e63843b1286f823b36eca79daba0d27b419f1aa23f721e59cb04cd6fccc |

Each page URL is `https://projectpokemon.org/home/pokedex/moves/usum/<slug>/` (the current site may redirect to `/pokedex/`). No external visual media is imported. If a source page, row, or hash differs, stop before source/asset mutation and seek a revised source pin.

## Preserved runtime and failure contract

`FBattleMoveDefinition` already carries `bAlwaysHits`, `Accuracy`, `Priority`, target, flags and ordered effects. `FBattleHitResolver::TryResolveAccuracy` returns a hit without a random draw for a valid always-hit row; the normal path applies accuracy/evasion and uses engine-owned RNG. `FBattleActionQueue` orders moves by frozen priority and speed; it already accepts -1, +1, and +2. The existing `Move.QuickAttack` and `Move.Swift` rows demonstrate priority and always-hit data shapes, while Batch 1 damage rows demonstrate the single Damage descriptor. The catalog, engine, and executor remain owners of legality, PP, targets, damage, RNG, event ordering, transaction, snapshots, and replay. On an invalid row, missing presentation, stale selection, absent target, immunity, Protect, Substitute, or semi-invulnerability, retain current fail-closed diagnostics and event-derived feedback. Always-hit cannot become an unconditional bypass of those other defenses. A rejected action must not mutate authoritative state or publish an accepted replay fact. No public/reflected/serialized Battle contract, new state, ability effect, visual asset, UI style, or event kind changes.

## Exact future implementation write set and file ownership

1. `Game/SourceData/Battle/Initial/moves.json` and `move_presentations.json`: append exactly 14 definitions and 14 pinned text rows, preserving the retained 112/60 rows and order. These are the two authoritative data families.
2. `Game/SourceData/Battle/dex_051_150_part2_batch4_provenance.json` (new): audit-only pinned numeric CSVs, descriptions/URLs/hashes, 14 facts, retained source hashes and expected 126/74/291/337 counts; it is not a runtime authority.
3. `Game/SourceData/Battle/battle_source_validation.py`: add one focused Batch 4 exact-facts/presentation check, update the expected 126/74 counts and current accepted move/presentation source hashes without weakening Batch 1–3 pins, and register only a two-family `dex_part2_always_hit_priority` import allowlist. Keep the existing cohesive source-bundle validator; do not split unrelated responsibilities.
4. `Game/SourceData/Battle/import_initial_battle_data.py`: expose that exact two-family profile through its existing transactional import and rollback path. Do not change the default profile or absent-baseline asset protocol.
5. `Game/SourceData/Battle/tests/test_battle_source_validation.py` and `test_import_initial_battle_data.py`: exact 14 IDs/facts/text hashes/counts/gaps, retained 112/60 row equality, unchanged learnsets and Ally Switch, malformed always-hit/priority/flag/target/description rejection, profile allowlist rejection, and existing two-table failure/restore cases. The tests own their respective validator and importer contracts; no shared helper is needed.
6. `Game/Source/PokemonSolarus/Private/Tests/BattleDexPart2AlwaysHitPriorityTests.cpp` (new): focused runtime data-driven tests for all 14 exact catalog descriptors and representative hit, immunity, Protect, Substitute, semi-invulnerability, no accuracy draw under adverse accuracy/evasion stages, normal accuracy miss, priority ordering (+2/+1/0/-1), PP, event-derived feedback, and deterministic replay. Keep its helpers file-local in a unique named private namespace with self-contained includes.
7. `Game/Source/PokemonSolarus/Private/Tests/BattleRuntimeDataSourceTests.cpp` and `BattleCanonicalContentTests.cpp`: update only exact production inventory and catalog-equivalence assertions from 112 to 126; preserve older content facts.
8. `Game/Source/PokemonSolarus/Private/Tests/BattleCanonicalIntegrationTestSupport.cpp` and `BattleCanonicalSingleEffectsIntegrationTests.cpp`: extend exact catalog coverage to 126 moves/437 definitions if the current 423 baseline is confirmed; preserve the deterministic sweep and older assertions. The focused new test must prove effects and priority rather than counting a blocked/no-op action as success. The large support file remains one cohesive fixture/coverage responsibility; no unrelated structural split.
9. `Game/SourceData/Battle/README.md`: update live Batch 4 counts, profile, source pins, and remaining-gap boundary only after implementation.
10. `Game/Content/Data/Battle/Initial/DT_InitialBattleMoves.uasset` and `DT_InitialBattleMovePresentations.uasset`: the only Unreal assets to write, through the bounded importer. Generated reports/backups may appear only in the existing `Game/Saved/AutomationReports` and Automation exports under `Game/Saved/Automation`; never hand-edit generated folders.

No write to existing exclusion, learnsets, species, abilities, items, conditions, scenarios, BattleEngine/executor, UI code/assets or user-owned visuals, earlier drafts/provenance, acceptance record, StartTown, or active session state. Preserve unrelated dirty and untracked work. No stage, commit, branch, reset, checkout, push, or PIE by Codex.

## Ordered future work and bounded validation

1. Recheck status and exact source hashes/counts/set membership after authorization. Preflight the pinned CSV/changelog/flags and all 14 page descriptions before editing. Stop on drift or ambiguous USUM behavior.
2. Append the 14 source rows, add provenance, validator/profile, and focused host tests. Run only the source validator and the two directly relevant Python test modules for source and import behavior. Reject wrong text, duplicate/extra row, retained-row changes, or a write to any other family.
3. Add the focused native test and exact inventory/coverage migrations. Use the normal linked Editor build and forced-Unity compilation because of the new translation unit. Do not expand into production runtime code to make a test pass without a revised approved draft.
4. Import only Moves and MovePresentations in one `dex_part2_always_hit_priority` transaction. Validation or transient failure must leave live tables untouched. A pre-save live-fill failure must restore in-memory snapshots. On save/post-save mismatch, preserve verified binary backups and failure manifest, save unrelated Editor work and stop Unreal before explicit `C10B_IMPORT_MODE=restore`; verify original binary hashes and fresh-load baseline. Never overwrite loaded `.uasset` binaries.
5. Inspect exported `index.json` counters and per-test states for new `PokemonSolarus.Battle.DexPart2.AlwaysHitPriority`, `PokemonSolarus.Battle.Runtime.DataSource.ProductionAssets` and `.ProductionCatalogEquivalence`, `PokemonSolarus.Battle.C10B.ImportAndCatalog.CatalogEquivalenceAndDeterminism`, `PokemonSolarus.Battle.C11A.Single.Baseline.ProductionCatalogAndCalculatorFixtures`, `PokemonSolarus.Battle.C04A.Order.CommandPrioritySpeedAndEvents`, and the existing Step 3 real opponent/immunity feedback filters. Re-run Batch 1 ordinary-damage, Batch 2 stat-stage, and Batch 3 major-status-secondary focused filters only because the shared production catalog grows; do not repeat Batch 3's historical acceptance work. Check fresh non-PIE DataTable loads at 126/74 and unchanged Ally Switch table. No whole Battle suite.

After implementation, the owner alone runs PIE: equip a learned Batch 4 move in the next-battle menu, confirm its name/description, start a Single Trainer Battle, and observe correct PP, move/damage or explicit block/immunity feedback before the next command. Specifically compare an always-hit move under an accuracy/evasion disadvantage, +2 Extreme Speed versus an ordinary +1 move, and -1 Vital Throw versus a normal-priority move; report species, move, target, action order, HP/PP, feedback, and pass/fail. A missing choice/text, wrong order, silent no-op, bypassed immunity/Protect, or feedback after the next command is failure. Codex never launches, controls, or inspects PIE.

## Stop and owner decision

Stop and revise for independent review if an exact selected move needs an unrepresented secondary rule, a pinned source changes, a retained row or exclusion would change, rollback cannot be proven, or the write set expands into BattleEngine, visual assets, or another data family. Batch 4 has **14 implementations and zero proposed new exclusions**. The other 290 undefined/unexcluded in-range IDs remain a later-batch or explicitly approved-exclusion decision. Independent approval of this draft is a planning gate only. The owner must separately authorize the exact write set, import, build, focused tests/Automation, and non-PIE inspection before implementation begins; PIE remains owner-only.
