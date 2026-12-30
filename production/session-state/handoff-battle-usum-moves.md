# Handoff: Battle engine toward USUM — move and ability batches

**Written:** 2026-11-17, updated 2026-12-30 (Ability Batches 1-9 and Move Batches 19-26 complete and committed). Read this, `active.md`,
and the memory notes, then continue from **Next**.

## Owner decisions (settled; do not reopen)

- Goal: a battle engine complete up to USUM **content**. Skip Mega Evolution,
  Z-Moves, Primal Reversion, and Ultra Burst.
- Mechanics that already exist keep their Gen IX rules. Everything newly added
  follows Gen VII (USUM) rules.
- Hail is wanted: Gen VII Hail becomes its own weather with chip damage; the
  existing Gen IX Snow stays untouched (confirmed 2026-12-16). Ice Body and Snow Cloak
  work in both (2026-12-24).
- Abilities (2026-12-16): every Gen VII ability of the 153 frozen species, hidden
  ones included (appended to the species' `AbilityIds`, no schema change); a batch
  also fixes the species rows of the abilities it implements. Gender is deferred
  (Rivalry, Cute Charm stay NEUTRAL). Ability Batches 1-9 are complete.
  A Gen VII rule that collides with an existing Gen IX one is the owner's call.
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
| 19a | Hail + `Condition.Hail` (Gen VII chip damage) + `AlwaysHitsInHail` flag on Blizzard (reuses import profile `dex_part2_focus_energy`) | Complete (automated checks, 2026-12-24) |
| 19b | Dig, Dive, Surf + `Condition.DigSemiInvulnerable`, `Condition.DiveSemiInvulnerable`; double power for Earthquake (Dig), Surf and Whirlpool (Dive) (same import profile) | Complete (automated checks, 2026-12-24) |
| 20a | Ancient Power, Silver Wind, Ominous Wind + `SharesPreviousChance` effect flag (one roll for all stats) (profile `dex_part2_damage`) | Complete (automated checks, 2026-12-24) |
| 20b | 12 moves with state-based power + optional `PowerRule` key and `BattleMovePower` rules (profile `dex_part2_damage`) | Complete (automated checks, 2026-12-24) |
| Ability 9 | Transform (new effect kind) + Imposter, public facts and one message, no false immunity text (profiles `dex_part2_damage`, `dex_part1`) | Complete (automated checks, 2026-12-24) |
| 21 | 6 moves whose power depends on turn history + 5 `PowerRule` names and `BattleTurnHistory` (profile `dex_part2_damage`) | Complete (automated checks, 2026-12-24); six rule choices await owner review |
| 22a | 8 healing, cure, and reset moves: Moonlight, Synthesis, Growth, Haze, Refresh, Aromatherapy, Rest, Roost (profile `dex_part2_focus_energy`) | Complete (automated checks, 2026-12-25) |
| 22b | Aqua Ring, Ingrain, Water Sport, Mud Sport + the `FieldEffect` condition kind (same profile) | Complete (automated checks, 2026-12-25) |
| 23a | 12 damaging moves with one small rule each: Chip Away, Magnitude, Flame Burst, False Swipe, Tri Attack, Psyshock, Psystrike, Dream Eater, Sheer Cold, Freeze-Dry, Twineedle, Fell Stinger (profile `dex_part2_damage`) | Complete (automated checks, 2026-12-25) |
| 23b | Clear Smog, Smack Down, Burn Up + `Condition.SmackDown`, `Condition.BurnedUp` (profile `dex_part2_focus_energy`) | Complete (automated checks, 2026-12-25) |
| 24a | Fake Out, Sucker Punch, Fury Cutter, Jump Kick, High Jump Kick + optional `UseRule` key and crash damage (profile `dex_part2_damage`) | Complete (automated checks, 2026-12-25) |
| 24b | Counter, Mirror Coat, Focus Punch, Rollout, Pursuit + `Condition.Rollout`, `Condition.DefenseCurl` (profile `dex_part2_focus_energy`) | Complete (automated checks, 2026-12-25) |
| 25 | Teleport, Splash, Endeavor, Psywave, Final Gambit, Memento, Skull Bash, Pay Day, Covet, Switcheroo (profile `dex_part2_damage`) | Complete (automated checks, 2026-12-25) |
| 26 | Psych Up, Belly Drum, Acupressure, Rototiller, Power Swap, Guard Swap, Venom Drench, Stockpile, Spit Up, Swallow + `Condition.Stockpile` (profile `dex_part2_focus_energy`) | Complete (automated checks, 2026-12-30) |

- Source catalog: 434 moves, 432 presentations, 76 conditions, 115 abilities. Undefined learnset
  moves: 30 across all learnsets.
- Batches 9-17 are committed on `battle/usum-moves-batch9-11` with the content pins
  removed (2026-12-11). Batch 18 was ported here from the old worktree without its
  pins and committed after owner PIE (2026-12-15). Continue on this branch; the old
  worktree `.claude/worktrees/battle-usum-moves-next-ba50e9` is superseded.
- Battle Automation: 801 of 801 pass (MoveBehavior 190/190, TypesAndAbilities 2/2, MoveBehavior.TypesAndAbilities 2/2, 2026-12-30). The 6 debug-menu tests (`-Rendered`) last ran
  on 2026-12-24. The 20 older failures named below were outdated tests, fixed on 2026-12-24. Python
  tooling tests: 213 of 213 (SourceData 150, MoveSweep 63).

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
   `-Filter PokemonSolarus.Battle` (expect no failures). The test step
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
- Multi-stat secondaries (Ancient Power) roll once for all stats: every boost after the first
  needs `SharesPreviousChance`, or it rolls separately.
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

## Ability batches (Gen VII, 2026-12)

Plan (approved 2026-12-16; H = hidden):
1. Defender immunity, crit block, KO survival, damage taken: Battle Armor, Shell Armor,
   Sturdy, Water Absorb, Volt Absorb, Dry Skin, Damp, Multiscale H, Marvel Scale H. **Done,
   uncommitted.**
2. Status and stat-drop prevention (Limber/Keen Eye patterns): Immunity, Insomnia, Water
   Veil, Own Tempo, Oblivious (Taunt part), Leaf Guard, Clear Body, Hyper Cutter, Big Pecks H,
   Overcoat H (powder and sandstorm parts). **Done, uncommitted, awaiting owner review.**
3. Attacker power/accuracy/rules: Hustle H, Sheer Force H, Solar Power H, Sand Force,
   Analytic H, Skill Link, Serene Grace, No Guard, Scrappy, Unaware H, Infiltrator H, Wonder Skin H. **Done,
   uncommitted.**
4. On-hit/contact reactions (Static pattern): Flame Body, Poison Touch H, Cursed Body,
   Aftermath H, Liquid Ooze, Stench, Synchronize. **Done,
   uncommitted.**
5. Stat-stage/speed reactions (Competitive pattern): Defiant H, Justified H, Rattled H,
   Weak Armor H, Steadfast H, Moxie H, Download, Quick Feet H, Sand Rush. **Done,
   uncommitted, awaiting owner review.**
6. Residual, switching, cures, field: Natural Cure, Shed Skin, Hydration, Regenerator H,
   Rain Dish H, Early Bird, Drought H, Cloud Nine, Magnet Pull, Pressure. **Done,
   uncommitted, awaiting owner review.**
7. Items, information, doubles: Sticky Hold, Unburden H, Harvest H, Unnerve H, Gluttony H,
   Pickup, Frisk H, Forewarn, Anticipation H, Illuminate, Friend Guard H, Healer H.
8. Soundproof, Iron Fist, Trace, Ice Body H, Snow Cloak H, Overcoat (hail). **Complete
   (2026-12-24), uncommitted.** Deferred: Rivalry, Cute Charm, Oblivious (infatuation)
   need gender.
9. Imposter, with the move Transform. **Complete (2026-12-24), uncommitted.**

**Ability batch recipe:** enum + `Get<Name>Id` + `GetCanonicalIds` + `GetKind` + hook
definitions in `BattleAbility.h/.cpp`; pure rules in a focused `BattleAbility<Family>.cpp`;
application in a focused `BattleEffectExecutorAbility<Family>.cpp` declared on
`FStateExecutionContext`. Data: scratchpad-style script appends `abilities.json` rows and
species `AbilityIds` (round-trip byte check, LF, max 3 per species), then
`C10B_IMPORT_PROFILE=dex_part1` probe/import/verify. Sweep: every new ability gets a rule
or a NEUTRAL entry in `move_sweep_rules.py`. Tests: a behavior-family file on the MoveBehavior
harness (compare the holder against the same species with a neutral ability).

**Batch 1 facts:**
- Battle/Shell Armor set `bDefenderBlocksCritical` (`TryBuildCriticalInput`); the critical
  draw still happens and the outcome becomes Blocked.
- Sturdy: `TryApplySturdyFaintPrevention` (in `ApplyHpDelta`, before Focus Sash) leaves a
  full-HP holder at 1 HP against direct move damage; one-hit KO moves are blocked as Immune
  in `TryApplyAbilityMoveImmunity`.
- Water/Volt Absorb, Dry Skin (Water): `TryApplyAbilityMoveImmunity`, called from
  `TryApplyPreTypeAbilityImmunity` for non-Lightning-Rod/Flash-Fire defenders; records the
  activation, heals max(1, MaxHP/4) with Healing + HPChanged events (Cause Rule, source the
  ability), outcome Immune (also at full HP).
- Dry Skin Fire 1.25x (Power), Marvel Scale 1.5x Defense under any major status vs physical
  (DefensiveStat), Multiscale 0.5x at full HP (FinalDamage) are appended by
  `TryAppendDefenderDamageTakenModifiers` at the end of `TryBuildDamageInput`; activations are
  recorded only on actual hits.
- Dry Skin weather: `BattleEngineEndTurn.cpp` ability branch, order 1/1; rain heals 1/8,
  sun deals 1/8 (Gen IX residual order kept: it runs before the weather counter ends).
- Damp: `TryApplyDampPrevention` in `TryPrepareAgainstState` stops a `UserFaintsOnUse` move
  before execution (no damage, the user keeps its HP) and publishes an Immunity event on the
  holder sourced to Damp.
- Every Batch 1 hook is breakable (Mold Breaker ignores it), except Dry Skin's residual.
- Harness: `FScenario::OpponentStatus`; sweep: `defender_status` setup key (planner, runner,
  oracle), `MoveFacts.one_hit_knockout`, split rules `defender.Sturdy.ohko` and
  `defender.DrySkin.water`. Judges: a Damage check ignores an Immunity event when damage
  landed (a secondary status the target's type blocks); `move_fails` = no damage, no effect,
  user HP unchanged.
- Import tool: `verify` now decodes display-name FText (it failed on `display_names` before).
- Text gaps (presentation, no UI code changed): Damp shows "It doesn't affect <holder>...",
  not the Damp message; absorbs show the immunity line and the HP bar rises; no Sturdy
  "endured the hit" or Dry Skin weather line.
- Limber+MoldBreaker: paralysis lands, then Limber cures it right after the move (correct
  Gen VII behavior); the sweep now judges it with `landed_then_cured` (Batch 2).

**Batch 2 facts:**
- Data: new rows `Ability.BigPecks` (Pidgey line) and `Ability.Overcoat` (Shellder, Cloyster);
  83 ability rows.
- Immunity (Poison/Toxic), Insomnia (Sleep), Water Veil (Burn) join Limber/Vital Spirit in
  `ShouldPreventMajorStatusByAbility` and share its 4 hooks (prevent + entry/action/immediate
  cure). Leaf Guard (`ShouldLeafGuardPreventMajorStatus`) blocks major status only while sun
  is effective (`TryIsSunEffectiveFor`); it does not cure.
- Own Tempo (Confusion) and Oblivious (Taunt): `ShouldPreventVolatileByAbility`, applied in
  `TryPreventStatusAbilityEffect`; `TryCureVolatileByAbility` removes the volatile right
  after a Mold Breaker hit (AfterHit only), with a StatusChanged event sourced to the ability.
- Clear Body (any stat), Hyper Cutter (Attack), Big Pecks (Defense):
  `ShouldPreventStatDropByAbility` (`BattleAbilityStatDrop.cpp`), applied by
  `TryPreventStatDropByAbility` (`BattleEffectExecutorAbilityStatDrop.cpp`) on primary drops
  (Prevented, RuleId the ability) and silently on secondaries; only drops from another
  battler. Intimidate checks the same rule (`BattleEngineSwitchPipeline.h`).
- Toxic Spikes respect Immunity and Leaf Guard in sun (`TryApplyEntryHazards`).
- Overcoat: powder moves are blocked as Immune in `TryApplyAbilityMoveImmunity` (the pre-type
  immunity path now also runs for Powder moves); sandstorm chip is prevented next to Sand
  Veil in `BattleEngineEndTurn.cpp`. The hail part came with Batch 8.
- Every Batch 2 hook is breakable except Overcoat's sandstorm residual.
- Tests: `BattleMoveBehaviorStatusAbilityTests.cpp` (MajorStatusPrevention,
  VolatilePrevention, StatDropPrevention, Overcoat).
- Sweep fixes: the opponent's idle move is Agility (not Harden) when the swept move lowers
  Defense; defender holders prefer species whose type lets the effect land, and a Mold
  Breaker variant that needs the effect is skipped when every holder's type blocks it
  (Leaf Guard: only Tangela, Grass vs powder; Flash Fire vs burn); Toxic-style moves
  (`PoisonTypeUserBypassesSemiInvulnerabilityAndAccuracy`) use a non-Poison attacker; no
  forced-secondary expectation on a fainted target; new check `landed_then_cured` for
  `CURE_ABILITIES` under Mold Breaker. Sweep of 19 representative moves: 696 PASS, 0 FAIL,
  37 GAP (No Guard, Scrappy, Cursed Body, Flame Body, Pressure: later batches).
- Text gaps (presentation unchanged): no dedicated lines for the blocks or cures; Intimidate
  blocked by Clear Body/Hyper Cutter records no target-ability activation (no reveal).

**Batch 3 facts:**
- Data: new rows Hustle, Sheer Force, Solar Power, Sand Force, Analytic, Unaware,
  Infiltrator, Wonder Skin (91 ability rows); Skill Link, Serene Grace, No Guard, Scrappy
  rows existed. Species gained their hidden abilities (Excadrill: Mold Breaker, Sand Force).
- Damage: `BattleAbilityAttackerModifiers.cpp` (Hustle physical Atk 1.5x; Solar Power
  special SpA 1.5x in effective sun; Sheer Force power 1.3x when the move has secondaries;
  Sand Force Rock/Ground/Steel power 1.3x in sandstorm; Analytic power 1.3x when no other
  unstarted Fight action remains), applied by `TryAppendAttackerAbilityModifiers`.
- Sheer Force removes chance 1-100 secondaries before the roll and suppresses Life Orb
  recoil (`bSheerForceBoostAppliedThisMove`).
- Serene Grace doubles chance secondaries (cap 100); Skill Link forces the maximum
  multi-hit count (per-hit accuracy still rolls, Gen VII). Both go through new
  `IBattleEffectExecutionContext` virtuals with defaults.
- Accuracy: Hustle 0.8x on physical moves; Wonder Skin sets status moves to 50 (breakable);
  No Guard (user or target) makes every move hit and reaches Fly.
- Scrappy: Normal/Fighting damaging moves ignore the Ghost type (status-move type immunity
  unchanged). Infiltrator bypasses Reflect/Light Screen, Substitute, Safeguard, and Mist.
  Unaware ignores the target's defensive stages and evasion when attacking, and the
  attacker's offensive stages and accuracy when defending (breakable).
- Solar Power loses 1/8 max HP at end of turn in sun (Dry Skin branch); Sand Force is
  immune to sandstorm chip.
- Tests: `BattleMoveBehaviorAttackerAbilityTests.cpp` (AttackerModifiers, MoveRolls,
  Accuracy, Bypass); MoveBehavior 35/35.
- Gaps: Sand Force's sandstorm immunity is unobservable (every holder is Ground/Steel);
  Infiltrator's Mist/Safeguard bypass shares the screen helper and has no own row; Serene
  Grace, Skill Link, No Guard, Scrappy, Unaware, Infiltrator, and Wonder Skin record no
  activation (no reveal). Wonder Skin is a sweep blind spot (forced draws are only hit/miss).
- `Runtime.DataSource.ProductionCatalogEquivalence` pinned one ability per species; it now
  checks only the first choice (Charizard gained Solar Power).
- Sweep fixes: Sturdy/Focus Sash skip multi-hit moves and judge the move's own damage (Dynamic
  Punch's confusion self-hit fainted the 1-HP target); the oracle doubles damage against a
  minimized target (Body Slam); holders the move's type cannot affect no longer count as able
  to receive its effect (Thunder Wave vs Lightning Rod Rhydon under Excadrill's new Mold
  Breaker). Sweep of 16 moves: 1069 PASS, 0 FAIL, 30 GAP (Cursed Body, Flame Body, Pressure),
  2 NOTE; No Guard and Scrappy GAPs now PASS.
- Presentation unchanged: no PIE needed for this batch.

**Batch 4 facts:**
- Data: new rows Poison Touch, Aftermath (93 ability rows); species gained Flame Body (Ponyta,
  Rapidash, Moltres), Poison Touch (Grimer, Muk), Aftermath (Voltorb, Electrode), Stench
  (Gloom). Imported into the DataTables and verified.
- Rolls are 0-99, success below 30: `Rule.Ability.FlameBody.Contact`,
  `Rule.Ability.PoisonTouch.Contact`, `Rule.Ability.CursedBody.Hit`.
- `TryInflictStatusByAbility` (`BattleEffectExecutorAbilityInflictStatus.cpp`) is the shared
  path for Static, Poison Point, Effect Spore, Flame Body, Poison Touch, and Synchronize.
- Cursed Body: any damaging hit but Struggle, also on a knockout, not through a Substitute;
  Disable lasts 4 (`GetDisableDurationDuringOwnMove`, the hit's turn counts), while the move
  Disable keeps the engine's 5; the volatile trigger validation accepts exactly those two.
- Aftermath: contact knockout costs the attacker max(1, MaxHP/4); Damp (shared holder search
  `TryFindActiveDampHolder`) and Magic Guard stop it. A knocked-out user skips its own
  remaining effects, drain, and recoil.
- Liquid Ooze: drain moves (`IsDrainReversed`/`TryApplyReversedDrain`) and Leech Seed
  (`BattleEngineEndTurn.cpp`) cost the drainer the HP, also at full HP; Magic Guard stops it.
- Stench: `TryGetAddedSecondaryEffect` adds a 10% flinch to damaging moves without one (per
  hit for multi-hit moves), through the ordinary secondary path; no reveal.
- Synchronize: burn, paralysis, poison, toxic from another battler (move, contact ability,
  Poison Touch); not sleep, freeze, or Toxic Spikes.
- No ability publishes anything when its status cannot land. Until Ability Batch 9, Static, Poison
  Point, and Effect Spore published an Immunity event, which the battle text showed as "It doesn't
  affect <attacker>...".
- Mutual last knockout through Aftermath keeps the engine's Defeat/SimultaneousFaint rule. In
  Gen VII the attacker's side wins instead; the owner decided on 2026-12-24 that it stays a Defeat.
- Tests: `BattleMoveBehaviorHitReactionAbilityTests.cpp`. Sweep: rules for all seven, new
  checks `attacker_hurt_by_knockout`, `target_poisoned`, `target_flinches`,
  `status_passed_back`; Python tests pass (MoveSweep 12, SourceData 98).
- Harness: when `bReadPlayerNextTurn` reads a turn on which `Move` is blocked, the provider
  selects `PlayerSpareMove`.
- Results 2026-12-22: MoveBehavior 41/41; Battle suite 573/593 (the same 20 known failures);
  sweep of 26 moves: 1792 PASS, 1 FAIL, 26 GAP (all Pressure), 7 NOTE.
- The FAIL was an older engine gap, fixed on owner request: Magic Guard now stops its holder's
  move recoil except Struggle's (`ShouldMagicGuardPreventRecoil`, applied in
  `CheckEffectEligibility` next to Rock Head). Test `MoveBehavior.Ability.MagicGuardRecoil`;
  the Struggle exception is a row in `AbilityBatch1.ForcedStruggleAbilitiesFieldsAndReplay`.
  After the fix: MoveBehavior 42/42, Battle suite 574/594 (same 20 known failures), sweep of
  all 7 recoil moves: 624 PASS, 0 FAIL, 7 GAP (Pressure), 4 NOTE.
- Presentation unchanged: no PIE needed for this batch.

**Batch 5 facts:**
- Data: 8 new rows (101 ability rows; Download already existed); 21 species gained their
  ability. Imported into the DataTables and verified.
- None of the nine is ignored by Mold Breaker. None uses a random roll.
- Defiant: +2 Attack per stat an opponent lowers (Tickle triggers twice), also for Intimidate
  and an opponent's Sticky Web; never for the holder's own drops.
- Justified, Rattled, Weak Armor: once per damaging hit the living holder takes, not through a
  Substitute. Rattled does not answer Intimidate (that is Gen VIII). Weak Armor is -1 Defense,
  +2 Speed.
- Steadfast: only when the flinch really stops the holder's action.
- Moxie: +1 Attack per battler (allies too) the move's own damage knocked out, given as one
  boost after the faints; nothing when the user is gone or the battle has ended.
- Download: opponents' Defense total >= Sp. Def total gives Sp. Atk, otherwise Attack; counts
  stat stages and Wonder Room. It reads the active positions itself, because entry triggers
  register only their owner as target (Intimidate is the one exception).
- Quick Feet also ignores the paralysis Speed drop. Sand Rush takes no sandstorm damage.
- Tests: `BattleMoveBehaviorStatBoostAbilityTests.cpp`. Sweep: check `ability_stat_change`;
  Quick Feet and Sand Rush are NEUTRAL there (turn order is covered by the tests). The
  `stat_drop_blocked` check now looks only at the stat a one-stat guard protects (Tickle).
- Battle text: `BattleGameModeSpecialEffectFeedback.cpp` refused any action whose target ended
  with more than one changed stat, or one stat changed twice (Growl into Defiant, Dragon Dance),
  which would stop the turn. It now follows the action's stat events and names each change the
  move made. Test `Step6.SpecialEffectFeedback.SeveralStatChanges`. Owner PIE is deferred
  (2026-12-24: the owner's current PC cannot run it) and does not block the next batch; the
  on-screen turn flow itself is unchecked.
  Abilities' own boosts still show no text, as before for Competitive.
- Results 2026-12-22: MoveBehavior 48/48; Battle suite 581/601 (the same 20 known failures);
  sweep of 27 moves: 1500 PASS, 0 FAIL, 26 GAP (Pressure), 8 NOTE; Python tests MoveSweep 16,
  SourceData 98.

**Batch 6 facts:**
- Data: 3 new rows (Regenerator, Rain Dish, Drought; 104 ability rows); 14 species gained an
  ability, and Pelipper's missing Keen Eye was filled in with its Rain Dish. Imported and verified.
- Natural Cure and Regenerator (1/3 of maximum HP) act on every way of leaving the field: own
  switch, pivot, and forced out. They publish no event. Natural Cure's cure at the end of the
  battle is not implemented (status persistence is out of scope).
- Shed Skin draws 1 of 3 (0 cures) under `Rule.Ability.ShedSkin`; it and Hydration act before the
  burn or poison damage of the same end of turn. Hydration does not act on the turn rain ends.
- Early Bird takes two sleep turns off per action.
- Drought and Drizzle share `TryEvaluateWeatherEntry`; the slower holder's weather stays.
- Cloud Nine turns every weather effect off while its holder is active; the weather still counts
  down and comes back when the holder leaves. Ask `BattleWeatherSuppression::IsActive`, never the
  raw weather. `BattleOpponentStrategicSelector.cpp` (the opponent AI) still scores the raw weather.
- Magnet Pull traps opposing Steel types through `BattleEngineAbilityTrapping`, next to Arena
  Trap; Ghost types and Run Away are exempt.
- Pressure: +1 PP per opposing holder among the resolved targets, and per opposing holder for
  field moves, Spikes, Toxic Spikes, and Stealth Rock. Sticky Web, own-side and self moves, a
  charge move's second turn, and locked rampage turns cost nothing extra. The extra cost is a
  second `PPConsumed` event right after `TargetsResolved` and stops at 0 PP.
- Tests: `BattleMoveBehaviorRecoveryAbilityTests.cpp`, `BattleMoveBehaviorFieldControlAbilityTests.cpp`.
- Sweep: Pressure's rule now covers field moves and hazards but not Sticky Web (no GAPs left);
  Cloud Nine has a rain damage rule; Drizzle, Drought, and Cloud Nine holders are never picked as
  ordinary battlers (`FIELD_CHANGERS`).
- Results 2026-12-24: MoveBehavior 57/57; Battle suite 590/610 (the same 20 known failures);
  sweep of 34 moves: 1677 PASS, 0 FAIL, 0 GAP, 4 NOTE; Python tests MoveSweep 18, SourceData 98.
  Solar Beam and Dragon Tail were swept too and give 109 FAILs that come from the tester, not
  the engine (see the MoveSweep README, known limits).
- Presentation unchanged: these abilities show no battle text. Not seen on screen.
- Species rows still missing an ability from an earlier batch: Static on Zapdos; Lightning Rod on
  Pikachu, Raichu, Goldeen, and Seaking.

**Batch 7 facts:**
- Data: 8 new rows (Unburden, Harvest, Unnerve, Gluttony, Frisk, Anticipation, Friend Guard,
  Healer; 112 ability rows); 18 species gained one ability. Imported and verified.
- Illuminate and Gluttony are data only: neither changes a battle with the current items.
- Sticky Hold: another battler's Knock Off, Thief, or Trick cannot take a living holder's item.
  Knock Off keeps its 1.5x, the holder's own Trick works, Mold Breaker ignores it.
- Unburden reads `FBattleBattlerState::bLostHeldItemSinceEntry`: set wherever an item is consumed,
  removed, stolen, or swapped away, cleared on entry. Speed doubles only while no item is held.
- Harvest: the Berry the holder ate last, always in effective sun, otherwise 1 of 2
  (`Rule.Ability.Harvest`, 0 succeeds). Pickup: an item another active battler consumed this turn;
  several candidates are drawn between (`Rule.Ability.Pickup`). A popped Air Balloon does not count.
  Both run at end-of-turn order 28 and the gained item works at once if its condition holds.
- Unnerve: ask `BattleUnnerve::IsActiveAgainst` before a Berry is eaten. Berries are rechecked after
  every entry, every move, and at the end of the turn, only when some battler has Unnerve. A new
  Berry must be added to `FBattleItemRules::IsBerry`.
- Frisk and Forewarn publish the new events `ItemRevealed` (59) and `MoveRevealed` (58), which make
  the item or move known in the public snapshot. Forewarn: one-hit KO 150, no fixed power 80, status
  never; ties are drawn (`Rule.Ability.Forewarn`). Its special 120 for Counter, Mirror Coat, and
  Metal Burst is not implemented because those moves are not in the catalog.
- An entry ability may now draw inside a switch: `BattleEngineEntryRandom.h` stages the draw, and only
  Forewarn opens it. The pivot-move path uses the same code but has no scenario test, because the
  catalog has no pivot move yet; add one with U-turn or Volt Switch.
- `ItemRestored` and `ItemTransferred` may now be actionless `Residual` events (Harvest, Pickup).
- Friend Guard: 0.75x on move damage to the holder's ally, also from the holder's own spread move;
  Mold Breaker ignores it. Healer: 30 of 100 (`Rule.Ability.Healer`) per ally with a major status.
- Tests: `BattleMoveBehaviorItemAbilityTests.cpp`, `BattleMoveBehaviorScoutingAbilityTests.cpp`,
  `BattleMoveBehaviorAllySupportAbilityTests.cpp`. Sweep: all new abilities are NEUTRAL, and Unnerve
  is a `FIELD_CHANGERS` ability.
- Results 2026-12-24: MoveBehavior 67/67; Battle suite 600/620 (the same 20 failures with the same
  messages); sweep of 18 moves: 999 PASS, 6 FAIL, 7 NOTE; Python tests MoveSweep 18, SourceData 98.
  The 6 FAILs come from the tester, not the engine: Trick with no items, Roar with no reserve,
  Ice Beam's freeze in sun, and Seismic Toss that cannot knock out (see the MoveSweep README).
- Presentation unchanged: these abilities show no battle text. Not seen on screen.
- Species rows filled in afterwards (2026-12-24, imported and verified; Battle suite unchanged at
  600/620): Static on Zapdos; Lightning Rod on Pikachu, Raichu, Goldeen, and Seaking; Sniper on Spearow
  and Fearow; Inner Focus on Drowzee and Hypno.
- All 153 rows were then checked against PokeAPI and 32 more species got the ability they lacked
  (2026-12-24, imported and verified; Battle suite still 600/620). Every species now has all of its
  Gen VII abilities except those with no row yet: Ice Body (Seel, Dewgong), Imposter (Ditto), and
  Snow Cloak (Articuno). PokeAPI also lists Stench on Koffing and Weezing; that is Gen VIII, so it
  is left out.

**Batch 8 facts:**
- Data: 2 new ability rows (Ice Body, Snow Cloak); Ice Body on Seel and Dewgong, Snow Cloak on Articuno.
  Every species now has all of its Gen VII abilities except Ditto (Imposter).
- New move flags `Sound` (bit 26) and `Punch` (bit 27), set on 9 sound and 13 punching moves. The
  validator needs `BypassesSubstitute` with `Sound` and a damaging move with `Punch`; the batch generator
  writes both. `test_dex_part2_move_flags.py` holds the full Gen VII lists, so a new move that belongs
  on them fails the test until it has its flag. PokeAPI marks Howl as sound; that is Gen VIII.
- Soundproof makes its holder immune in `TryApplyAbilityMoveImmunity`; Mold Breaker ignores it. Iron
  Fist is one more attacker modifier (1.2x power).
- Trace: `FBattleBattlerState::AbilityId` is the ability that works now; `ReplacedAbilityId` keeps the
  battler's own while a copy replaces it. Use `ResetFieldForm()` (Batch 9 renamed it) wherever a battler enters or leaves the
  field, and `GetOwnAbilityId()` for anything that outlives the battle or checks the species.
- Trace copies on entry (`BattleEngineAbilityTrace.h`), publishes `AbilityActivated` and the new event
  `AbilityRevealed` (60) for both battlers, and then runs the copied ability's own entry effect. Two
  copyable opponents are drawn between (`Rule.Ability.Trace`). A holder with nothing to copy keeps
  waiting and copies when a copyable ability enters. The uncopyable list is in `BattleAbilityTrace.cpp`.
- `BattleEngineEntryRandom.h` now also opens for a Trace entrant or a waiting Trace holder on the field.
- Hail: Ice Body heals 1/16, Snow Cloak lowers accuracy to 0.8x (Mold Breaker ignores it), and both and
  Overcoat stop hail damage. Ice Body's healing and Snow Cloak's accuracy drop also work in the Gen IX
  Snow (owner decision 2026-12-24); Snow deals no damage, so Overcoat has nothing to block there.
- Tests: `BattleMoveBehaviorMoveFlagAbilityTests.cpp`, `BattleMoveBehaviorHailAbilityTests.cpp`,
  `BattleMoveBehaviorTraceAbilityTests.cpp`. Sweep: Soundproof and Iron Fist have rules; Ice Body, Snow
  Cloak, and Trace are NEUTRAL, and Trace is a `FIELD_CHANGERS` ability.
- Two older tests pin exact move flags (`BattleDexPart2AlwaysHitPriorityTests.cpp`,
  `BattleDexPart2EvasionSpreadStatStagesTests.cpp`); they now expect the new flags too.
- The scenario harness now sends in the first reserve after a knockout between turns, and
  `FAbilityObservations::RevealedAbilities` lists what Trace made public.
- Results 2026-12-24, together with Move Batch 19: MoveBehavior 81/81; Battle suite 614/634 (the same
  20 failures); sweep of 25 moves: 1654 PASS, 21 FAIL, 7 NOTE; Python tests MoveSweep 19, SourceData 103.
  Every FAIL is a tester limit listed in the MoveSweep README: Roar with no reserve, a freeze in sun,
  priority moves that strike before the target's setup, and Sky Uppercut reaching a flying target.
- The Snow behavior and the 20 test fixes came later the same day: Battle suite 633/633.
- Presentation unchanged: these abilities show no battle text. Not seen on screen.

**Batch 9 facts (Transform and Imposter):**
- Data: `Move.Transform` (effect kind 18) and `Ability.Imposter` on Ditto. Every species now has all of
  its Gen VII abilities, and Abra is the only species with no defined learnset move (Teleport).
- A transformed battler holds the copied values in its ordinary fields and its own species, stats, and moves
  in `FBattleBattlerState::OwnForm`; `ResetFieldForm()` puts them back. Damage, Speed, type, PP, and
  decision code need no special case. Capture, party projection, catch rate, and flee policy read the
  `GetOwn*` accessors. MaxHP is never copied.
- `BattleTransform.h` holds the rules for both: fails when either battler is transformed or the target has a
  Substitute (Infiltrator too); copies species, five stats, stages, Ability, Focus Energy, and moves with at
  most 5 PP; clears the Choice lock. A changed Ability starts at once; an equal one does not start again.
- Imposter tries once per entry against the position directly opposite: Left faces Left and Right faces
  Right (owner decision), in `FindOppositeBattler`. It draws nothing itself, but a copied Forewarn or Trace
  can, so `BattleEngineEntryRandom.h` opens for it. The copied Ability resolves its own entry; at most two
  levels (Imposter, then Trace).
- Event `Transformed` (61): source is the user, target the battler copied. It has an action for the move and
  none for Imposter. Replay schema version is 8 (`FBattleObservedBattler::OwnSpeciesFormId`).
- Screen: names use the own species (owner decision: Ditto stays "Ditto"); the field sprite and Battle Info
  use the current form. The sprite changes at the next decision; there is no animation. The move shows
  "Ditto transformed into Blastoise!" or "But it failed!". Imposter shows no text, like every other entry
  ability.
- Known simplification: a level-up while transformed updates the own stats and the live MaxHP; the copied
  stats are not recalculated for the new level.
- Encore never meets a transformed user through its own moves: an encored battler can only use the encored
  move, and Transform cannot be encored.
- Tests: `BattleMoveBehaviorTransformTests.cpp`, `BattleMoveBehaviorImposterAbilityTests.cpp`,
  `BattleTransformRuntimeTests.cpp`, and one row in `BattleActionFeedbackTests.cpp`.
- Results 2026-12-24: MoveBehavior 97/97; Battle suite 656/656; Python tests SourceData 107,
  MoveSweep 20. Sweep of 150 moves (all 125 contact moves and 25 others):
  11111 PASS, 567 FAIL, 71 FAULT, 102 NOTE. Every FAIL and FAULT is a tester limit listed in the MoveSweep README.
- Not seen on screen. Deferred check: pick Ditto in the debug menu and use Transform; expect the message,
  the opponent's sprite at the next decision, the name still "Ditto", and four moves at 5 PP. A stuck turn or
  an error text is a failure.

## Next: move batches (wait for the owner's go-ahead)

The planned ability batches are complete. The move batches below are next.

Validation runs one headless editor at a time: each peaks near 2.7 GB on this 8 GB PC, and
the sweep and the Battle suite both write `Game/Tools/MoveSweep/out/engine.json`. Editing
`Public/Battle/BattleAbility.h` rebuilds 68 files (10 minutes): make all header edits for a
batch at once and build in the background.

## Move batches: Next is Batch 26

Batches 19-21 are committed (`1fff44d5`), and 22 and 23 (`1f67fefb`). Batches 24 and 25 are
complete and committed. Plan for the
rest: `plan-move-batches-25-onward.md`; the owner accepted all its recommended defaults. Owner rule: one new session per batch, one at a time, and no subagents in it.

**Batch 25 facts (quick one-turn moves, 2026-12-25; outline in `plan-move-batches-25-onward.md`):**
- New enum values: effect kinds `NoEffect` (26) and `EndWildBattle` (27); direct-damage kinds 7-9; effect flag bits 25-28; move
  flag `UserFaintsOnHit` (bit 31). **The 32 move flag bits are now all used:** the next new move flag needs a wider type first.
- Teleport ends the battle in the move checkpoint (`BattleEngineMoveEscape`), with the outcome Escape and an `Escaped` event of
  cause Move. The player follows the Run rules without the Speed roll. A wild user leaves only as the last one of its side and
  not while an Ability traps it (outcome cause `OpponentFled`).
- Splash publishes nothing after "X used Splash!" and is not a failure for Stomping Tantrum.
- `UserFaintsOnHit`: a damaging move counts a hit on a Substitute; Memento does not. Memento still costs the user when the stat
  drops change nothing. Damp stops neither move.
- Psywave draws once per hit (`Rule.Move.PsywavePercent`, 50-150). Endeavor's failure is decided with the immunity checks.
- `OnChargeTurn` effects run before the charge starts and are skipped on the release. A capped stat change no longer makes a
  damaging move count as failed.
- Showdown alone supports these choices: Splash not failing, Psywave's rounding, and both user faints only on a hit.
- Known limits (owner-accepted): Pay Day gives no coins, the opponent AI is not taught these moves, and there is no new text.
- On-screen check still open: how a battle ended by Teleport looks, for the player's and for a wild Pokemon's use.
- Sweep: 270 PASS, 7 NOTE, 81 FAIL; 80 are Skull Bash (a charge move) and one is Switcheroo (no item to swap). Teleport has no cases.

**Batch 24 facts (turn timing, 2026-12-25; spec in `plan-move-batch-24.md`):**
- New enum values: `PowerRule` `ConsecutiveHits` (18), `RolloutHits` (19), `DoubleIfTargetSwitchingOut` (20); effect flag
  bits 22-24; direct-damage kinds 5 and 6; `EBattleMoveUseRule` 1-3. No new event, effect kind, move flag, or target class.
- `UseRule` is checked after PP is spent, except Focus Punch's `UserNotHitThisTurn`, which is checked in
  `BattleEnginePreMove.cpp` and spends none. Lost focus publishes `ActionCanceled` without `EffectPrevented`, because the
  battle text reads `EffectPrevented` as the user's major status stopping it.
- Any move lock goes through `BattleMoveLock`, not `BattleRampage`. Locked options still carry the reason `RampageLocked`,
  so during Rollout the menu says "rampage".
- Rollout's turn count is the remaining time of `Condition.Rollout`. Its target slot, Fury Cutter's row, and the hit that
  Counter returns are read from the event log, not stored.
- Counter and Mirror Coat are `RandomLegalOpponent` moves; the attacker's slot is a redirection proposal, and Follow Me
  wins over it. With nothing to return the move fails.
- Pursuit is moved in front of the opposing switch when the queue is locked (`BattleSwitchInterception`), after the tie
  draw, so it adds no random draw. It never misses the leaving battler. A knocked-out switcher is replaced normally.
- The opponent AI reads none of this: `OpponentPolicy.IgnoresPlayerChoice` compares its choice after an attack, a status
  move, and a switch.
- Known limits (owner-accepted): Pursuit does not interrupt U-turn; with two Pursuit users in Doubles both strike before
  the switch; the AI scores Focus Punch at 150; no new battle text, so a failed Fake Out, Sucker Punch, or Counter shows only
  "X used Y!", and nothing warns that a Pokemon is tightening its focus.
- Found, not fixed: a paralyzed Pokemon that flinches shows "is paralyzed! It can't move!", for the same
  `EffectPrevented` reason. It is older than this batch.
- Sweep: 24a 469 PASS, 5 NOTE, 6 FAIL; all six are Fake Out acting before the opponent's setup move, a sweep limit listed in
  its README. 24b and Defense Curl 288 PASS, 5 NOTE; Counter and Mirror Coat have no cases.

**Batch 23 facts (small damage rules, 2026-12-25; spec in `plan-move-batch-23.md`):**
- New effect kinds: `RandomMajorStatus` (22), `SplashTargetAllies` (23), `UserLosesMoveType` (24), `GroundTarget` (25);
  `PowerRule` `RandomMagnitude` (17); effect flag bits 15-21. No new event: Clear Smog reuses `StatStagesReset` with one
  battler as its target.
- Type matchups of a move go through `BattleMoveEffectiveness` (Scrappy, Freeze-Dry, forced grounding). The executor, the
  snapshot, and the opponent AI share it, so a new matchup rule belongs there and nowhere else.
- A battler can have **no type** (Burn Up by a pure Fire type): both types are `Invalid`, every hit is neutral, and nothing
  gets a same-type bonus. Code that reads types must accept that pair. The snapshot carries `CurrentTypes`, and the HUD and
  Battle Info show those types.
- `Condition.BurnedUp` and `Condition.SmackDown` are volatile markers added from C++, not from the row. Transform copies
  BurnedUp. Both end when the battler leaves the field.
- Smack Down ends Fly and Bounce: the target's waiting second turn is marked `bReleaseCanceled` and ends as
  `EBattleActionStartOutcome::ReleaseCanceled` (5). Ask `BattleForcedGrounding` whether a battler is held on the ground.
- Burn Up by a user without the Fire type fails before it runs, with the existing "But it failed!" line. No other text was added.
- Magnitude draws once per use (`Rule.MovePower.Magnitude`, 0-99). Flame Burst's splash is indirect damage: Magic Guard
  stops it, a Substitute does not, and the hit carries no `HitIndex`.
- An added effect rolled `PerHit` (Twineedle) can poison again after a Lum Berry cured the first hit.
- Test species: check `species_forms.json` before pairing a species with an ability. The harness rejects pairs that are not in
  the catalog (Butterfree has no Shield Dust there, for example).
- Sweep: the 15 moves plus Gust, Ice Punch, and Thunderbolt: 1426 PASS, 6 NOTE, no FAIL or FAULT. The
  failures on the way were the sweep's own setup, not the engine: Double cases ignored the forced Magnitude roll, a freeze
  cannot land in sun, Fell Stinger's own boost left no room for Moxie, and Burn Up was given to users without the Fire type.
- Move batches need only `-Filter PokemonSolarus.Battle`. The whole `PokemonSolarus` filter and `PokemonSolarus.UI` include six
  tests that start a play session: run those filters headless only, never with `-Rendered` (exception in `AGENTS.md`).

**Batch 22 facts (healing and field, 2026-12-25; spec in `plan-move-batch-22.md`):**
- New effect kinds: `RestSleep` (19), `CureMajorStatus` (20), `ResetStatStages` (21); effect flags bits 12-14
  (`ScalesWithWeather`, `DoubledInSun`, `RequiresPreviousEffect`); event `StatStagesReset` (62), a single field target.
  Curing a benched Pokemon is an event only its trainer sees, and the battle text skips it.
- Read types during a turn through `BattleEffectiveTypes`, never from the species: Roost removes Flying until the turn
  ends. The end-of-turn weather check in `BattleEngineEndTurn.cpp` still reads the species, on purpose: Roost has ended.
- Aqua Ring (17) and Ingrain (18) are volatiles that heal at the end of the turn. Ingrain blocks a voluntary switch (Ghost
  types excepted) and forced drags (no random draw), and grounds its user, so Levitate and Air Balloon stop blocking
  Ground moves.
- Water Sport (23) and Mud Sport (24) use the new condition kind `FieldEffect` in `Field.Effects`: 5 turns, a repeat
  fails, power x1352/4096. `Rooms` keep their old rules.
- Known limits: no test plays U-turn while rooted (the harness cannot pick a self-switch replacement); a rooted Flying
  type would keep its Ground immunity (no learner has both); Haze, the cures, Aqua Ring, and Ingrain have no battle text
  line of their own yet (planned as one text pass).
- Harness damage draw 0 is the 100% roll and `Maximum` (the default) the 85% roll. An old comment said the opposite.
- `Invoke-Validation.ps1` output with "BUILD: succeeded" can be from an earlier build: check that the new tests are in
  `report/index.json` before calling a batch proven.
- Sweep: the 12 moves plus Flamethrower, Thunderbolt, Fire Punch, Thunder Punch: 475 PASS, 2 NOTE, no FAIL or FAULT. Cure
  moves now start with a burned user in the sweep, because they fail with nothing to cure.

**Batch 21 facts (turn-history power, 2026-12-24; spec and sources in `plan-move-batch-21.md`):**
- Payback, Assurance, Revenge, Avalanche, Stomping Tantrum, and Retaliate use five new `PowerRule` names
  (enum values 12-16). `BattleTurnHistory.h/.cpp` answers each question from `OrderedEvents` and
  `LockedActions`. No battle state, event, snapshot field, or random draw was added, and the plan's fallback
  field was not needed. History ends when the battler leaves or enters the field; Retaliate's does not.
- Damage of any kind is a `Damage` event directly followed by its `HPChanged`. The cost of a Substitute has no
  `Damage` and a hit on a Substitute has no `HPChanged`, so neither counts. A new HP-losing effect must
  publish the pair in that order. Only a move's own hits carry a `HitIndex`.
- When a status move's effect has its own event type, add that type to `IsMoveChange`
  (`BattleTurnHistory.cpp`). Otherwise Stomping Tantrum can count a use that worked as failed, for example when it
  affected one target and missed another.
- Built with these defaults, **not reviewed by the owner**: (1) Payback doubles after the target's trainer used a
  Bag item; (2) Stomping Tantrum doubles after disobedience; (3) Retaliate counts only the user's own party,
  not a partner trainer's; (4) the opponent AI scores the undoubled power; (5) no battle text was added;
  (6) a status move blocked by a Substitute is a failure for Stomping Tantrum (a reading of Showdown's code).
- Proven only on hand-built events: a Bag action before Payback, disobedience, and mixed spread results.
- Harness: `OpponentSwitchTurn`, `PlayerReserveMove`, `OpponentReserveMove`, `LastUseDamage`, spread
  `Actions`; a knockout at the end of a turn is replaced before the next turn.
  Batch 22 split `BattleMoveBehaviorScenarioTestSupport.cpp` (setup, readout, and spread files).
- Sweep: Payback and Analytic use the runner's turn order, negative-priority moves meet Agility instead of
  Harden, and they skip Stench. The six moves plus Vital Throw, Dragon Tail, Circle Throw, Gyro Ball,
  Electro Ball, and Tackle: 1028 PASS, 8 NOTE, no FAIL or FAULT. The sweep never reaches the doubled power
  except for Payback.
- Tests: `BattleTurnHistoryTests.cpp`, `BattleMoveBehaviorTurnHistoryTests.cpp`, `BattleMovePowerTests.cpp`.

**Batch 20 facts (state-based power, 2026-12-24):**
- 20a: the effect flag `SharesPreviousChance` (bit 11). An unflagged effect starts a new roll; a flagged one
  reuses it, so the group draws once, on its first effect that can apply (a capped Attack does not stop the
  others). A failed roll skips the rest. Sheer Force skips every boost with no draw; Serene Grace doubles
  the one chance. `BattleMoveSharedChance` holds the authoring rule: directly after a self stat change with
  the same chance.
- 20b: `PowerRule` on the move row (optional key, default `None`), `EBattleMovePowerRule`, pure rules in
  `BattleMovePower.h/.cpp`, battle facts in `BattleEffectExecutorMovePower.cpp`. The rule replaces the move's
  base power before every modifier, so Technician and terrain read the resolved power. Speed is the
  effective Speed the turn order uses.
- Sources: PokeAPI commit in the recipe for values, Pokemon Showdown's Gen VII data for formulas. They differ
  in four places and Showdown was followed: Flail and Reversal use 48ths of HP; Wring Out is 120 x the HP
  fraction, at least 1; Stored Power and Punishment also count accuracy and evasion.
- Wake-Up Slap doubles against a sleeping target behind a Substitute but does not wake it. Acrobatics treats
  a suppressed held item as held.
- The opponent AI scores these moves with `GetNeutralPower` (equal Speed, full HP, no boosts, no status, item
  held), so it does not value the condition itself.
- A stat already at +6 still reports that it cannot go higher when the roll fails, as Metal Claw does.
- Sweep: the oracle uses the runner's Speeds for Gyro Ball and Electro Ball; Technician is always checked for
  a move with a `PowerRule`.
- Tests: `BattleMovePowerTests.cpp`, `BattleMoveBehaviorPowerRuleTests.cpp`,
  `BattleMoveBehaviorSharedChanceTests.cpp`, `tests/test_dex_part2_state_power.py`.

**Not in Batches 20 and 21:** power from weight (Low Kick, Heavy Slam; species rows have no weight).

**Other choices for the owner** (species that learn at least one):
- Healing and field: Roost, Growth, Water Sport, Haze, Mud Sport, Rest, Aqua Ring, Moonlight, Synthesis,
  Aromatherapy, Refresh, Ingrain (12 moves, 50 species).
- Small damage rules: Chip Away, Magnitude, Smack Down, Flame Burst, False Swipe, Tri Attack, Psyshock, Dream
  Eater, Clear Smog, Sheer Cold, Psystrike, Freeze-Dry, Twineedle, Fell Stinger, Burn Up (15 moves, 42 species).
- Turn timing: Pursuit, Rollout, Sucker Punch, Fury Cutter, Fake Out, Jump Kick, Mirror Coat, High Jump Kick,
  Counter, Focus Punch (10 moves, 35 species).

**Batch 19 facts (19a, Hail):**
- `EBattleFieldSideConditionKind::Hail` is 22, after Mist, so weather kinds are no longer one
  numeric range: ask `GetConditionFamily(...) == Weather`, never `Sun..Snow`.
- Hail registers at BeforeAccuracy (Blizzard), BeforeDamage (Solar Beam), and EndTurn order 1
  like Sandstorm: 1/16 of max HP, Ice types immune, five turns. Icy Rock is not in the catalog;
  the engine's generic 8-turn extension covers Hail when the item arrives.
- `AlwaysHitsInHail` (bit 28) skips only the accuracy check. Snow still leaves Blizzard at 70%.
- Solar Beam charges as usual and has half power in Hail: the flag
  `HalvesPowerInRainSandstormOrSnow` covers Hail too (its name is older). Aurora Veil works in
  Hail or Snow (`bHailActive`). Thunder and Hurricane keep 70%.
- Ability checks against weather damage are in `DoesAbilityPreventWeatherResidual`
  (`BattleEngineEndTurn.cpp`); its Hail case holds Ice Body, Snow Cloak, and Overcoat (Batch 8).
- No battle text exists for any weather starting, hurting, or ending; Hail has the same gap.
- Sweep: `Condition.Hail` setup (Move.Hail) and the `hail_accuracy` state.
- Tests: `BattleMoveBehaviorHailTests.cpp`, `tests/test_dex_part2_hail.py`.

**Batch 19 facts (19b, Dig and Dive):**
- Two canonical volatiles on the Fly pattern (`EBattleVolatileKind` 14 and 15). Ask
  `FBattleVolatileRules::IsSemiInvulnerable`, `IsShelteredFromWeather` (Dig and Dive only), and
  `GetChargeStateIds` (what ends with a two-turn move) instead of naming a state.
- Bits 29 and 30, `HitsUndergroundTargetForDoublePower` (Earthquake) and
  `HitsUnderwaterTargetForDoublePower` (Surf, Whirlpool), mean both "reaches" and "double base
  power". `GetSemiInvulnerableMoveReach` maps a state to its flags. No Guard and a Poison type's
  Toxic reach the new states through the same code as Fly.
- Sandstorm and Hail do not damage a battler underground or underwater; a flying one is hurt.
- Terrain ignores every semi-invulnerable battler (`FBattleGroundedFacts::bSemiInvulnerable`,
  renamed from `bAirborneSemiInvulnerable`): no Grassy healing, no halved Earthquake.
- Surf was not in the catalog; it was added because it is the main move that hits a Dive user.
  No learnset uses it (the learnsets hold only level-up and evolution moves).
- Magnitude is not in the catalog; give it bit 29 when it arrives. Fissure still misses a Dig
  user: Bulbapedia says it hits, Showdown says it misses. If the owner wants the hit, add bit 29
  to its row (a one-hit KO has no power to double).
- Sweep: Dig and Dive setups, two "misses" states, and two double-power states (the oracle
  doubles base power). Dig and Dive themselves are charge moves, which the sweep cannot judge.
- Tests: `BattleMoveBehaviorSemiInvulnerableTests.cpp`,
  `tests/test_dex_part2_semi_invulnerable.py`.
- A new field condition also needs a row in the C11A coverage manifest
  (`BattleCanonicalIntegrationTestSupport.cpp`) and a proof in the C11A test that the row names.
- Validation (2026-12-24): MoveBehavior 78 of 78. Battle 609 of 631: the 20 known failures, plus
  `DexPart2.AlwaysHitPriority` and `DexPart2.EvasionSpreadStatStages`, whose exact-flag checks do
  not expect Ability Batch 8's new `Punch` and `Sound` flags. Batch 8 then updated both.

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

**All 72 undefined learnset moves need engine work.** Laser Focus waits for timed volatiles. Largest groups: single-target damage
moves with special rules (weight power: Low Kick, Heavy Slam); about 45 unique moves (Endure, Baton Pass, Belly Drum, Stockpile/Spit Up/Swallow, Curse, Substitute-like
and copy moves, Soak, Psych Up, Spite); field moves (Gravity, Wide Guard, Quick
Guard).

**Batch 27 facts (hit and ground rules):**
- 8 moves (`Move.Foresight`, `Move.OdorSleuth`, `Move.MiracleEye`, `Move.LockOn`, `Move.MindReader`,
  `Move.MagnetRise`, `Move.Telekinesis`, `Move.Gravity`), 6 conditions (`Condition.Foresight`,
  `Condition.MiracleEye`, `Condition.LockOn`, `Condition.MagnetRise`, `Condition.Telekinesis`,
  `Condition.Gravity`), and optional `Traits` (`EBattleMoveTraits::GravityBanned`) on moves (added to
  existing `Fly`, `Bounce`, `Splash`, `JumpKick`, `HighJumpKick` plus new `MagnetRise`, `Telekinesis`;
  `SkyAttack` is not Gravity-banned).
- Identification: `Foresight`/`OdorSleuth` share `Condition.Foresight` (Normal/Fighting hit Ghost);
  `MiracleEye` applies `Condition.MiracleEye` (Psychic hits Dark via `bIgnoresDarkPart`). Both ignore
  only **positive** evasion (`DefenderEvasion > 0`), keeping lowered evasion intact; both bypass
  Substitute, are blocked by Protect, clear on switch-out, and are mutually exclusive.
- `LockOn`/`MindReader`: dedicated `EBattleMoveEffectKind::LockOnTarget` (36) registers
  `Condition.LockOn` (2-turn canonical volatile) on the **user** with `SourceBattlerId = TargetBattlerId`.
  Fixed `TryRegisterVolatile` to store `Source.BattlerId` when `Source.Kind == Battler`, and added
  `FBattleVolatileRules::IsSourceDependent` (PartialTrap, Trap, LockOn) so Lock-On clears if either
  battler leaves the field. Guarantees hits (incl. Fly/Dig/Dive and equal-level OHKO; higher-level
  OHKO immunity, Sturdy, Ice vs Sheer Cold, and Protect/Substitute still block).
- `MagnetRise` (5 turns, allowed with Levitate) & `Telekinesis` (3 turns, Immune vs `Species.Diglett` /
  `Species.Dugtrio`): airborne Ground immunity via `CheckVolatileImmunity` after `CheckAbilityImmunity`
  (still blocks Mold Breaker Earthquake), ungrounded via `FBattleGroundedFacts::bVolatileMakesAirborne`.
  Telekinesis makes non-OHKO moves always hit (does not boost OHKO or reach Fly/Dig/Dive). Smack Down
  removes both.
- `Gravity` (`EBattleFieldSideConditionKind::Gravity = 25`, FieldEffect, 5 turns, `BeforeAccuracy`
  trigger): `6840/4096` accuracy modifier (added before OHKO reset), grounds all battlers through
  `BattleForcedGrounding::IsForcedToGround(Battler, Field)`, lands Fly/Bounce on start without touching
  Dig/Dive/SolarBeam, removes Magnet Rise/Telekinesis on start, bans `GravityBanned` moves with
  `EBattleOptionUnavailableReason::GravityBlocked` (25) / Struggle fallback, and cancels slower
  same-turn `GravityBanned` moves in PreMove without PP spend. UI maps `GravityBlocked` with
  placeholder text `"This move can't be used because of gravity."`.
- **Baton Pass note for Batch 32:** `Condition.MagnetRise` and `Condition.Telekinesis` pass by Baton
  Pass; `Condition.Foresight`, `Condition.MiracleEye`, and `Condition.LockOn` do not.
- **Counts (2026-12-30):** 410 moves, 408 presentations, 62 conditions, 54 undefined learnset moves.
  Battle suite 778/778 (MoveBehavior 176/176, HitControl 4/4, `MoveLockReasons` 1/1),
  `UI.Battle.Presentation.Adapter` 5/5, MoveSweep 226 PASS / 1 NOTE / 0 FAIL / 0 FAULT (11 non-charge
  moves; `Fly`/`Bounce` excluded due to known 1-turn charge sweep false FAILs), Python 204/204
  (`SourceData/Battle/tests` 143/143, `Tools/MoveSweep/tests` 61/61).
- Tests: `BattleHitControlRuleTests.cpp`, `BattleMoveBehaviorIdentificationTests.cpp`,
  `BattleMoveBehaviorLockOnTests.cpp`, `BattleMoveBehaviorMagnetRiseTests.cpp`,
  `BattleMoveBehaviorTelekinesisTests.cpp`, `BattleMoveBehaviorGravityTests.cpp`,
  `test_dex_part2_hit_control.py`.

**Batch 28 facts (guards and next-move states, 2026-12-30):**
- 9 moves (`Move.Rage`, `Move.DestinyBond`, `Move.Endure`, `Move.QuickGuard`, `Move.WideGuard`, `Move.Charge`,
  `Move.LuckyChant`, `Move.Grudge`, `Move.LaserFocus`) and 9 conditions: canonical volatiles `Condition.Endure` (22) and
  `Condition.LaserFocus` (23), canonical side conditions `Condition.QuickGuard` (26), `Condition.WideGuard` (27), and
  `Condition.LuckyChant` (28), and plain marker volatiles `Condition.Rage`, `Condition.DestinyBond`, `Condition.Grudge`,
  and `Condition.Charge`. No new effect kind, move flag, move trait, or event type.
- **Shared stall chain:** `Condition.Protect` holds the consecutive-use counter; `Endure`, `QuickGuard`, and `WideGuard`
  suppress its `BeforeHit` phase (leaving `EndTurn` active). `ApplyProtectionBreaking` now checks
  `IsVolatileActiveForPhase(Protect, BeforeHit)` so Feint does not break `Endure` or a suppressed counter; Feint breaks
  `QuickGuard` and `WideGuard` and emits `FieldEffectChanged` on the side. `QuickGuard`/`WideGuard` fail when acting last
  and raise the stall chain without rolling.
- **Endure:** survives direct move hits (including OHKO and multi-hit) at 1 HP; runs first in `ApplyHpDelta` (before False
  Swipe, Sturdy, and Focus Sash). Indirect damage still KOs.
- **Rage & Grudge & Destiny Bond:** `ClearPreMoveVolatiles` clears `Rage` and `Grudge`. `DestinyBond` clears on commit of
  any other move or on abort; consecutive `DestinyBond` fails and removes it. Simultaneous last-Pokemon KO via
  `DestinyBond` keeps `Defeat`/`SimultaneousFaint`. `Grudge` empties the knocking-out move's PP to 0.
- **Charge & Laser Focus:** `Charge` grants +1 Sp. Def and 2x Electric power, cleared after the next move of any type
  (Gen VII). `LaserFocus` lasts 2 turns (refreshable), forces `Always` crit (still blocked by Battle/Shell Armor and
  `LuckyChant`), and is copied with its canonical trigger by Psych Up, Transform, and Imposter.
- **Baton Pass note for Batch 32:** `Condition.LaserFocus` passes by Baton Pass; `Rage`, `DestinyBond`, `Grudge`,
  `Charge`, and `Endure` do not; `QuickGuard`, `WideGuard`, and `LuckyChant` are side conditions.
- **Counts (2026-12-30):** 419 moves, 417 presentations, 71 conditions, 45 undefined learnset moves.
  Battle suite 791/791 (MoveBehavior 184/184, GuardsAndStates 2/2, MoveBehavior.GuardsAndStates 8/8), forced-Unity build
  succeeded, MoveSweep 96 PASS / 2 NOTE / 0 FAIL / 0 FAULT, Python 205/205 (255 subtests).
- Tests: `BattleGuardsAndStatesRuleTests.cpp`, `BattleMoveBehaviorRageDestinyGrudgeTests.cpp`,
  `BattleMoveBehaviorChargeLaserFocusTests.cpp`, `BattleMoveBehaviorGuardsEndureTests.cpp`,
  `test_dex_part2_guards_and_states.py`.

**Batch 29 facts (sleep and countdowns, 2026-12-30):**
- 6 moves (`Move.Curse`, `Move.Nightmare`, `Move.Uproar`, `Move.Yawn`, `Move.PerishSong`, `Move.Snore`) and 5 canonical
  volatile conditions (`Condition.Curse` 24, `Condition.Nightmare` 25, `Condition.Yawn` 26, `Condition.PerishSong` 27,
  `Condition.Uproar` 28; EndTurn orders 12, 11, 23, 24, 28, all `bDecrementDurationBeforeEffect = false`).
- New contracts: `EBattleMoveEffectKind::Curse`/`PerishSong`, `EBattleMoveUseRule::UserAsleep`,
  `EBattleMoveTraits::UsableWhileAsleep`/`UproarLock`, `EBattleMajorStatusPreventionReason::Uproar`.
- **Curse:** Dynamic target resolution (`Self` for non-Ghost users, `SelectedOtherBattler` for Ghost users) across
  `BattleEngineQueueBoundary.cpp` and `BattleEngineSnapshots.cpp` (`ProjectMove`); Ghost Curse pays half max HP as an HP
  cost (bypasses Magic Guard, can faint user) and deals 1/4 max HP residual.
- **Nightmare & Yawn:** `Nightmare` requires a sleeping target and clears whenever Sleep is cured/woken across all
  Sleep-cure sites; `Yawn` fails on a major status, Electric Terrain, or Safeguard and resolves Sleep at EndTurn order 23
  (with `Insomnia`/`VitalSpirit`/`LeafGuard` activation recorded on `EBattleTriggerPhase::AfterHit`). Uproar and Misty
  Terrain stop only that Sleep; a Safeguard raised after Yawn landed does not stop it.
- **Perish Song:** `Field` + `Sound` + `BypassesSubstitute`; Gen VII Soundproof blocks user's own use while Mold Breaker
  ignores opposing Soundproof; EndTurn order 24 batches simultaneous faints and preserves `Defeat`/`SimultaneousFaint`.
- **Uproar & Snore:** `Uproar` locks for 3 turns via `Condition.Uproar` (no final-turn confusion; interrupted turns clear
  at EndTurn order 28), wakes active sleepers each time it hits (never at end of turn), and blocks Sleep. `Snore` uses
  `UserAsleep` + `UsableWhileAsleep`, and the opponent AI scores it 0 while its user is awake.
- **Baton Pass note for Batch 32:** `Condition.Curse` and `Condition.PerishSong` pass by Baton Pass; `Condition.Nightmare`,
  `Condition.Yawn`, and `Condition.Uproar` do not.
- **Counts (2026-12-30):** 425 moves, 423 presentations, 76 conditions, 39 undefined learnset moves.
  Battle suite 794/794 (MoveBehavior 188/188, SleepAndCountdowns 2/2, MoveBehavior.SleepAndCountdowns 4/4, C07C 8/8,
  MoveUseRule 3/3), forced-Unity build succeeded, MoveSweep 162 PASS / 1 NOTE / 0 FAIL / 0 FAULT, Python 209/209
  (SourceData 147/147, MoveSweep 62/62).
- Tests: `BattleSleepAndCountdownsRuleTests.cpp`, `BattleMoveBehaviorCurseTests.cpp`,
  `BattleMoveBehaviorNightmareYawnTests.cpp`, `BattleMoveBehaviorPerishSongTests.cpp`,
  `BattleMoveBehaviorUproarSnoreTests.cpp`, `test_dex_part2_sleep_and_countdowns.py`.

**Batch 30 facts (types and Abilities, 2026-12-30):**
- 9 moves (`Move.Soak`, `Move.ReflectType`, `Move.Synchronoise`, `Move.Conversion`, `Move.Conversion2`,
  `Move.Camouflage`, `Move.WorrySeed`, `Move.GastroAcid`, `Move.RolePlay`), 0 new conditions.
- New contracts: `EBattleMoveEffectKind` 39–46 (`ChangeTargetType`, `CopyTargetTypes`, `ChangeUserTypeToFirstMove`,
  `ChangeUserTypeToResistLastMove`, `ChangeUserTypeByTerrain`, `SetTargetAbilityToInsomnia`, `SuppressTargetAbility`,
  `CopyTargetAbility`), `EBattleMoveEffectFlags::RequiresSharedTypeWithUser` (bit 30), and `EBattleEventType` 65–67
  (`TypeChanged`, `AbilityChanged`, `AbilitySuppressed`; added to `IsKnownEventType` and `BattleTurnHistory::IsMoveChange`).
- **Types:** `FBattleBattlerState::OverriddenTypes` (`TOptional<FBattleOverriddenTypes>`) stores runtime base-type
  overrides, validated in `BattleState.cpp`, reset in `ResetFieldForm()`, copied by `Transform`, included in checkpoint
  and pre-move identity checks, and read before `BurnedUp`/`Roost` inside `FBattleEffectiveTypes::Resolve`. Type-change
  moves clear `Condition.BurnedUp` via `BattleTypeLoss::ClearMarker`. `Camouflage` without terrain is always `Normal`.
  `Conversion 2` uses `Rule.Move.Conversion2Type` when more than one candidate type resists or is immune.
  `Synchronoise` checks `RequiresSharedTypeWithUser` in `BattleEffectExecutorDamageRules.cpp` and
  `BattleOpponentMoveUsability.cpp`.
- **Abilities:** `GastroAcid` is the first writer of `bAbilitySuppressed` (Gen VII `cantsuppress` list in
  `BattleTypeAndAbilityRules.cpp`), clears `FlashFireCharge.bCharged`, and re-registers hooks as suppressed.
  `WorrySeed` replaces target's Ability with `Ability.Insomnia`, wakes sleeping targets, and clears `Condition.Nightmare`.
  `RolePlay` replaces user's Ability with target's (Gen VII `failroleplay` list; does not fire entry effects when the
  user is already suppressed). `BattleEngineMoveEffects.cpp` now runs a general post-move loop for any active battler
  whose `AbilityId` changed: reveals non-Transform changes (and Role Play's source target) and runs entry abilities /
  `TryCureBeforeItemOrAction` when unsuppressed. `TryResolveAbilityEntries` always runs `TryRecheckBerriesAfterUnnerve`.
- **Baton Pass note for Batch 32:** `GastroAcid` (`bAbilitySuppressed`) passes by Baton Pass; type overrides (`Soak`,
  `ReflectType`, `Conversion`, `Conversion2`, `Camouflage`) and Ability changes (`WorrySeed`, `RolePlay`) do not.
- **Pre-existing test fix:** `BattleCanonicalDoubleIntegrationTests.cpp:332` held a dangling pointer into a temporary
  `FBattleSnapshot` returned by value; fixed by keeping `RefreshSnapshot` in a local variable.
- **Counts (2026-12-30):** 434 moves, 432 presentations, 76 conditions, 30 undefined learnset moves.
  Battle suite 801/801 (MoveBehavior 190/190, TypesAndAbilities 2/2, MoveBehavior.TypesAndAbilities 2/2, TurnHistory
  8/8, OpponentPolicy 1/1), forced-Unity build succeeded, MoveSweep 72 PASS / 0 NOTE / 0 FAIL / 0 FAULT, Python 213/213 (SourceData 150/150,
  MoveSweep 63/63).
- Tests: `BattleTypeAndAbilityRuleTests.cpp`, `BattleMoveBehaviorTypeChangeTests.cpp`,
  `BattleMoveBehaviorAbilityChangeTests.cpp`, `test_dex_part2_types_and_abilities.py`.

**Order after Batch 25:** 26 onward; hold 33 until more Berries exist.
