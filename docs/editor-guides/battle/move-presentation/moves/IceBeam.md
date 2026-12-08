# Ice Beam

- **Move:** `Move.IceBeam` (Ice, Special)
- **Status:** built for both sides; owner PIE pass on 2026-12-05.
- **Camera family:** Ranged (`../families/ranged.md`). **VFX family:** Beam.
- **Length:** 3.2 s (`DurationSeconds` on both presenter entries).

## Camera

Both sides cut from the attacker camera to the target camera at 1.5 s, with
no blend.

| Side | Shot | Camera | Location | Look at | FOV |
| --- | --- | --- | --- | --- | --- |
| Player | Attacker, 0 s | `BattleIceBeamCamera` | (-1000, 50, 520) | 45% from the mouth to the target | 55 |
| Player | Target, 1.5 s | `BattleIceBeamTargetCamera` | (-640, 325, 300) | (600, 490, 215) | 45 |
| Opponent | Attacker, 0 s | `BattleIceBeamCamera_Opponent` | (-480, 230, 240) | (600, 490, 215) | 50 |
| Opponent | Target, 1.5 s | `BattleIceBeamTargetCamera_Opponent` | (-1980, 325, 360) | (-620, -310, 250) | 42 |

- **Player:** over the attacker's shoulder as the beam crosses to the
  opponent, then the opponent's front as the beam arrives from the left.
- **Opponent:** the opponent's front as the beam leaves toward the left of the
  screen, then the player's Pokemon from behind as the beam arrives from the
  right. The beam passes behind the player's card, and the burst plays in
  front of it.

## VFX

| Asset | Role |
| --- | --- |
| `/Game/VFX/Moves/IceBeam/NS_IceBeam` | Muzzle crystal, beam ribbon, streaks, shards |
| `/Game/VFX/Moves/IceBeam/NS_IceBeamImpact` | Burst on the target: sparkles, frost crystals, shards |
| `/Game/VFX/Moves/IceBeam/M_IceBeam` | Palette: Outline/Body/Core colours, Brightness |
| `/Game/VFX/Moves/IceBeam/T_IceBeam_Sheet` | Generated pixel shapes |

Timeline in the 3.2 s effect: the muzzle crystal starts at about 0.1 s, the
beam fires from about 0.38 s to 2.5 s, and the impact plays from about 0.77 s
to 2.75 s. Beam particles travel about 1000 units before they fade.

## Placement

Outliner folder `BattleMoveVFX/IceBeam` in FoundationMap:

- **Player:** `BattleIceBeam` starts at the Flamethrower mouth point
  `BattleFlamethrowerFlame` and aims at the opponent; `BattleIceBeamImpact`
  sits 70 units in front of the opponent, toward the mouth.
- **Opponent:** `BattleIceBeam_Opponent` starts on the opponent's sight line
  from its attacker camera, moved toward that camera until the beam spans
  1000 units, so it stays on the opponent's mouth on screen.
  `BattleIceBeamImpact_Opponent` sits 70 units in front of the player's
  Pokemon, toward the target camera.

## Scripts

`Game/Tools/BattleVFX/IceBeam/`, in order:

1. `generate_ice_beam_sheet.py` draws the shape sheet.
2. `build_ice_beam_material.py` builds `M_IceBeam`.
3. `build_ice_beam_systems.py` builds both Niagara systems (full editor only).
   Emitter timing, size, and speed are in its `EMITTERS` table.
4. `place_ice_beam_in_foundation.py` places both sides' actors and cameras and
   the two presenter entries. Camera values and the cut time are constants at
   its top.

Rerunning a script overwrites manual edits to what it generates.
