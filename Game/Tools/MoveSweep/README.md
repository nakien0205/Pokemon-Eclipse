# Move interaction sweep

Checks a new or changed move against every *kind* of interaction, not every species. Each
interaction class (type effectiveness, an ability, a held item, a battle state) gets one
representative case picked from the catalog, so the case count grows with mechanics, not with
the number of Pokemon.

No PIE: the engine runs headless through Automation.

## Files

| File | Responsibility |
| --- | --- |
| `move_sweep_catalog.py` | Loads the catalog and the ability/item ids engine C++ implements. |
| `move_sweep_move_facts.py` | Derives a move's interaction facts (type, contact, secondary effects, ...). |
| `move_sweep_rules.py` | The interaction-class registry: which abilities, items, and states change a move. |
| `move_sweep_plan.py` | Picks representatives and writes `out/plan.json` (CLI). |
| `move_sweep_compare.py` | Judges every engine run against its check and the oracle; writes `out/report.md`. |
| `Invoke-MoveSweep.ps1` | One command: plan, oracle, engine, report. |
| `tests/test_move_sweep.py` | Planner and comparer contracts. |
| `oracle/damage_oracle.mjs` | Predicts every damage case with `@smogon/calc`; writes `out/oracle.json`. |
| `oracle/package.json` | Pins `@smogon/calc` 0.12.0 (MIT). Dev tool only; never packaged with the game. |
| `Game/Source/PokemonSolarus/Private/Tests/BattleMoveSweep*` | Engine runner: plays every case and writes `out/engine.json`. |

`out/` and `oracle/node_modules/` are generated and git-ignored.

## Use

After importing new moves into the Unreal DataTables (the engine reads those, not the JSON):

```
Game/Tools/MoveSweep/Invoke-MoveSweep.ps1 -Changed                 # moves changed since git HEAD
Game/Tools/MoveSweep/Invoke-MoveSweep.ps1 -Moves Move.Earthquake -SkipBuild
```

It installs the oracle on first use, builds unless `-SkipBuild`, and exits 0 when no case is
FAIL or FAULT. Read `out/report.md`; it lists only the cases that did not pass.

| Verdict | Meaning |
| --- | --- |
| PASS | The engine did what the check expects (damage equals the oracle at the forced roll). |
| FAIL | It did not: a bug in the move or the engine. |
| GAP | It did not, and the case needs an ability or item the engine has no rule for yet. |
| FAULT | The run broke: could not run (move not imported?), state out of range, replay differs. |
| NOTE | Not observable (for example, the hit is too weak to test Sturdy). |

Single steps: `python move_sweep_plan.py Move.X --summary` (preview the plan),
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
- Breakable defender abilities are paired with a Mold Breaker attacker.
- Items and states use the neutral baseline attacker and defender.
- Knockout checks (Sturdy, Focus Sash) use the frailest suitable target and a +6 attacker.
- Contact-ability checks use an attacker that can receive the status (no Electric attacker
  against Static, no Limber, and so on).
- Damage cases run at the lowest and highest damage roll.

A case marked "engine has no rule" names an ability or item the engine does not implement yet.
Expect it to differ from the oracle until it is implemented.

## Keeping it complete

The planner reports every catalog ability or held item that has no rule in
`move_sweep_rules.py` and is not listed as neutral. When new abilities or items are added, give
each one a rule or mark it neutral. Known limits are listed in `BLIND_SPOTS` (for example,
Soundproof needs a Sound move flag the data does not have yet).

## Oracle rules

The calculator gets the catalog's base stats, types, and move power/type/category as overrides.
It runs Gen IX mechanics by default, because the engine keeps Gen IX rules for mechanics it
already had. Use `--gen 7` to compare against Gen VII.
