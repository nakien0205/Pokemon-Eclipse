# Status balls

Source art for the Battle party-strip balls that change shape when a Pokemon
has a major status. The status redesigns the ball's top shell; the back rim,
white lower shell and white button stay intact. Not yet imported into Unreal.

| File | Contents |
| --- | --- |
| `StatusBall_Poison_Pixel.png` | Poison. Native 64x64 (1 image pixel = 1 grid cell, the width of a skull tooth gap), transparent background. Scale up with nearest filtering. |
| `StatusBall_Poison_Pixel_grid.txt` | The same art as an editable text grid: palette letters, one character per pixel, `.` is transparent. |
| `StatusBall_Burn_Pixel.png` | Burn, main option: flame shell over the Poison ball geometry. Native 64x64 downscale of an owner-chosen AI image, transparent background, snapped to an 11-colour palette; shared lower half. |
| `StatusBall_Burn_Pixel_grid.txt` | The same Burn art as an editable text grid with its palette. |
| `StatusBall_Burn_Anim_Sheet.png` | Burn flipbook: 6 frames of 64x64 side by side (384x64), left to right, looping at about 10 fps. Frame 1 is `StatusBall_Burn_Pixel.png`. Flames ripple, embers rise and disappear; the emblem and lower half never move. |
| `StatusBall_Burn_Anim_grid.txt` | The same 6 frames as editable text grids: the Burn palette once, then `FRAME 1` to `FRAME 6`. |
| `StatusBall_Burn_Cauldron_Pixel.png` | Burn, backup option: cauldron shell. Native 64x64 downscale of an owner-chosen AI image with the Gemini watermark removed, snapped to a 15-colour palette. Its lower shell is narrower than the Poison geometry. |
| `StatusBall_Burn_Cauldron_Pixel_grid.txt` | The same cauldron art as an editable text grid with its palette. |
| `StatusBall_Paralysis_Pixel.png` | Paralysis: electric yellow shell with a lightning bolt over the Poison ball geometry. Native 64x64 downscale of an owner-chosen AI image, snapped to an 11-colour palette; shading kept as in the source. |
| `StatusBall_Paralysis_Pixel_grid.txt` | The same paralysis art as an editable text grid with its palette. |
| `StatusBall_Freeze_Pixel.png` | Freeze: ice-crystal shell with a snowflake. Native 64x64 downscale of an owner-chosen AI image, snapped to an 11-colour palette; shading kept as in the source. |
| `StatusBall_Freeze_Pixel_grid.txt` | The same freeze art as an editable text grid with its palette. |
| `StatusBall_Sleep_Pixel.png` | Sleep: night-sky dome with a sleeping moon and Zs over a cloud rim. Native 64x64 downscale of an owner-chosen AI image, snapped to a 15-colour palette; shading kept as in the source. |
| `StatusBall_Sleep_Pixel_grid.txt` | The same sleep art as an editable text grid with its palette. |
| `status-ball-design.md` | Pixel-art rules for every status ball: shading, bubble/drip recipes, geometry, outline. |

Notes:

- The poison art comes from an owner-supplied AI reference that the owner
  explicitly chose. It was rebuilt on a clean 64x64 grid; the current file is
  the owner's hand edit of that rebuild, snapped to the exact palette.
- Design and outline rules: `status-ball-design.md`.
- Palette is 12 colours, one role each (light from top-left): `B` outline,
  `D` skull features, `F` slime contact shadow, `G` slime fold shadow (the
  step that makes slime layers read as overlapping), `H` slime shadow, `I`
  slime base, `J` slime light, `M` highlight and skull fill; shell `O` white,
  `P` half-shadow, `L` shadow and button ring, `R` deepest shadow.
- Burn: both files are 64x64 downscales of owner-supplied AI images. The
  flame option lines up with the Poison lower shell and button. Its palette was
  cut from 38 colours to 11 (light from top-left): `B` outline and black band;
  fire `D` deepest shadow, `F` dark red, `G` red, `I` orange-red body, `J`
  orange, `M` yellow highlight; shell `O` white, `P` half-shadow, `L` shadow
  and button ring, `R` deepest shadow (the old `S` heat glow was removed).
- The cauldron backup's palette was cut from 99 colours to 15: `B` outline and
  black band; iron `C` deepest shadow, `E` base, `K` light and rim lip, `N`
  highlight; fire `D` dark red, `G` red, `I` orange-red, `J` orange, `M`
  yellow; shell `O` highlight, `P` white, `Q` half-shadow and button ring, `L`
  shadow, `S` heat glow.
- Paralysis: the owner restored the source shading on 2026-12-09 (the
  earlier left-to-right mirror of the upper half was dropped). Palette cut
  from 27 colours to 11: `B` outline and black band; glow `E` deepest
  shadow, `I` orange, `K` amber, `N` gold, `Q` yellow body, `X` pale
  highlight; shell `O` white, `P` half-shadow, `L` shadow and button ring,
  `R` deepest shadow.
- Paralysis, Freeze and Sleep: only palette-snapped; the owner chose to keep
  the source shading on the upper halves.
- Freeze palette (29 -> 11): `B` outline and black band, `D` snowflake
  outline; ice `G` outline and deepest shadow, `I` shadow, `N` mid-tone, `V`
  body, `X` highlight; shell `O` white, `P` half-shadow, `L` shadow and button
  ring, `R` deepest shadow.
- Sleep palette (28 -> 15): `B` outline and black band, `C` emblem outline
  and cloud edge; cloud `F` shadow, `K` mid-tone, `U` light (also dome
  light); dome `H` shadow, `M` body, `Q` light blue; moon `S` shadow, `W`
  body, `Z` highlight; shell `O` white, `P` half-shadow (also highlights and
  floating Zs), `L` shadow and button ring, `R` deepest shadow.
- Shared lower half (owner decision 2026-12-09): every ball except the
  cauldron backup uses the Freeze lower half pixel for pixel (white shell,
  band, button) with the same shell colours `O` #F5F4F9, `P` #E5D6EB, `L`
  #C3B2DA, `R` #A693C5. Status material that hangs over it (Poison drips,
  equator flames) stays. The Freeze and Sleep grids were rebuilt from their
  accepted PNGs at the same time, because the grids had drifted.
- Status: complete. The owner accepted the status-ball set (Poison, Burn with
  the cauldron backup, Paralysis, Freeze, Sleep) on 2026-12-09. No separate
  badly-poisoned ball was made. Unreal import is a separate task.
