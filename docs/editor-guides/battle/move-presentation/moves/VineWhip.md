# Vine Whip

- **Move:** `Move.VineWhip` (Grass, Physical)
- **Status:** built for both sides; owner accepted in PIE (2026-12-08).
- **Style:** Gen 8 Vine Whip, by the owner's request (it replaced an earlier
  USUM-style version in which the vines flew from the user). The whole move
  plays at the target.
- **Camera family:** listed under Contact (`../families/contact.md`), but a single target shot with no attacker shot or lunge.
  **VFX family:** Bind (whip).
- **Length:** 1.8 s (`DurationSeconds` on both presenter entries).

## Camera

Each side cuts from the main camera to its target camera with no blend,
holds it for the whole move, and returns to the main camera.

| Side | Camera | Location | Look at | FOV |
| --- | --- | --- | --- | --- |
| Player | `BattleVineWhipTargetCamera` | (-640, 325, 300) | (600, 490, 215) | 45 |
| Opponent | `BattleVineWhipTargetCamera_Opponent` | (-1980, 325, 360) | (-620, -310, 250) | 42 |

- **Player:** the opponent's front, from the player's side of the field.
- **Opponent:** the player's Pokemon from behind, with its whole card in
  frame.

## VFX

| Asset | Role |
| --- | --- |
| `/Game/VFX/Moves/VineWhip/NS_VineWhip` | In front of the target: on each side a ground crack, a torn hole, the vine, and flying dirt clods |
| `/Game/VFX/Moves/VineWhip/NS_VineWhipImpact` | Over the target: the impact splash, a shock ring, and shards |
| `/Game/VFX/Moves/VineWhip/M_VineWhip` | The vines' palette (dim forest green, the owner's pick): Outline/Body/Core colours, Brightness |
| `/Game/VFX/Moves/VineWhip/MI_VineWhipEarth` | The crack, holes, and clods palette |
| `/Game/VFX/Moves/VineWhip/MI_VineWhipFlash` | The impact palette, kept bright: the impact is the brightest moment |
| `/Game/VFX/Moves/VineWhip/T_VineWhip_Sheet` | Generated pixel shapes: 10 vine frames each way, crack, hole back and front, clod, splash, shards, ring |

Timeline in the 1.8 s effect:

| Time | Phase | What plays |
| --- | --- | --- |
| 0.05-0.30 s | Announce | The ground cracks on both sides of the target |
| 0.30-0.52 s | Anticipation | The holes tear open, clods fly, and the vines sprout and grow tall |
| 0.52-0.72 s | Anticipation | Both vines coil back |
| 0.72-0.80 s | Release | Both vines swing over and strike the target together |
| 0.80-1.05 s | Impact | The splash (the brightest moment, 0.80-0.91 s), shock ring, and shards |
| 0.86-1.30 s | Return | The vines follow through, recoil, and sink back into the holes |
| 1.40-1.55 s | Return | The holes close; nothing is left by 1.55 s |

The vines are hand-posed frames, not simulated particles: each vine emitter
picks its sheet frame from the shared timeline, so the frame times are the
`VINE_FRAMES` table in the systems script.

## Placement

Outliner folder `BattleMoveVFX/VineWhip` in FoundationMap. Both effect actors
face their target camera (yaw only).

- `BattleVineWhip` / `BattleVineWhip_Opponent`: the holes belong on the floor
  70 units in front of the target, toward the camera. The actor sits on the
  line from the camera to that floor point, 62% of the way (`VINE_DEPTH`).
- `BattleVineWhipImpact` / `BattleVineWhipImpact_Opponent`: on the line from
  the camera to the target's middle (225 units above its slot), 58% of the way
  (`IMPACT_DEPTH`).

Moving an actor along its camera line keeps it in the same place on screen,
and the systems are sized for these depths, so the camera sees the effect on
the floor beside the target. Being nearer the camera keeps the camera-facing
sprites out of the floor and draws the splash over the vines and the vines
over the target. Moving an actor off its camera line, or changing a depth
without rescaling the systems, changes the framing.

## Scripts

`Game/Tools/BattleVFX/VineWhip/`, in order:

1. `generate_vine_whip_sheet.py` draws the shape sheet; the vine poses are
   its `VINE_FRAMES` control points.
2. `build_vine_whip_material.py` builds `M_VineWhip` and both palette
   instances.
3. `build_vine_whip_systems.py` builds both Niagara systems (full editor only).
   Timing, sizes, and layout are in its tables.
4. `place_vine_whip_in_foundation.py` places both sides' actors and cameras and
   the two presenter entries. Camera values and depths are constants at its
   top.

Rerunning a script overwrites manual edits to what it generates.
