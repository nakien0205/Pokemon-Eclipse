# Move interaction sweep

Checks a new or changed move against every *kind* of interaction, not every species. Each
interaction class (type effectiveness, an ability, a held item, a battle state) gets one
representative case picked from the catalog, so the case count grows with mechanics, not with
the number of Pokemon. It can also check held items directly (`-Items`).

No PIE: the engine runs headless through Automation.

## Files

| File | Responsibility |
| --- | --- |
| `move_sweep_catalog.py` | Loads the catalog and the ability/item ids engine C++ implements. |
| `move_sweep_move_facts.py` | Derives a move's interaction facts (type, contact, secondary effects, ...). |
| `move_sweep_rules.py` | The interaction-class registry: which abilities, items, and states change a move. |
| `move_sweep_representatives.py` | Picks the species and abilities that stand for an interaction class. |
| `move_sweep_case.py` | The record of one planned run and the setup the engine runner reads from it. |
| `move_sweep_plan.py` | Plans each move's cases and writes `out/plan.json` (CLI). |
| `move_sweep_item_plan.py` | Plans the direct held-item checks: which moves each item meets. |
| `move_sweep_item_checks.py` | Judges the direct held-item checks. |
| `move_sweep_compare.py` | Judges every engine run against its check and the oracle; writes `out/report.md`. |
| `Invoke-MoveSweep.ps1` | One command: plan, oracle, engine, report. |
| `tests/test_move_sweep.py` | Planner and comparer contracts. |
| `tests/test_move_sweep_items.py` | Held-item planner, command, and judge contracts. |
| `oracle/damage_oracle.mjs` | Predicts every damage case with `@smogon/calc`; writes `out/oracle.json`. |
| `oracle/package.json` | Pins `@smogon/calc` 0.12.0 (MIT). Dev tool only; never packaged with the game. |
| `Game/Source/PokemonSolarus/Private/Tests/BattleMoveSweep*` | Engine runner: plays every case and writes `out/engine.json`. |

`out/` and `oracle/node_modules/` are generated and git-ignored.

## Use

After importing new moves into the Unreal DataTables (the engine reads those, not the JSON):

```
Game/Tools/MoveSweep/Invoke-MoveSweep.ps1 -Changed                 # moves and held items changed since git HEAD
Game/Tools/MoveSweep/Invoke-MoveSweep.ps1 -Moves Move.Earthquake -SkipBuild
Game/Tools/MoveSweep/Invoke-MoveSweep.ps1 -Items Item.Charcoal,Item.LifeOrb -SkipBuild   # or -Items All
```

It installs the oracle on first use, builds unless `-SkipBuild`, and exits 0 when no case is
FAIL or FAULT. Read `out/report.md`; for moves it lists only the cases that did not pass, for items every case.
`-Moves`, `-Items`, and `-Changed` add up. `-All` means every move.

| Verdict | Meaning |
| --- | --- |
| PASS | The engine did what the check expects (damage equals the oracle at the forced roll). |
| FAIL | It did not: a bug in the move or the engine. |
| GAP | It did not, and the case needs an ability or item the engine has no rule for yet. |
| FAULT | The run broke: could not run (move not imported?), state out of range, replay differs. |
| NOTE | Not observable (for example, the hit is too weak to test Sturdy). |

Single steps: `python move_sweep_plan.py Move.X --summary` (preview the plan; add `--out DIR` to keep
`out/plan.json`),
`node oracle/damage_oracle.mjs`, the Automation test `PokemonSolarus.Battle.MoveSweep.Plan`,
`python move_sweep_compare.py`.

The engine runner plays each case twice with forced dice (damage roll draw 0 = 100%, 15 = 85%;
critical on draw 0; secondary and contact-ability rolls hit or miss per case). A setup state
(Substitute, Reflect, weather, terrain, Fly) comes from the target's faster setup move on turn 1.

## How representatives are chosen

- Type buckets: for each effectiveness value (0x to 4x) the bulkiest species whose ability does
  not interact with the move.
- Abilities: one holder of the ability, preferring one where the interaction is visible (not
  masked by a type immunity; Filter needs a super-effective target).
- Abilities: holders whose type lets the move's effect land come first (no Grass holder
  against powder, no Fire holder against burn, no holder the move's type cannot affect).
- Breakable defender abilities are paired with a Mold Breaker attacker. Against a holder that
  cures the condition at once (`CURE_ABILITIES`), the check is `landed_then_cured`; a variant
  that needs the effect is skipped when every holder's type blocks it.
- The opponent's idle move is Harden, or Agility when the move lowers Defense or has negative
  priority (it would strike after Harden raised Defense).
- A Poison-user-never-misses move (Toxic) uses a non-Poison attacker.
- Items and states use the neutral baseline attacker and defender; Expert Belt gets a target weak to the move.
- Knockout checks (Sturdy, Focus Sash) use the frailest suitable target and a +6 attacker.
  They skip multi-hit moves (later hits knock out) and judge the move's own damage, so a later
  confusion self-hit does not count. The oracle doubles damage for Minimize-punishing moves
  against a minimized target (@smogon/calc does not model it).
- Poison Touch and Stench cases use a target the added effect can land on; an added-effect or
  Aftermath case whose hit gives the wrong knockout state is a NOTE.
- Abilities that change their holder's own stats use the check `ability_stat_change`: it sums only
  the stage changes the ability itself published and compares their direction with
  `ABILITY_STAT_CHANGES`. Moxie gets a frail target with a benched replacement
  (`opponent_reserve`), because a knockout that ends the battle gives no boost.
- Contact-ability checks use an attacker that can receive the status (no Electric attacker
  against Static, no Limber, and so on).
- Damage cases run at the lowest and highest damage roll.

A case marked "engine has no rule" names an ability or item the engine does not implement yet.
Expect it to differ from the oracle until it is implemented.

## Held-item checks

`-Items` gives each item a few plain moves (one hit, no charge, no variable power): the moves that must
trigger it and one that must not. A damage item needs only its rule in `move_sweep_rules.py`: the moves the
rule applies to must be raised, and the nearest plain move outside it must not. The oracle also predicts each
hit without the item, so a boost that does not show is never a PASS. Items that react to something (Focus
Sash, Air Balloon, Berries) and Life Orb's HP cost have their own cases in `move_sweep_item_plan.py`, which
check that the item worked and was used up. The per-move `SitrusBerry` and `LifeOrb` cases check damage only.

- No battler in these cases has an ability that changes items (Magic Guard, Sticky Hold, Harvest, ...).
- `UNCHECKED_ITEMS` lists items one short turn cannot show (end of turn, turn order, hazards) with the test
  that covers them. The report repeats the list; naming only such items is an error, not a pass.
- Choice lock, item swap or theft, and effects over several turns belong in MoveBehavior or engine tests.
- `-Changed` sees items added or edited in `items.json`. Item behavior lives in C++, so after changing an
  item's rule, name the item.

## Keeping it complete

The planner reports every catalog ability or held item that has no rule in
`move_sweep_rules.py` and is not listed as neutral. When new abilities or items are added, give
each one a rule or mark it neutral; a held item also needs cases or an `UNCHECKED_ITEMS` entry. Known limits are listed in `BLIND_SPOTS` (for example,
Wonder Skin sets an accuracy the forced hit and miss draws cannot show).

- `state.protect` applies only to moves carrying `BlockedByProtect` (so `Move.PsychUp`, which bypasses Protect, is not flagged).
- `Venom Drench` poisons non-Immunity defenders by default (`POISONPROOF_ABILITIES`), checks `state.healthy_target` (`move_fails`), and `Rototiller` picks a grounded Grass-type defender for its `baseline` case.
- Stockpile spenders (`Spit Up`, `Swallow`) are skipped because they require Stockpile first; they are proven in `MoveBehavior.Stockpile`.
- Charge moves give false FAILs, because every case is one turn: Dig and Dive never land their hit, nor does
  Solar Beam outside sun. Check those with MoveBehavior tests instead.

Three more false FAILs come from the setup: item swaps (no case gives both sides an item), forced
switches (the target has no reserve), and fixed or level damage
against Sturdy or Focus Sash (the hit cannot knock out).

Moves that depend on turn timing (Batch 24):

- Fake Out gives six false FAILs (Substitute, Fly, Dig, Dive, and Reflect twice): its priority is higher than the
  opponent's setup move, so the setup is not there yet.
- Sucker Punch skips every case in which the target acts first, and its target attacks with Swift.
- Counter and Mirror Coat have no cases, because they need a hit to return.
- Fury Cutter, Rollout, and Pursuit are checked at their base power only. Crash damage and Focus Punch's lost focus are
  not checked. `MoveBehavior.*` covers all of these.

Batch 25: every Endeavor user starts at a third of its HP, because the move fails unless the target has more. Teleport
has no cases, because the sweep's battles are trainer battles. The oracle answers 0 for Endeavor and Psywave, so the report
works their damage out itself. Skull Bash is a charge move. `MoveBehavior.*` covers all of these.

The sweep cannot judge Transform: it deals no damage and replaces the user, which the plan and the
oracle do not model. `MoveBehavior.Transform.*` covers it. No case uses an Imposter holder as an
ordinary battler, because it would transform on entry.

A sweep of every contact move (2026-12-24) added these:
Encore and Disable strike before the target has used a move; Thunder, Fire, and Ice Fang have two added
effects, and the check for one sees the other; Oblivious ignores Intimidate in the oracle's Gen IX rules but
not in the engine's Gen VII ones; and Vice Grip is a FAULT, because the calculator spells it Vise Grip.

One more comes from the state cases: a positive-priority move (Quick Attack, Mach Punch) strikes
before the target sets up its Substitute, Reflect, Fly, Dig, Dive, or weather. A move that reaches a flying
target by rule (Gust, Sky Uppercut, Smack Down) has no Fly case; `MoveBehavior.SemiInvulnerable.*` covers it.

The sweep proves little about moves that deal no damage (healing, cures, Haze, Aqua Ring, Ingrain, the sports themselves):
the user starts at full HP and every case is one turn. Their proof is `MoveBehavior.Healing`, `StatusCure`, `Roost`,
`ResidualHealing`, and `FieldPower`. The `water_sport` and `mud_sport` cases do check Fire and Electric moves; the calculator
does not model the sports, so the oracle scales the move's power itself.

Four rules of Batch 23 do not show in a one-turn single battle: Flame Burst's splash, Clear Smog's reset, Smack Down's
grounding, and Burn Up's lost type. Fell Stinger's boost is not checked either, and Twineedle has no Lum Berry case (its
second hit can poison again after the berry is eaten). Their proof is
`MoveBehavior.SplashDamage`, `ClearSmog`, `SmackDown`, `BurnUp`, and `DamageRule` (FellStinger, Twineedle). The sweep does check the
damage of all fifteen moves. Burn Up is only given to Fire types, because it fails for
every other user. Dream Eater's target starts asleep, and cases that need it awake or with another status are
left out.

## Oracle rules

The calculator gets the catalog's base stats, types, and move power/type/category as overrides.
It runs Gen IX mechanics by default, because the engine keeps Gen IX rules for mechanics it
already had. Use `--gen 7` to compare against Gen VII.

For Gyro Ball and Electro Ball the oracle uses the Speeds the engine runner gives both sides (100
against 50, or 50 against 200 when the opponent acts first), not the species' own. Payback and an
Analytic attacker get the same Speeds, because the calculator reads the turn order from them (a
negative-priority move counts as acting last). No case damages either side before the move or plays an earlier turn, so
Assurance, Revenge, Avalanche, Stomping Tantrum, and Retaliate are only checked undoubled;
`MoveBehavior.TurnHistory.*` covers the doubled power.
Magnitude is always rolled as 70 power (draw 50); `MoveBehavior.Magnitude.*` covers the other powers. The calculator
returns 0 for Sheer Cold, as for every one-hit knockout, so its cases check the knockout instead.
