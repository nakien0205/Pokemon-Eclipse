# Earthquake

- **Move:** `Move.Earthquake` (Ground, Physical; spread move, hits only the
  opponent in a single battle)
- **Status:** built for both sides; owner accepted in PIE (2026-12-09).
- **Camera family:** Quake (`../families/quake.md`). **VFX family:** Quake.
- **Length:** 4.5 s (`DurationSeconds` on both presenter entries; USUM's runs
  about 6 s).

## Camera

The User shot from 0 s, a hard cut to the wide shot at 1.0 s, then a 0.5 s
blend to `BattleMainCamera` at 3.8 s, so the dust and cracks finish fading on
the main view. The view stays on Main when the effect ends.

| Side | Shot | Camera | Location | Look at | FOV |
| --- | --- | --- | --- | --- | --- |
| Player | User, 0 s | `BattleEarthquakeCamera` | (-1700, -420, 330) | (-620, -300, 230) | 55 |
| Player | Quake wide, 1.0 s | `BattleEarthquakeWideCamera` | (-2300, -350, 1500) | (-10, 100, 100) | 55 |
| Opponent | User, 0 s | `BattleEarthquakeCamera_Opponent` | (-480, 230, 240) | (600, 490, 215) | 50 |
| Opponent | Quake wide, 1.0 s | `BattleEarthquakeWideCamera_Opponent` | (-2300, -350, 1500) | (-10, 100, 100) | 55 |
| Both | Main, 3.8 s (0.5 s blend) | `BattleMainCamera` | (as placed) | (as placed) | (as placed) |

- **Player:** behind the user, against a black backdrop for the stomp; then
  high and wide over the field as the crack races left to right. The User
  camera sits further back and lower than the stage's starting Player User
  value, (-1250, -380, 420), so the feet and the stomp ring are in frame.
- **Opponent:** the opponent's front up close for the stomp; then the same
  wide shot with the crack racing right to left. The player stays on the left.
- **Shake:** all four move cameras are `BP_BattleShakeCamera`; each shakes
  while it is the view, counting seconds from when it became the view. Values
  are per placed camera in Details > Camera Shake:

| Camera | Delay | Ramp-up | Peak hold | Fade-out | Start strength | Peak degrees | Roll degrees | Frequency |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| User (both sides) | 0.6 | 0.05 | 0.1 | 0.25 | 1.0 | 1.2 | 0.6 | 18 |
| Wide (both sides) | 0 | 1.0 | 0.6 | 1.4 | 0.25 | 1.5 | 0.8 | 12 |

The User shot jolts at the stomp; the wide shot builds over 1.0-2.0 s, peaks
at 2.0-2.6 s, and is still by 4.0 s.

## VFX

No card motion: the stomp is effect-only.

| Time | Element |
| --- | --- |
| 0.0-1.0 s | Black backdrop behind the user |
| 0.0-0.6 s | Brown dust gathers low at the user's feet |
| 0.6 s | Stomp: ochre shock ring on the ground, dust puffs |
| 1.0 s | Cracked-earth layer fades in over the field floor (drawn by the effect, follows `User.StartTime`) |
| 1.0-2.0 s | Crack line races from the user to the target; debris and dust burst from its front |
| 2.0-2.8 s | Impact under the target: ground burst, shock ring, rock spikes, thrown rocks, large dust burst; the brightest moment |
| 2.8-4.5 s | Rocks fall back, dust cloud lingers; cracks and layer fade from 3.8 s (on Main from 3.8 s) |
| after 4.5 s | Existing hit flash and HP drain |

Palette: Ground (brown, ochre; dust-cloud residue). No full-screen flash.

| Asset (`/Game/VFX/Moves/Earthquake/`) | Role |
| --- | --- |
| `T_Earthquake_Sheet` | 4x2 cells: dust puff, dust cloud, shock ring, rock chunk, rock spike, debris, ground burst, solid square |
| `T_Earthquake_Ground` | Cracked-earth layer; dissolves plate by plate from its edge |
| `T_Earthquake_Crack` | The racing crack; grows from its left (user) end as alpha rises |
| `M_Earthquake` | Sheet, rock palette: rock chunks, spikes, debris |
| `MI_EarthquakeDust` | Tan: dust puffs and clouds |
| `MI_EarthquakeImpact` | Bright ochre (Brightness 1.5): shock rings, ground burst |
| `MI_EarthquakeBackdrop` | Black: backdrop card |
| `M_EarthquakeGround` | Cracked-earth layer palette |
| `M_EarthquakeCrack` | Racing crack palette |
| `NS_EarthquakeBackdrop` | The black card (0-0.98 s) |
| `NS_Earthquake` | At the user's feet: gathering dust, stomp ring, stomp puffs |
| `NS_EarthquakeField` | At the user's feet, toward the target: cracked-earth layer, crack, crack debris and dust, impact burst and ring, rock spikes, thrown rocks, dust burst, lingering dust |

All three systems read `User.StartTime` and `User.LoopDuration` (4.5 s).
Ground sprites lie flat and turn with their actor; dust and spikes stand on
their base so the floor never cuts them.

## Placement

FoundationMap, Outliner folder `BattleMoveVFX/Earthquake`. The opponent's
actors carry the `_Opponent` suffix. The user's feet are the Pokemon card
actors tagged `Battle.Field.PlayerPokemon` and `Battle.Field.OpponentPokemon`
(-620, -310, 0) and (600, 490, 0), 1459 units apart.

| Actor | System | Place |
| --- | --- | --- |
| `BattleEarthquakeBackdrop` | `NS_EarthquakeBackdrop` | On the User camera's line of sight, 1700 units from it, beyond the user: (-18, -233, 174); opponent (1172, 628, 202) |
| `BattleEarthquake` | `NS_Earthquake` | The user's feet, local +X toward the target (yaw 33.3; opponent -146.7) |
| `BattleEarthquakeField` | `NS_EarthquakeField` | Same as `BattleEarthquake`; the target sits at local (1459, 0, 0) |

The backdrop is its own system because its place depends on each side's User
camera, while the other two only turn to face the target. Each presenter
entry lists the three effect actors, the User camera as `EffectCamera`, and
the wide and Main shots as `FollowUpShots`. Effect actors stay visible and
looping in the level editor; the presenter hides them in game outside the
effect.

## Scripts

`Game/Tools/BattleVFX/Earthquake/`, in order:

1. `generate_earthquake_textures.py` draws the three source textures into
   `Game/SourceAssets/Presentation/Battle/MoveVFX/Earthquake/`.
2. `build_earthquake_materials.py` imports them and builds the materials and
   instances (palettes are constants at its top).
3. `build_earthquake_systems.py` builds the three Niagara systems (timings,
   sizes, and places are tables at its top). Run it in the full editor, not
   headless.
4. `place_earthquake_in_foundation.py` places the actors and cameras and
   writes both presenter entries (camera, shake, and shot values are constants
   at its top).

The shake camera's tools are in `Game/Tools/BattleVFX/ShakeCamera/`.
Rerunning a script overwrites manual edits to what it generates.
