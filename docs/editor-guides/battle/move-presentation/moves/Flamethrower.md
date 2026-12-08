# Flamethrower

- **Move:** `Move.Flamethrower` (Fire, Special)
- **Status:** built for the player side only, as a single shot. No opponent
  entry yet.
- **Camera family:** Ranged (`../families/ranged.md`). **VFX family:** Stream.
- **Length:** 5.4 s (`DurationSeconds` on the presenter entry).

## Camera

One shot: `BattleEffectCamera` at (-610, 190, 460). The Ranged two-shot
sequence (Attacker, then Target) is not applied yet; `IceBeam.md` has the
placed Ranged cameras to start from.

## VFX

| Asset | Role |
| --- | --- |
| `/Game/VFX/Moves/Flamethrower/NS_FlamethrowerFlame` | Flame stream from the mouth |
| `/Game/VFX/Moves/Flamethrower/NS_FlamethrowerHole` | The "hole" effect at the mouth, beside the flame |
| `/Game/VFX/Moves/Flamethrower/M_FlameCloud` | Shared toon material layout for move effects |
| `/Game/VFX/Moves/Flamethrower/M_FlamethrowerHole` | Material for the hole effect |
| `/Game/VFX/Moves/Flamethrower/T_FlameCloud_Sheet` | Generated flame puffs |

## Placement

Outliner folder `BattleMoveVFX/Flamethrower` in FoundationMap:
`BattleFlamethrowerHole` and `BattleFlamethrowerFlame`. The owner placed
`BattleFlamethrowerFlame`; it is also the player-side mouth point that other
moves (Ice Beam) start from.

## Scripts

`Game/Tools/BattleVFX/Flamethrower/generate_flame_cloud_sheet.py` draws the
flame sheet. The material, systems, and placement were authored in the editor.
