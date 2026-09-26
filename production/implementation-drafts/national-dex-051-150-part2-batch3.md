# National Dex 051–150 Part 2 — Batch 3 implementation draft

**Mode:** Production. **Status:** Draft for independent review; no Batch 3 implementation authorized.

## Objective and authority

Make exactly ten USUM level-up/evolution moves battle-usable in Single Battle: Fire Punch, Ice Punch, Thunder Punch, Poison Sting, Thunder Shock, Thunderbolt, Sludge, Fire Blast, Poison Jab, and Gunk Shot. Each is ordinary single-target damage followed by one chance to inflict an existing major status. Use the current Damage and ApplyCondition descriptors, catalog, BattleEngine, event-derived feedback, and source-to-DataTable import path. Do not add a new engine mechanic, ability effect, UI style, art, TM/egg/tutor/transfer acquisition, leveling/evolution service, or other move.

The owner selected separate Part 2 batch approvals and Project Pokémon USUM move descriptions for new presentation rows in the Batch 1 scope ledger. The live project state remains StartTown PLAYABLE; this separately requested Production planning task does not change it. Batch 2 currently has dirty implementation files and has not been established as accepted. **No Batch 3 implementation or import may start until Batch 2 is separately completed and its source, imported assets, focused Automation evidence, and owner acceptance state are checked.** This draft assumes the post-Batch-2 102-definition/50-presentation/one-exclusion source shape. A different final Batch 2 shape makes the counts and write set below stale; revise and independently review before implementation.

Read, in order, AGENTS.md, production/session-state/active.md, index.md, docs/engineering/code-file-organization.md, design/gdd/systems-index.md, the Batch 1 scope ledger, the Batch 2 draft and its final evidence, Game/SourceData/Battle/README.md, the directly affected source/test files, and the pinned-source manifests. These are routing and behavior boundaries, not authority to redo either earlier batch.

## Live baseline and exact accounting

The current Part 1 range manifest identifies exactly 100 Species IDs. Their level-up plus evolution learnsets reference 403 distinct Move IDs. The current 102 definitions cover 88 of those IDs, leaving 315 in-range undefined; all 153 learnsets have 361 undefined IDs. The ten IDs in this draft are in that 315 and are absent from the 102 definitions and 50 presentations. If Batch 2 is finalized exactly as drafted, Batch 3 yields **112 definitions, 60 presentations, 305 undefined in-range, 351 undefined overall**. The one separately approved Ally Switch Single Battle exclusion remains one excluded, undefined ID within those gap counts; 304 other in-range IDs remain. Catalog coverage count moves from 413 to 423. Recompute every set and count from the final live JSON before any edit; fail closed on a difference. Do not call Part 2 complete.

The present source bundle has 153 species, 153 move learnsets, 2,380 level-up facts, 40 evolution facts, 79 ability identities, 102 executable moves, 50 presentations, and one explicit exclusion. The accepted Batch 2 source SHA-256 values currently pinned in battle_source_validation.py are Moves FC72297B62D332D164D962A8DC2DFA91D6CD1123AA3DC7952F9CDCFC8EF31B4C, Presentations CEC92841C4785121984D26722CED1BD3AFDD332F6B2974BD04D4F523221D8D3F, and Exclusions 9EBC6B723307F8F5D4AE02F389B905E5518C024E376E3170371CF2B584C0A162. Use those only as preflight expectations after Batch 2 finalizes; never force the checkout to match them.

## Exact move facts and behavior

Every new row has bAlwaysHits=false, bUsesPP=true, bAllowsPPBoosts=true, Priority=0, TargetClass=SelectedOpponent, Flags including BlockedByProtect, and two ordered effects: Damage at order 0 (chance 1/1), then ApplyCondition at order 1 targeting ResolvedTarget. ApplyCondition has the tabled probability with denominator 100. Both effects have all unused condition/item/stat/count/duration/layer/operation fields at the established neutral values; the status effect alone carries its tabled ConditionId. The only extra runtime flag is MakesContact for the four moves marked Contact. Use the exact source schema and retained Flamethrower, Ice Beam, and Poison Powder rows as examples. Do not encode punch or projectile ability interactions or create a move-name branch.

| MoveId suffix | Type | Category | Power | PP | Accuracy | ConditionId | Chance | Contact |
|---|---|---|---:|---:|---:|---|---:|---|
| FirePunch | Fire | Physical | 75 | 15 | 100 | Condition.Burn | 10/100 | yes |
| IcePunch | Ice | Physical | 75 | 15 | 100 | Condition.Freeze | 10/100 | yes |
| ThunderPunch | Electric | Physical | 75 | 15 | 100 | Condition.Paralysis | 10/100 | yes |
| PoisonSting | Poison | Physical | 15 | 35 | 100 | Condition.Poison | 30/100 | no |
| ThunderShock | Electric | Special | 40 | 30 | 100 | Condition.Paralysis | 10/100 | no |
| Thunderbolt | Electric | Special | 90 | 15 | 100 | Condition.Paralysis | 10/100 | no |
| Sludge | Poison | Special | 65 | 20 | 100 | Condition.Poison | 30/100 | no |
| FireBlast | Fire | Special | 110 | 5 | 85 | Condition.Burn | 10/100 | no |
| PoisonJab | Poison | Physical | 80 | 20 | 100 | Condition.Poison | 30/100 | yes |
| GunkShot | Poison | Physical | 120 | 5 | 80 | Condition.Poison | 30/100 | no |

Pinned numeric source: PokeAPI pokeapi commit 575291cdb197a7e3a320297be276c9de4ef8401a, under data/v2/csv/. SHA-256: moves.csv 8aafd37bf78f19471495c05b201545180f50f0a08a2a2a844d69f9837dd39ac9; move_changelog.csv 86c1511f6a0e29dcc5a885c5b8f125ffd502afbec9f69c7f2b85a3e0e8b001f8; move_flags.csv 1ebc43dfcbc635afcf4d34913158dbfd4cccbca0a496055c4a03e7ee5b9bc4d4; move_flag_map.csv 399cf005933418f406b94729903bd1528e9088bddc3bc1966be6c442a625da1b; types.csv 37f039c8d722f47d51ba1c5c5ecf9b7007235b1a9a1af2827645c777b70307c8. URL form: https://raw.githubusercontent.com/PokeAPI/pokeapi/575291cdb197a7e3a320297be276c9de4ef8401a/data/v2/csv/<file>.csv. Confirm USUM version-group history: older Poison Sting chance 20, Fire Blast chance 30/power 120, Thunderbolt power 95, and Gunk Shot accuracy 70 do not override the current values above. Project Pokémon's numeric Accuracy field is not the numeric authority when it conflicts with the pinned CSV.

Presentation authority is the Description dd paired with its Description dt on each exact Project Pokémon USUM page. DisplayName is the page move name. Trim only leading/trailing Unicode whitespace; preserve interior CRLF, spacing, punctuation, Unicode and any replacement characters; encode UTF-8 without BOM and verify SHA-256 before authoring. Each page URL is https://projectpokemon.org/home/pokedex/moves/usum/<slug>/.

| MoveId suffix | Page slug | Description SHA-256 |
|---|---|---|
| FirePunch | fire-punch-r18272 | e6df996781822e97eca8119df58af21570c1278087eb774dcd869f441a9ffa52 |
| IcePunch | ice-punch-r18273 | 99337c6f1a836a931fd211b62b5270642441deaa190bbefdc76fadd363c18a8d |
| ThunderPunch | thunder-punch-r18274 | 7fa1240fcb51a5ed862d62d48c754fac68cbc0069bf4fc7dc3dc6ef8bab7a310 |
| PoisonSting | poison-sting-r18305 | 0d75a8064e90774815af1ba1bf475a51d70b4cc81a1c7aa70037358241296273 |
| ThunderShock | thunder-shock-r18349 | 0f6828aa6c289e7873873d1754c125976d5f2092f5e872f7fb04298cc22d743c |
| Thunderbolt | thunderbolt-r18350 | 93b0a7ed2da4bfcc8bbc5d2fe39b40f6a18c8218edda87948bab1eb3c4f25055 |
| Sludge | sludge-r18389 | 00479f8c2de261f97fb24229bd4e62ebe46b4f373dd6c7735b6856f0d5134e19 |
| FireBlast | fire-blast-r18391 | 4979afbf1d187ece92671e63bcd5c187b1a5522a9003580c9a3f04858a08d687 |
| PoisonJab | poison-jab-r18663 | bba093073f0c07847c8beb9dbd26758dd9b7b79b8b0abf1297fbd5ea8652375a |
| GunkShot | gunk-shot-r18706 | 7f52e4aaafd82a58c2c441b37f749826622cbc26597655f8e96d818e73eb097c |

If a pinned CSV hash, page name, description, or hash differs, stop before writing source or assets and revise the source pin. No external media is imported.

## Preserved runtime contract

The BattleEngine alone owns legal target and PP checks, hit and secondary-effect RNG, damage and major-status denial, transactional commit, ordered events, snapshot/replay, and action completion. For a successful damaging hit, resolve Damage before the status chance. A miss, immunity, Protect, Substitute, status immunity, an already occupied major-status slot, target faint, or failed secondary roll must never manufacture a status change. Retain committed damage/PP where the existing engine rules require it. Reject invalid content or stale selection through existing catalog and decision diagnostics without mutating battle state. Do not weaken the separate Ally Switch exclusion, including direct-arm rejection and visible reason. The debug selector should offer a newly executable move only when its cooked definition and presentation both exist.

Existing event-derived move, damage, status, HP, faint, and effectiveness feedback must complete before the next command request. The UI does not calculate the status chance or battle outcome. No public/reflected Battle contract, RNG owner, replay format, event type, serialized state, ability behavior, or visual asset changes.

## Exact write set and file responsibility

1. Game/SourceData/Battle/Initial/moves.json and move_presentations.json: append only ten exact definitions and ten exact source-text rows, preserving each retained 102/50 row and ordering. No learnset or exclusion edit.
2. Game/SourceData/Battle/dex_051_150_part2_batch3_provenance.json (new): audit-only pinned CSV/page hashes, ten facts and URLs, final source-family hashes, 112/60/305/351 counts, and retained baseline hashes. It is not a runtime authority.
3. Game/SourceData/Battle/battle_source_validation.py: add one focused exact-facts and description-hash map/check for Batch 3; update only the 112/60 expected counts and Moves/Presentations accepted source hashes; extend the presentation-ID union; register a two-family dex_part2_major_status_secondary import allowlist. Keep prior pins and the one-row Ally Switch exclusion check intact. This existing >1,000-line validator remains the cohesive source-bundle owner; no unrelated split.
4. Game/SourceData/Battle/import_initial_battle_data.py: expose only the new two-family profile. Reuse existing transient conversion, preflight, verified backups, one save, post-save equality, and explicit post-exit binary restore. Do not change the established new-table protocol or default/canonical profile.
5. Game/SourceData/Battle/tests/test_battle_source_validation.py and test_import_initial_battle_data.py: exact source facts, count/gap, hash, disjointness, and two-family profile tests; wrong effect order, status, chance, contact, accuracy, description, extra row, and wrong-family rejection. Exercise the existing validation/transient/live-fill/save/post-save failure contract for this two-table profile. Update only inventory expectations that genuinely consume 102/50.
6. Game/Source/PokemonSolarus/Private/Tests/BattleDexPart2MajorStatusSecondaryTests.cpp (new): one data-driven family for all ten exact descriptors and actual single-battle behavior. Keep helpers file-local under a unique named private namespace. Prove damage and PP, deterministic success/failure of the secondary chance, miss for Fire Blast/Gunk Shot, Protect, Substitute, type/status denial, target faint, pre-existing status, event order, snapshot/replay twins, and readable feedback before next request. Include a denial case that proves damage/PP stay committed while status does not change.
7. Game/Source/PokemonSolarus/Private/Tests/BattleRuntimeDataSourceTests.cpp and BattleCanonicalContentTests.cpp: migrate exact 102-to-112 move inventory assertions and assert the ten imported definitions/presentations remain catalog-equivalent.
8. Game/Source/PokemonSolarus/Private/Tests/BattleCanonicalIntegrationTestSupport.cpp and BattleCanonicalSingleEffectsIntegrationTests.cpp: extend exact move-ID and coverage lists to 112 moves/423 definitions, retain the deterministic sweep and older assertions. The sweep's MoveUsed/accepted-or-blocked check alone does not prove secondary status; the new focused family does. The >1,000-line support file remains a single test-fixture and coverage owner; no unrelated split.
9. Game/SourceData/Battle/README.md: record Batch 3 facts, pins, profile, remaining gap and completion boundary.
10. Game/Content/Data/Battle/Initial/DT_InitialBattleMoves.uasset and DT_InitialBattleMovePresentations.uasset: the only imported assets, written through the bounded importer. Generated evidence may appear only in the existing importer backup/report location under Game/Saved/AutomationReports and exported Automation location under Game/Saved/Automation.

Do not write Batch 1 or Batch 2 drafts; prior provenance; species, display names, learnsets, exclusions, abilities, items, conditions, type chart, roster, scenarios, BattleEngine/executor, debug menu or WBP, art, StartTown, active session state, or any other DataTable. Preserve all unrelated dirty and untracked work. No staging, commit, branch, reset, checkout, push, or PIE by Codex.

## Ordered implementation and failure contract

1. After separate Batch 2 completion, recheck Git status, the final 102/50/1 source and imported row shapes, exact retained JSON hashes, all 100 in-range species, 403 referenced IDs, 315/361 gaps, ten absent/present-in-learnsets IDs, and the source pins. Stop on any unexpected delta or an unfinished Batch 2 validation. Preflight the two-table importer and existing rollback evidence root.
2. Append only the ten source rows, add provenance and validator/profile/tests, then run the source validator and focused host tests before Unreal import. Confirm all retained rows and the exclusion are unchanged, descriptions match their pins, and 112/60/305/351 counts hold.
3. Add focused native test and exact inventory/coverage migrations. Build the Editor target normally and with forced-Unity compilation because a new translation unit is introduced. No engine/UI production code edit is proposed.
4. Import the two tables in one dex_part2_major_status_secondary transaction. Validation or transient failure changes no live table. Before-save live-fill failure restores in-memory table snapshots and saves nothing. On save or post-save equality failure, report SaveFailure and preserve the baseline manifest and binary backups; save unrelated open work and stop Unreal before using the explicit C10B_IMPORT_MODE=restore. Verify original binary hashes and fresh-load the baseline tables after restore. Never overwrite loaded .uasset binaries while Unreal is running and never claim a failed import completed.
5. Run the focused and connected Automation filters below, inspect exported index.json counters and every per-test state, then fresh-load the two imported DataTables and inspect row equality and authored descriptions without PIE. If a connected test fails, fix only inside this write set or revise/reauthorize any required expansion.

## Validation and owner handoff

- Host: source validator and both focused Python test modules. Prove exact ten rows, retained 102/50 row equality, retained one exclusion, 112/60/305/351 counts, unchanged 153 learnsets, wrong-row/hash/profile rejection, and pre-save/post-save rollback behavior. A simulated save/post-save failure must preserve backups until the editor has stopped; explicit restore proves original binary hashes.
- Build: normal and forced-Unity Editor compilation. If Editor holds the linked DLL, compile with -NoLink and report the linked build outstanding. Save open work before any Editor shutdown.
- Automation: new PokemonSolarus.Battle.DexPart2.MajorStatusSecondary; PokemonSolarus.Battle.Runtime.DataSource.ProductionAssets and .ProductionCatalogEquivalence; PokemonSolarus.Battle.C10B.ImportAndCatalog.CatalogEquivalenceAndDeterminism; PokemonSolarus.Battle.C11A.Single.Baseline.ProductionCatalogAndCalculatorFixtures; PokemonSolarus.Battle.C11A.Single.Status.AllMajorVolatileAndCrossInteractions; PokemonSolarus.Battle.Step3.RuntimeFlow.RealOpponentFeedbackBeforeNextRequest and .RealImmunityFeedbackBeforeNextRequest. Re-run the Batch 1 ordinary-damage and Batch 2 stat-stage focused filters because their shared production catalog grows. Check exported index.json, not process exit alone. No broad Battle suite.
- Fresh non-PIE check: only the two named DataTables changed, 112/60 rows load with the exact reflected types and presentation text, one Ally Switch exclusion still loads, and the debug selector offers only executable/presented moves. Native tests and Editor preview do not prove live UI presentation.
- Owner-only PIE after implementation: use Hitmonchan with Fire Punch/Ice Punch/Thunder Punch; Pikachu or Electabuzz with Thunder Shock/Thunderbolt; Grimer or Muk with Sludge/Gunk Shot; Magmar with Fire Punch/Fire Blast; and a species with Poison Jab such as Tentacool. Select an opponent that can receive each status and observe damage, PP, event-derived feedback and Battle Info. For Fire Blast/Gunk Shot also observe a miss; for status chance, repeat until both proc and no-proc are seen without treating a bounded number of attempts as a deterministic proof. Report species/move/target, HP and PP before/after, status, displayed text, and pass/fail. Failure is a missing eligible move, wrong damage/PP/status, status on miss/immune/blocked/fainted target, wrong order or missing feedback, or an unaffected earlier move/exclusion changing. Codex neither starts nor inspects PIE.

## Stop and approval gate

Stop if Batch 2 is not finalized, any selected move needs a currently unrepresented USUM effect, the current descriptor cannot preserve damage-then-status and denial semantics, an earlier row/exclusion changes, a source pin differs, rollback is unsafe, or the write set must expand into engine, UI, ability, or owner visual assets. Revise and independently review the draft before implementation. Independent review is a planning gate only; the owner must separately authorize the exact Batch 3 write set and validation before any implementation.
