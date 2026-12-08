# Character sprite pipeline

Owner direction 2026-11-13 and 2026-11-15. This is the only active workflow for
overworld character sprites: the MC, NPCs and important characters. It replaces
the earlier 64x64 image-generation workflow.

Animation has its own guide: [sprite-animation.md](sprite-animation.md).
Tooling: `Game/Tools/Characters/SpritePipeline/`.

## Non-negotiable rules

1. **Every final pixel is hand-placed.** A character is a text grid in a
   definition file; one character of text is one native pixel. No final sprite
   or frame comes from an image generator, a resize, a filter or a trace.
2. **AI images are concept only.** A generated image may suggest a design
   idea: an outfit, a hairstyle, a colour scheme. It is never resized, traced,
   cleaned up or used as a sprite or frame.
3. **Measure references at native size.** Recover a reference's true pixel
   grid before studying it. Judging an enlarged screenshot by eye is what
   produced the wrong level of detail in every earlier attempt.
4. **The style is fixed; the grid is not.** Pixel treatment, palette discipline
   and construction logic are shared by all characters. Canvas size, height
   and build vary by character.
5. **The checker gates export.** `build_character.py` refuses to write a
   sprite sheet while any ERROR stands. A sheet on disk always came from a
   definition that passed.
6. **The owner approves each stage.** Do not start a stage before the owner
   has accepted the one before it. Record only what was actually accepted.

## Stages

| # | Stage | Output | Gate |
| --- | --- | --- | --- |
| 1 | Brief | Who the character is, role, build, outfit, colours | Owner confirms the brief |
| 2 | Measure and size | Native size of any reference; chosen canvas and height | None |
| 3 | Palette | Named colours with roles | None |
| 4 | Front idle | One checked native frame, shown enlarged | **Owner approves the anchor** |
| 5 | Back and Left idle | Three idles shown together | **Owner approves the three views** |
| 6 | Animation | Clips per [sprite-animation.md](sprite-animation.md) | **Owner approves the previews** |
| 7 | Check and export | Sheet, manifest, frames, previews | Checker reports 0 errors |
| 8 | Unreal import | Texture, sprites, flipbooks, Blueprint bindings | Saved clean; editor view inspected |
| 9 | PIE | Owner's result | **Owner only; the agent never runs PIE** |

### 1. Brief

Ask for anything the design leaves open. Do not fill gaps with invented
accessories, markings or clothing. Settle: age and build, headwear or hair,
outfit pieces and their colours, anything carried, and which side asymmetric
details sit on.

### 2. Measure and size

If a reference image exists, recover its native grid first:

```powershell
python Game/Tools/Characters/SpritePipeline/measure_reference.py <screenshot.png> --out <native.png>
```

It reports the screen pixels per sprite pixel and the true width and height.
If the reported size looks wrong, pass `--period` with the correct value.

Then choose the character's size. The style references and the MC give the
scale to judge against:

| Sprite | Native size | Canvas |
| --- | --- | --- |
| Style reference, front | 18 x 26 | n/a |
| Style reference, side | 17 x 25 | n/a |
| MC, front idle | 18 x 25 | 32 x 32 |

Pick the height from how tall the character should stand beside the MC in the
world, not from a fixed number. A child is shorter than the MC, a tall adult
taller. Choose the smallest square canvas that holds the widest animation
frame with at least one clear pixel on every side; side strides are wider than
the idle. Record `CANVAS` and `SOLE_ROW` (the first empty row under the soles)
in the definition. All frames of a character share them.

### 3. Palette

Name every colour and give it a role before drawing.

- One outline colour, dark grey rather than pure black (about `#2E2D2C`).
- One red-brown outline for skin edges (about `#9D5C57`).
- Per material: a base, one shade, and at most one highlight.
- Skin: a pale base (about `#FDE1C2`) with an orange shade (about `#F9B083`).
- At most 24 colours per character. No two colours close enough to read as one.
- No gradients, dithering, antialiasing or partly transparent pixels.

Every view and frame of the character uses this one palette, by key.

### 4 to 5. Idle frames

Draw the Front idle first and stop for approval; it anchors scale, palette and
treatment. Then draw Back and Left from it, keeping head size, body length,
ground line and line weight. Do not author a Right view: it is the Left art
mirrored in the engine, so asymmetric details swap sides when facing right.

Rotate asymmetric features with the character. Do not paste the same
screen-side colour patch into every view.

### 6 to 9

Animation: [sprite-animation.md](sprite-animation.md). Checking, export and
import are described below. PIE belongs to the owner.

## The style

These rules hold for every character. The row counts are those of the style
references at 26 rows tall; scale them to the character's own height.

### Construction

- **Head mass dominates.** Hat or hair takes roughly 55 to 60 percent of the
  height (15 of 26 rows) and nearly the full sprite width. It is a large,
  mostly flat fill. An irregular outline, such as spikes or tufts, gives a
  character more identity than a smooth dome.
- **The face is two rows.** The upper row holds the eyes. The lower row is the
  chin with a one- or two-pixel mouth shade. Hat or hair dips to just above
  the eyes.
- **Eyes.** One brown pixel each, with a white beside it on the outer side that
  extends one pixel upward. No black pupils and no large eye shapes.
- **Ears.** Skin pixels projecting one column outside the head on both sides in
  front and back views, each enclosed by outline.
- **The body is small.** Roughly a third of the height: a shoulder row, three
  or four torso rows, three leg rows, a shoe row and a sole row. The torso is
  about six pixels wide inside its outline.
- **Arms.** Held out from the shoulders, two to three pixels long, ending in a
  skin hand outlined in red-brown.
- **Side view.** Faces left. One visible arm hangs over the torso, any
  backpack or rear detail sits behind the body, and there is one leg column.
  The face profile has no outline on its front edge.

### Colour and line

- Outlines are one pixel thick. Avoid solid 2x2 blocks of outline colour.
- The outline is nearly continuous, not sealed. The references leave a few
  fill pixels on the edge of every frame, about 1 to 10 of 70, where a limb or
  a piece of clothing meets the background. Do not add outline pixels just to
  close every gap; do not let the outline break up either.
- Skin edges use the red-brown outline: around hands, at the chin corners and
  for the neck shadow.
- Flat fills dominate. Shade sparingly, in solid clusters, never as noise.
- The darkest shade of a material may stand in for outline where two parts of
  the same material meet the edge, such as the inner leg.
- Small saturated accent pixels on the torso and shoes are part of the style.

### What changes between characters

Vary these freely: height in rows, canvas size, shoulder and torso width,
headwear or hair silhouette, outfit, palette, and what the character carries.
Keep these constant: one-pixel outlines, the two-row face and eye
construction, the palette discipline, the head-dominant proportion, and the
unoutlined side profile. A character that needs to break one of the constant
rules needs an owner decision recorded in its definition file.

## Where files live

- **Definition file and generated output:** in the repository under
  `Game/Tools/Characters/<Character>/`. The definition is the source of truth.
- **Concept and reference images:** outside the repository under
  `C:/Users/phong/Downloads/Solaris/characters/<character>/`, one folder per
  character.
- **Unreal assets:** under the character's own content root, such as
  `/Game/Art/Characters/MC`, declared in the definition file.

## The definition file

One Python file per character, kept in the repository at
`Game/Tools/Characters/<Character>/`. It is the source of truth; every PNG is
regenerated from it. The MC's is the worked example:
`Game/Tools/Characters/Player/handpixel/author_mc_sprites.py`.

| Name | Meaning |
| --- | --- |
| `NAME` | Short prefix used in every frame and asset name, such as `MC` |
| `CANVAS`, `SOLE_ROW` | Square canvas size and the first empty row under the soles |
| `PALETTE` | One character key to one RGBA colour; `.` is transparent |
| `OUTLINE_KEYS` | Palette keys that are outline colours |
| `OPEN_EDGE_KEYS` | Fill keys that sit on the edge by design, such as the side view's face profile |
| `HEAD_LOCK_ROWS` | Per view, how many top rows of the idle every frame must keep |
| `FRAMES` | `<NAME>_<View>_<Pose>` to a list of equal-length text rows |
| `CLIPS` | View to action to (frame names in order, frames per second) |
| `EDGE_WAIVERS` | Optional. Frame to extra edge keys tolerated on that one frame |
| `HEAD_LOCK_EXEMPT` | Optional. Frames allowed to redraw their head |
| `ACTION_VIEWS` | Optional. Action to the views it is drawn in, when fewer than three |
| `UNREAL_ROOT`, `PIXELS_PER_UNIT` | Unreal content root and sprite scale. Needed for import |

A clip's playback order lists frame names. To hold a pose, write
`(frame name, run)` in place of the name; the frame then stays for `run`
frame-times.

Views are `Front`, `Back` and `Left`. Frames are bottom-aligned on the sole
line when rendered, so a frame with more rows than the idle stands taller and
one with fewer rows crouches.

Waivers and exemptions are for decisions the owner has accepted, each with a
comment saying why. They are not a way to make a failing sprite pass.

## Check and export

```powershell
python Game/Tools/Characters/SpritePipeline/build_character.py <definition.py>
python Game/Tools/Characters/SpritePipeline/build_character.py <definition.py> --check-only
```

Exit code 0 means no errors. Outputs go to `out/` beside the definition:
`frames/` (one native PNG each), `<NAME>_sheet.png` and `<NAME>_sheet.json`
(the import source), `previews/` (one GIF per clip), `<NAME>_review.png` and
`<NAME>_Idle_review.png`.

| Rule | Severity | What it catches |
| --- | --- | --- |
| names | Error | Wrong frame naming, an authored Right view, a view with no idle |
| grid | Error | Ragged rows, keys missing from the palette, frame off the canvas, empty top or bottom row |
| palette | Error / Warn | Partly transparent colours, more than 24 colours; near-duplicate or unused colours |
| outline | Error | More than 15 percent of the silhouette edge is fill colour instead of outline |
| outline-weight | Warn | Solid 2x2 blocks of outline |
| single-shape | Error | Stray pixels detached from the character |
| head-lock | Error | A frame that redraws the head its idle fixed |
| height | Error | A frame more than two rows taller or shorter than its idle |
| mass | Error | A frame whose pixel count differs from its idle by more than 25 percent |
| clips | Error / Warn | Unknown frames, mixed views, duplicate or held frames, an action missing a view; unused frames |

Read every warning. A warning is a place to look, not a pass.

The checker proves consistency. It cannot judge whether the character looks
right, so every stage still ends with looking at the enlarged output.

## Looking at the result

- View each frame at native size and as an exact enlargement. Previews are
  nearest-neighbour only.
- Put the three idles side by side and compare head size, body length and
  ground line.
- Compare against the style references at native size, not against an
  enlarged screenshot.
- Check the silhouette alone: fill the shape with one colour in your head. The
  character and its pose should still read.

## Unreal import

With Unreal Editor open outside PIE and its MCP server running:

```powershell
python Game/Tools/Characters/SpritePipeline/import_character.py <out/NAME_sheet.json>
python Game/Tools/Characters/SpritePipeline/import_character.py <out/NAME_sheet.json> --verify-only
```

One script serves every character. Names and paths come from the manifest,
which takes `UNREAL_ROOT` and `PIXELS_PER_UNIT` from the definition. It:

1. imports `<NAME>_sheet.png` as `Textures/T_<NAME>_Overworld` if it is not in
   the project yet, with nearest filter, no mipmaps, `TC_EditorIcon` and
   `TEXTUREGROUP_Pixels2D`;
2. creates or updates one sprite per frame, `Sprites/S_<frame>`, each taking
   its cell from the sheet with a custom pivot on the sole row and no collision;
3. creates or updates one flipbook per clip, `Flipbooks/FB_<clip>`, with frame
   holds, plus a one-frame `FB_<NAME>_<View>_Idle` per view;
4. saves, then reads everything back and reports any mismatch.

`--verify-only` writes nothing and reports how the project differs from the
manifest. Exit code 0 means the assets match and are saved.

After a redraw of a character that is already imported, the sheet texture
must be re-read from disk first; the import script does not replace an
existing texture. Either right-click the texture in the editor and choose
**Reimport**, or run `reimport_sheet_texture.py` from the editor's console as
its header describes. If frames were only redrawn, with none added, removed or
renamed, that is all: sprites and flipbooks keep pointing at the same cells.
Finish with `--verify-only`.

Binding flipbooks on a new character's Blueprint class defaults stays a
manual editor step.

`PIXELS_PER_UNIT` sets on-screen size: sprite height in pixels divided by the
world height it should have, before the Blueprint's sprite scale.

Walk and run playback speed is set by stride distance on the Blueprint; see
[sprite-animation.md](sprite-animation.md).

## Failure modes this pipeline exists to stop

- **Wrong scale of detail.** Drawing at 64x64 to match a reference that is
  18x26. Measure first.
- **Frame-to-frame drift.** Head size, palette or outline changing between
  frames because each was produced independently. Frames are derived from the
  idle and the head is locked.
- **Soft edges.** Antialiasing, halos and blended colours from resizing.
  Colours are opaque palette keys only.
- **Noise.** Stray pixels, dithering and speckled shading. One connected
  shape, flat fills.
- **Heavy lines.** Doubled outlines and dark clusters.
- **Invented detail.** Accessories nobody asked for. Ask instead.
- **Unreviewed output.** Accepting a file because a script produced it. Every
  stage is looked at and approved.

## Existing characters

The MC follows this pipeline. The owner asked for hand-pixel redraws of the
office worker and the professor on 2026-11-20; their definitions are
`Game/Tools/Characters/OfficeWorker/handpixel/author_worker_sprites.py` and
`Game/Tools/Characters/Professor/handpixel/author_professor_sprites.py`. Until
those redraws are imported, the game still uses their earlier 64x64 generated
sprites; tooling notes for those are in `Game/Tools/Characters/OfficeWorker/`
and `Game/Tools/Characters/Professor/`.
