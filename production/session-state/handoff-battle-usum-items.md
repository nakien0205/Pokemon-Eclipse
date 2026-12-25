# Handoff: Battle engine toward USUM — item batches

**Written:** 2026-12-25. Owner decisions, import steps, and gotchas are shared with
`handoff-battle-usum-moves.md`; this file holds only what is specific to items.

## State

| Batch | Content | Status |
|---|---|---|
| 1 | 42 held items that only raise damage: 17 type boosters, 17 Plates, 5 Incenses, Muscle Band, Wise Glasses, Expert Belt | Complete (automated checks, 2026-12-25); not owner-accepted |

The catalog has 51 held items, 1 capture item, and 4 Bag items.

## Batch 1 facts

- Gen VII values: type items 1.2x power (4915/4096), Muscle Band and Wise Glasses 1.1x power (4505/4096), Expert Belt
  1.2x final damage on super-effective hits. Gen VII has no Fairy booster except the Pixie Plate.
- The rules are one table, `BattleItemDamageBoost.cpp`. All of them share the kind `EBattleHeldItemRuleKind::DamageBoost`.
  `BattleEffectExecutorItemDamageBoost.cpp` applies them: power items after the user's Ability (so Technician
  reads the unboosted power) and before Helping Hand and terrain; Expert Belt after type effectiveness.
- The boosts are silent: no event, no reveal, no battle text. Struggle gets Muscle Band only.
- A hook name now comes from the item ID, not from the rule kind.
- Import with `C10B_IMPORT_PROFILE=held_items` (only `items`).
- Results: Battle suite 670 tests: 668 passed, and the 2 failures were a rounding tolerance in the new tests, fixed and
  passing in a focused run. Sweep of 18 moves (one per type, every new item): 1597 PASS, 8 NOTE, 2 FAIL. Both FAILs are
  Ice Beam's freeze in sun, the tester limit named in the MoveSweep README. Python: SourceData 108, MoveSweep 22.

## Adding a damage-boost item

One row in `BattleItemDamageBoost.cpp`, one in `items.json`, and one in `move_sweep_rules.py`
(`TYPE_BOOST_ITEMS` for a type item). The table tests pick it up.

## Not reachable in play yet

The debug menu starts every Pokemon without an item (`BattleDebugNextBattleSelection.cpp`), so only tests use
held items picked by name.

## Next (owner chooses; nothing is approved)

- Choice Specs and Choice Scarf: share Choice Band's move lock, which names Choice Band in about five places.
- Species items: Light Ball, Thick Club, Lucky Punch, Stick, Metal Powder, Quick Powder. Eviolite needs evolution data.
- Berries: status cures, type-resist, and pinch Berries. Add each to `FBattleItemRules::IsBerry` (Unnerve, Harvest).
- Defense and recovery: Assault Vest, Rocky Helmet, Black Sludge, Shell Bell, Big Root.
- Duration items: weather rocks, Light Clay, Terrain Extender, Grip Claw.
