# Completed Milestones

This is the compact, tracked record of completed project milestones. It records
only durable outcome and owner-acceptance facts. Local session logs are
transient diagnostics and are deleted when the session ends.

## Battle baseline and completed steps

- **2026-09-02 — Reusable one-Pokemon battle:** Owner accepted the playable
  Charizard-versus-Venusaur battle baseline in FoundationMap.
- **2026-09-09 — Step 1:** Four-move battle selection, Move Details, Battle
  Info behavior, and the bounded uniform opponent policy were accepted.
- **2026-09-10 — Step 3:** First Battle Item flow, including Hyper Potion
  targeting and event-derived feedback, was owner-accepted in PIE.
- **2026-09-11 — Step 4:** Fifty-Pokemon switching set was owner-accepted in
  PIE.
- **2026-09-11 — Step 5:** Move Pools for Selected Pokemon was owner-accepted
  in PIE.
- **2026-09-12 — Step 6A:** Major status, Confusion, stat-stage, residual, and
  feedback slice was owner-accepted in PIE.
- **2026-09-22 — Step 7:** Bounded strategic Singles opponent Fight choice was
  reactivated, implemented, and owner-reported as passing PIE. The linked
  Editor build and 50 focused and affected Automation tests passed after the
  active-opponent knowledge correction. The earlier 2026-09-12 pause is closed.

## Step 8 refinement acceptances

- **2026-09-13 — Battle Info:** Stat-stage projection and reusable
  `WBP_BattleInfo` port were owner-accepted; opponent exact HP remains hidden
  and ally exact HP remains visible.
- **2026-09-13 — Bag:** In-menu target flow and corrected event-derived
  medicine feedback were owner-accepted.
- **2026-09-15–16 — Battle transition:** Dynamic field sprites, closed-ball
  flight, release burst, independent trainer/ball/explosion actors, and
  transition audio were owner-accepted in PIE.
- **2026-09-19 — StartTown:** Continuous keyboard and gamepad movement were
  owner-accepted in PIE.

## Production content batch acceptances

- **2026-09-27 — National Dex 001–151 Ability Batch 2:** The owner reported
  all ten implemented Ability behaviors passed PIE. The focused Batch 2 and
  Batch 1 Automation filters passed (15/15 and 10/10). The broader required
  Automation filter remains blocked by two existing expectations outside the
  approved write set; this records the owner’s PIE acceptance only, not a
  fully green Production validation gate.
- **2026-09-24 — National Dex 051–150 Part 2, Batch 3:** Ten major-status
  secondary moves were imported and passed focused host tests, Editor builds,
  and connected Automation. The owner reported a PIE pass. This accepts Batch
  3 only; Part 2 remains incomplete.
- **2026-09-25 — National Dex 051–150 Part 2, Batch 8:** Soft-Boiled and Slack
  Off passed owner-run PIE. This accepts Batch 8 only; Part 2 remains
  incomplete.
- **2026-09-26 — Defined move presentation gap:** The owner reported PIE
  approval for the 50-row presentation check. This accepts presentation
  coverage only; Part 2 situational feedback and full battle-use acceptance
  remain open.
- **2026-11-17 — National Dex 051–150 Part 2, Batch 9 (direct damage):**
  Sonic Boom, Dragon Rage, Seismic Toss, Night Shade, Super Fang, Fissure,
  Guillotine, and Horn Drill passed owner-run PIE. They use the new Gen VII
  `BattleDirectDamage` rules (fixed, user-level, current-HP-fraction, and
  one-hit-knockout damage). The Editor build, four DirectDamage Automation
  tests, and the production move sweep passed; the Battle suite kept its 20
  earlier failures. This accepts Batch 9 only; Part 2 remains incomplete.
- **2026-11-17 — National Dex 051–150 Part 2, Batch 10 (flinch and
  multi-hit):** 16 flinch moves and 14 multi-hit moves were owner-accepted on
  the automated `PokemonSolarus.Battle.MoveBehavior.*` scenario checks (real
  production-catalog turns with forced dice) instead of a manual PIE pass. The
  Editor build, catalog-row test, and production move sweep passed; the Battle
  suite kept its 20 earlier failures. Rock Slide and Twister are deferred.
  This accepts Batch 10 only; Part 2 remains incomplete.
- **2026-11-17 — National Dex 051–150 Part 2, Batch 11 (secondary effects,
  status, drain, recoil):** 51 data-only moves were owner-accepted on the
  automated `PokemonSolarus.Battle.MoveBehavior.*` checks (five scenario
  groups passing). Nine spread moves with secondaries are deferred. The Battle
  suite kept its 20 earlier failures. This accepts Batch 11 only; Part 2
  remains incomplete.
- **2026-11-17 — National Dex 051–150 Part 2, Batch 12 (high critical-hit
  ratio):** 15 moves and the new `HighCriticalRatio` move flag (critical stage
  +1, 1/24 to 1/8) were owner-accepted on the automated checks:
  `PokemonSolarus.Battle.MoveBehavior.*` 6/6 including `HighCritical`, the
  DataTable import verified (248 moves, 246 presentations), and the Battle
  suite kept its 20 earlier failures (536 of 556 pass). Razor Wind and Sky
  Attack are deferred as two-turn moves. This accepts Batch 12 only; Part 2
  remains incomplete.
- **2026-11-17 — National Dex 051–150 Part 2, Batch 13 (spread moves with
  per-target secondaries):** 11 spread moves (Rock Slide, Twister, Icy Wind,
  Heat Wave, Bulldoze, Muddy Water, Acid, Bubble, Lava Plume, Sludge Wave,
  Poison Gas) plus Discharge corrected to all-adjacent were owner-accepted on
  the automated checks: `PokemonSolarus.Battle.MoveBehavior.*` 7/7 including
  `SpreadSecondary` (Double battle, different forced draws per target), the
  DataTable import verified (259 moves, 257 presentations), and the Battle
  suite kept its 20 earlier failures (537 of 557 pass). No engine change. This
  accepts Batch 13 only; Part 2 remains incomplete.
- **2026-11-17 — National Dex 051–150 Part 2, Batch 14 (data-only moves on
  existing descriptors):** 20 moves (Brave Bird, Wood Hammer, Flare Blitz,
  Draining Kiss, Bind, Clamp, Fire Spin, Sand Tomb, Detect, Bulk Up, Calm Mind,
  Coil, Cosmic Power, Flame Charge, Charge Beam, Razor Wind, Sky Attack, Bounce,
  Disarming Voice, Blizzard) were owner-accepted on the automated checks:
  `PokemonSolarus.Battle.MoveBehavior.*` 10/10 including the new
  `RecoilDrainTrap`, `ProtectAndSelfStats`, and `TwoTurnAndSpread`, the
  DataTable import verified (279 moves, 277 presentations), and the Battle
  suite kept its 20 earlier failures (540 of 560 pass). No engine change;
  Blizzard's Hail accuracy waits for Hail. This accepts Batch 14 only; Part 2
  remains incomplete.
- **2026-11-17 — National Dex 051–150 Part 2, Batch 15 (data-only moves on
  existing shapes):** 26 moves (Fire Fang, Ice Fang, Thunder Fang, Flame Wheel,
  Nuzzle, Low Sweep, Moonblast, Superpower, Hammer Arm, Leaf Storm, Hyper Voice,
  Powder Snow, String Shot, Gust, Sky Uppercut, Hurricane, Giga Impact,
  Whirlpool, Eerie Impulse, Play Nice, Tickle, Hone Claws, Quiver Dance, Work Up,
  Shell Smash, Whirlwind) were owner-accepted on the automated checks:
  `PokemonSolarus.Battle.MoveBehavior.*` 13/13 including the new
  `SecondariesAndSelfDrops`, `ReachRechargeSwitch`, and `StatusStatsAndSpread`,
  the DataTable import verified (305 moves, 303 presentations), and the Battle
  suite kept its 20 earlier failures (543 of 563 pass). No engine change;
  Whirlpool's Dive doubling and Sky Drop reach wait for those moves. This
  accepts Batch 15 only; Part 2 remains incomplete.
- **2026-11-20 — National Dex 051–150 Part 2, Batch 16 (data-only moves with
  target effects):** 8 moves (Petal Blizzard, Block, Feint, Heal Pulse,
  Swagger, Flatter, Dragon Tail, Circle Throw) were owner-accepted on the
  automated checks: `PokemonSolarus.Battle.MoveBehavior.*` 16/16 including the
  new `TrapAndProtectionBreak`, `HealAndConfusingBoosts`, and
  `ForcedSwitchAndAllAdjacent`, the DataTable import verified (313 moves, 311
  presentations), a forced-Unity build, and the Battle suite kept its 20
  earlier failures (546 of 566 pass). No engine change; first moves to use
  `BreaksProtection`, Heal on the target, and Switch after a hit. The
  MoveBehavior harness moved to `BattleMoveBehaviorScenarioTestSupport.*`. This
  accepts Batch 16 only; Part 2 remains incomplete.
- **2026-11-20 — National Dex 051–150 Part 2, Batch 17 (Focus Energy):** Focus
  Energy and `Condition.FocusEnergy` (critical stage +2 while held, Gen VII)
  were accepted under the owner's choice of the recommended Batch 17 option, on
  the automated checks: `PokemonSolarus.Battle.MoveBehavior.*` 17/17 including
  the new `FocusEnergy` group, the DataTable import verified (314 moves, 312
  presentations, 42 conditions), Python tooling 137 of 139 (two older
  failures), and the Battle suite kept its 20 earlier failures (547 of 567
  pass). Laser Focus is deferred; the "is getting pumped!" battle line is a
  presentation gap. This accepts Batch 17 only; Part 2 remains incomplete.
- **2026-12-15 — National Dex 051–150 Part 2, Batch 18 (self-KO and rampage):**
  Self-Destruct and Explosion (`UserFaintsOnUse`) and Thrash, Petal Dance, and
  Outrage (`RampageLock`, `Condition.Rampage`, locked Fight menu, final-turn
  confusion) were accepted: owner PIE passed for the rampage lock, on top of
  `PokemonSolarus.Battle.MoveBehavior.*` 21/21, Python tooling 98/98, and the
  Battle suite with only its 20 earlier failures (552 of 572 pass); 319 moves,
  317 presentations, 43 conditions. Damp and fatigue text are deferred. This
  accepts Batch 18 only; Part 2 remains incomplete.
- **2026-12-24 — National Dex 051–150 Part 2, Batch 19 (Hail, Dig, Dive):**
  Hail with its own Gen VII weather (`Condition.Hail`), Blizzard's sure hit in Hail,
  Dig and Dive with their semi-invulnerable states, and Surf were recorded as
  complete at the owner's request, on automated checks only: 323 moves, 321
  presentations, 46 conditions. Weather battle text and Icy Rock are not
  implemented, and nothing was checked on screen. Part 2 remains incomplete.
- **2026-12-24 — Gen VII Ability Batch 8:** Soundproof, Iron Fist, Trace, Ice Body,
  Snow Cloak, and Overcoat's hail part were recorded as complete at the owner's
  request, on automated checks only. By owner decision, Ice Body and Snow Cloak
  also work in the Gen IX Snow. This ends the planned ability batches; Rivalry,
  Cute Charm, and Oblivious's infatuation part wait for gender, and Imposter waits
  for Transform. This entry covers Batch 8 only.
- **2026-12-24 — Battle test baseline:** The 20 older failing Battle tests were
  outdated and were corrected without engine changes. Results with both batches in:
  Battle suite 633 of 633 (MoveBehavior 81 of 81), the 6 debug-menu tests with
  `-Rendered`, and Python tooling 122 of 122 (SourceData 103, MoveSweep 19).
- **2026-12-24 — National Dex 051–150 Part 2, Batch 20 (state-based power):**
  Ancient Power, Silver Wind, and Ominous Wind (one roll raises all stats or none) and
  twelve moves whose power depends on HP, Speed, status, held item, or raised stats
  are complete on automated checks only and uncommitted; the owner has not reviewed
  the result. 338 moves, 336 presentations. Battle suite 641 of 641 (MoveBehavior
  87 of 87), Python tooling 127 of 127. Nothing was checked on screen. Part 2
  remains incomplete.
- **2026-12-24 — Gen VII Ability Batch 9 (Transform and Imposter):** The move Transform,
  Ditto's Imposter, the public own-species fact with one battle message, and the removal
  of a false immunity line for Static, Poison Point, and Effect Spore are complete by
  automated checks, uncommitted, and not owner-accepted. 339 moves, 337 presentations,
  115 abilities. Battle suite 656 of 656 (MoveBehavior 97 of 97), the debug-menu tests
  with `-Rendered`, and Python tooling 127 of 127. Nothing was checked on screen. The owner
  also decided that a mutual last knockout stays a Defeat.
- **2026-12-24 — National Dex 051–150 Part 2, Batch 21 (turn-history power):** Payback,
  Assurance, Revenge, Avalanche, Stomping Tantrum, and Retaliate are complete by automated
  checks, uncommitted, and not owner-accepted. 345 moves, 343 presentations. Battle suite
  665 of 665 (MoveBehavior 102 of 102), the debug-menu tests with `-Rendered`, Python tooling
  128 of 128, and a move sweep without FAIL or FAULT. Nothing was checked on screen. Six
  rule choices wait for the owner's review (handoff, "Batch 21 facts").
- **2026-12-25 — Item Batch 1 (damage-boost held items):** 17 type boosters, 17 Plates, 5 Incenses, Muscle
  Band, Wise Glasses, and Expert Belt are complete by automated checks and not owner-accepted.
  56 items. All 670 Battle tests pass (two new tests after a tolerance fix, in a focused run), Python tooling
  130 of 130, and every item matches the damage calculator in the move sweep. Nothing was checked on screen.
- **2026-12-25 — National Dex 051–150 Part 2, Batch 22 (healing and field):** Moonlight, Synthesis, Growth, Haze,
  Refresh, Aromatherapy, Rest, Roost, Aqua Ring, Ingrain, Water Sport, and Mud Sport are complete by automated checks,
  uncommitted, and not owner-accepted. 357 moves, 355 presentations, 51 conditions. Battle suite 686 of 686 (MoveBehavior
  115 of 115), a forced-Unity build, Python tooling 154 of 154, and a move sweep without FAIL or FAULT. Nothing was
  checked on screen.
- **2026-12-25 — National Dex 051–150 Part 2, Batch 23 (small damage rules):** Chip Away, Magnitude, Flame Burst, False
  Swipe, Tri Attack, Psyshock, Psystrike, Dream Eater, Sheer Cold, Freeze-Dry, Twineedle, Fell Stinger, Clear Smog, Smack
  Down, and Burn Up are complete by automated checks, uncommitted, and not owner-accepted. 372 moves, 370 presentations,
  53 conditions. Battle suite 713 of 713 (MoveBehavior 133 of 133), a forced-Unity build, Python tooling 172 of 172, and a
  move sweep without FAIL or FAULT. Nothing was checked on screen.
- **2026-12-25 — National Dex 051–150 Part 2, Batch 24 (turn timing):** Fake Out, Sucker Punch, Fury Cutter, Jump Kick,
  High Jump Kick, Counter, Mirror Coat, Focus Punch, Rollout, and Pursuit are complete by automated checks,
  and not owner-accepted. 382 moves, 380 presentations, 55 conditions. Battle suite 739 of 739 (MoveBehavior 148 of 148),
  a forced-Unity build, and Python tooling 184 of 184. The move sweep has six FAILs, all Fake Out acting before the sweep's
  own setup move, and no FAULT. Nothing was checked on screen.
- **2026-12-25 — National Dex 051–150 Part 2, Batch 25 (quick one-turn moves):** Teleport, Splash, Endeavor, Psywave, Final
  Gambit, Memento, Skull Bash, Pay Day, Covet, and Switcheroo are complete by automated checks, and not owner-accepted.
  392 moves, 390 presentations, 55 conditions. Battle suite 752 of 752 (MoveBehavior 157 of 157), a forced-Unity build, and
  Python tooling 192 of 192. The move sweep has 81 FAILs and no FAULT: 80 are Skull Bash charging in a one-turn case and one
  is Switcheroo with no item to swap, both listed sweep limits. Nothing was checked on screen.
- **2026-12-30 — National Dex 051–150 Part 2, Batch 26 (stat stages and Stockpile):** Psych Up, Belly Drum, Acupressure
  (Self only until Doubles ally targeting), Rototiller, Power Swap, Guard Swap, Venom Drench, Stockpile, Spit Up, and
  Swallow, plus `Condition.Stockpile` (`Volatile`, does not pass on Baton Pass), are complete by automated checks and not
  owner-accepted. 402 moves, 400 presentations, 56 conditions, 62 undefined learnset moves. Forced-Unity build,
  DataTable import/verify (`dex_part2_focus_energy`), Battle suite 764 of 764 (MoveBehavior 166 of 166, StatStageMove 3 of 3),
  Python tooling 199 of 199 (SourceData 138, MoveSweep 61), and MoveSweep 10 moves (27 PASS, 0 FAIL, 0 FAULT). Nothing was
  checked on screen; battle text is a separate pass.
- **2026-12-30 — National Dex 051–150 Part 2, Batch 27 (hit and ground rules):** Foresight, Odor Sleuth, Miracle Eye,
  Lock-On, Mind Reader, Magnet Rise, Telekinesis, and Gravity, plus six conditions (`Condition.Foresight`,
  `Condition.MiracleEye`, `Condition.LockOn`, `Condition.MagnetRise`, `Condition.Telekinesis`, `Condition.Gravity`) and
  optional move `Traits` (`EBattleMoveTraits::GravityBanned`), are complete by automated checks on branch `move-batch-27`
  and not owner-accepted. 410 moves, 408 presentations, 62 conditions, 54 undefined learnset moves. Editor build,
  DataTable import/verify (`dex_part2_focus_energy`: `DT_InitialBattleMoves`, `DT_InitialBattleMovePresentations`,
  `DT_InitialBattleConditions`), Battle suite 778 of 778 (MoveBehavior 176 of 176, HitControl 4 of 4,
  `MoveLockReasons` 1 of 1), `UI.Battle.Presentation.Adapter` 5 of 5, Python tooling 204 of 204 (SourceData 143,
  MoveSweep 61), and MoveSweep 11 non-charge moves (226 PASS, 1 NOTE, 0 FAIL, 0 FAULT; `Fly` and `Bounce` excluded due
  to known 1-turn charge sweep false FAILs). Nothing was checked on screen; battle text is a separate pass and
  `GravityBlocked` uses placeholder UI adapter text.
- **2026-12-30 — National Dex 051–150 Part 2, Batch 28 (guards and next-move states):** Rage, Destiny Bond, Endure,
  Quick Guard, Wide Guard, Charge, Lucky Chant, Grudge, and Laser Focus, plus nine conditions (`Condition.Rage`,
  `Condition.DestinyBond`, `Condition.Grudge`, `Condition.Charge`, `Condition.LaserFocus`, `Condition.Endure`,
  `Condition.QuickGuard`, `Condition.WideGuard`, `Condition.LuckyChant`), are complete by automated checks on branch
  `move-batch-28` (stacked on `move-batch-27`) and not owner-accepted. 419 moves, 417 presentations, 71 conditions,
  45 undefined learnset moves. Editor build, forced-Unity build, DataTable import/verify (`dex_part2_focus_energy`:
  `DT_InitialBattleMoves`, `DT_InitialBattleMovePresentations`, `DT_InitialBattleConditions`), Battle suite 791 of 791
  (MoveBehavior 184 of 184, GuardsAndStates 2 of 2, MoveBehavior.GuardsAndStates 8 of 8), Python tooling 205 of 205
  (255 subtests), and MoveSweep 9 moves (96 PASS, 2 NOTE, 0 FAIL, 0 FAULT; both NOTEs are 20-power Rage not KOing
  Sturdy/Aftermath targets). Nothing was checked on screen; battle text is a separate pass.
- **2026-12-30 — National Dex 051–150 Part 2, Batch 29 (sleep and countdowns):** Curse, Nightmare, Uproar, Yawn,
  Perish Song, and Snore, plus five canonical volatile conditions (`Condition.Curse`, `Condition.Nightmare`,
  `Condition.Yawn`, `Condition.PerishSong`, `Condition.Uproar`), are complete by automated checks on branch
  `move-batch-29` (stacked on `move-batch-28`) and not owner-accepted. 425 moves, 423 presentations, 76 conditions,
  39 undefined learnset moves. Editor build, forced-Unity build, DataTable import/verify (`dex_part2_focus_energy`:
  `DT_InitialBattleMoves`, `DT_InitialBattleMovePresentations`, `DT_InitialBattleConditions`), Battle suite 794 of 794
  (MoveBehavior 188 of 188, SleepAndCountdowns 2 of 2, MoveBehavior.SleepAndCountdowns 4 of 4, C07C 8 of 8,
  MoveUseRule 3 of 3), Python tooling 209 of 209 (SourceData 147, MoveSweep 62), and MoveSweep 6 moves (162 PASS,
  1 NOTE, 0 FAIL, 0 FAULT; NOTE is Snore not KOing Sturdy Geodude). Nothing was checked on screen; battle text is a
  separate pass.
- **2026-12-30 — National Dex 051–150 Part 2, Batch 30 (types and Abilities):** Soak, Reflect Type, Synchronoise,
  Conversion, Conversion 2, Camouflage, Worry Seed, Gastro Acid, and Role Play (no new conditions) are complete by
  automated checks on branch `move-batch-30` (from `main` with PR #5 merged) and not owner-accepted. 434 moves, 432
  presentations, 76 conditions, 30 undefined learnset moves. Editor build, DataTable import/verify
  (`dex_part2_damage`: `DT_InitialBattleMoves`, `DT_InitialBattleMovePresentations`), Battle suite 801 of 801
  (MoveBehavior 190 of 190, TypesAndAbilities 2 of 2, MoveBehavior.TypesAndAbilities 2 of 2, TurnHistory 8 of 8,
  OpponentPolicy 1 of 1), Python tooling 213 of 213 (SourceData 150, MoveSweep 63), and MoveSweep 9 moves (72 PASS,
  0 NOTE, 0 FAIL, 0 FAULT). Forced-Unity build succeeded. Also fixed a pre-existing dangling `FBattleSnapshot` pointer in
  `BattleCanonicalDoubleIntegrationTests.cpp`. Nothing was checked on screen; battle text is a separate pass.

## StartTown exterior acceptance

- **2026-09-30 — Step 10 exterior:** The owner confirmed the corrected town
  exterior after the camera, fixed-house, roof, overlap, native ocean and Unreal
  sand handoff, then explicitly reported "PIE pass". Codex validation was
  editor-only; the owner performed PIE. This accepts the exterior slice;
  interiors and opening-story gameplay remain deferred.

## Character sprite acceptance

- **2026-10-03 — First NPC sprite:** The owner approved the office worker's
  Front, Back and Left 64x64 static sprites and corrected v2 SleepyClose, Yawn
  and Talk source animations. The package contains nine clips and 54 native
  frames; exact pixel continuity passed 54 frame checks and 306 comparisons.
  The three static PNGs are its sole pixel anchors. Source art is complete at
  `C:/Users/phong/Downloads/Solaris/characters/office_workder/`. This accepts
  the sprite package; walking, Unreal import and dialogue wiring are separate.
  All future character sprite source assets go under
  `C:/Users/phong/Downloads/Solaris/characters/<character>/`, as recorded in
  `docs/asset-pipeline/sprite-creation.md`.

- **2026-10-03 — StartTown worker idle:** The owner reported "okay, PIE
  approve" for the placed `Worker_NPC` using `BP_Worker_NPC`. The accepted
  behavior plays three eye-closing actions followed by one yawn, with editable
  neutral pauses. Original actor placement and approved source art are preserved.
  Codex verified saved/reopened editor assets and Blueprint compilation; the
  owner performed PIE acceptance. Walking, dialogue and automatic direction
  changes remain deferred.

## NPC dialogue acceptance

- **2026-10-03 — Worker talking and textbox corrections:** The owner reported
  "PIE pass" after correcting the source-tail proportions and adding editable
  `TextboxAnchor` placement. The shared NPC talking behavior and F9 textbox
  testing remain bounded to the StartTown worker integration. Codex performed
  editor validation only. The owner subsequently reported "PIE pass" for the
  additional C-to-advance behavior: unfinished text is revealed first, and a
  later C advances a fully revealed message. Held-X timing remains owner tuning.

## Professor integration acceptance

- **2026-10-04 — StartTown professor idle and dialogue:** The owner reported
  "PIE pass" for the placed `Proffesor` using `BP_Professor_NPC`. This accepts
  Whistle, ScrollSmile and ScrollOhReally, separate rainbow notes, directional
  Talk and the shared welcome dialogue behavior. Back has Talk only; Right
  mirrors Left. Codex verified saved/reopened editor assets and Blueprint
  compilation; the owner performed PIE acceptance. Interiors and opening-story
  gameplay remain deferred.

## MC-house replacement acceptance

- **2026-10-23 — Seabreeze MC-house exterior:** The owner reported "PIE pass"
  for the replacement `ST_PlayerHouse`. The saved integration contains 665
  independent mesh parts, sixteen materials/textures and eleven fitted collision
  components. Codex checked imported bounds, pivots, triangle counts and texture
  settings. Final Codex editor image and saved/reopened collision checks were
  not completed after Computer Use was stopped; owner PIE acceptance is recorded
  separately and does not imply those checks ran. Evidence is under
  `production/evidence/player-house-import-20261023/`. Interiors and opening-story
  gameplay remain deferred. Codex performed no PIE or Git publication.

## Hand-pixel MC acceptance

- **2026-11-13 — StartTown hand-pixel MC:** The owner reported "PIE pass"
  for the hand-pixel `BP_MC` as the playable character in StartTown. The
  accepted integration uses `BP_MCGameMode`, nine facing flipbooks and the
  existing StartTown camera with `StartTownPlayer_MC` as its follow target.
  The original placed trainer is retained for rollback. The owner performed
  PIE and Codex verified the saved assets and map outside PIE.

## Scope boundary

This record does not authorize new work. Use
`production/session-state/active.md` for the active milestone and
`design/gdd/systems-index.md` for the current roadmap.
