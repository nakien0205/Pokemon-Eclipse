# Character frame animation

Owner direction 2026-11-15. How to animate a character built with
[sprite-creation.md](sprite-creation.md): idle, walk and run in detail, and the
method for any other activity such as fishing, cycling or riding.

Animate only after the owner has approved the character's three idle frames.

## Principles

1. **Every frame is the idle with only the moving pixels changed.** Never
   redraw a character for a new frame. Palette, scale, outline and head stay
   exactly as approved.
2. **Plan the clip before drawing it.** Decide the poses, their order, the
   frame rate and the loop on paper first.
3. **Fewer, clearer frames.** At this size a pose is a handful of pixels. Three
   strong poses read better than six weak ones.
4. **The loop must close.** The last frame leads into the first with the same
   size of change as any other step.
5. **Reference numbers describe one character.** The measurements in this
   guide come from a single reference character. Use them to understand the
   mechanics, then derive each new character's own numbers from its build.

## How a frame is built

A view's idle is a list of rows. A pose keeps the top rows and replaces the
rest:

```python
def _pose(idle, head_rows, body):
    return idle[:head_rows] + body
```

`head_rows` is the number of rows that never change in that view. Declare it
as `HEAD_LOCK_ROWS` in the definition; the checker then fails any frame that
alters those rows.

Frames are bottom-aligned on the sole line. That makes vertical motion a
matter of row count:

- a body with **one more row** than the idle lifts the head one pixel;
- a body with **fewer rows** lowers it, for a crouch;
- a foot off the ground is drawn higher inside the body rows, with the other
  foot still on the bottom row.

Do not move the head by editing head rows. If an action truly needs a
different head, such as a forward lean or a look upward, list that frame in
`HEAD_LOCK_EXEMPT` with a comment, and get the owner's approval for it.

## Planning a clip

Write this down before drawing:

| Item | Decide |
| --- | --- |
| Action | Name used in asset names, such as `Walk` |
| Views | Front, Back and Left. Right is mirrored in engine |
| Key poses | Each pose in one sentence: where the feet, hands and head are |
| Order | The playback sequence, including repeats of a pose |
| Frame rate | Frames per second |
| Loop | Whether it loops, and which pose closes it |
| Ground speed | For locomotion, the world speed it plays at |

Name frames `<NAME>_<View>_<Action>_<Pose>`, with short pose names such as
`A`, `B` and `Mid`.

## Idle

One frame per view. It is the approved standing pose and the anchor for every
other frame in that view. A breathing or blinking idle is a separate, optional
clip planned like any activity; do not add one unasked.

## Walk

**Mechanics that hold for every character**

- Four frames in the order **step, idle, opposite step, idle**. The idle frame
  is the passing pose, so a walk needs only two new poses per view.
- On a step the body rises: the stepping leg reaches the ground and the head
  lifts one pixel.
- The other foot lifts and shows its sole.
- Arms swing opposite to the legs. The arm on the side of the forward leg
  swings back.
- Front and Back: one leg is drawn longer, the other shorter with its sole
  visible. The body does not turn.
- Left: the feet separate front to back. The stride is wider than the idle
  sprite, so check it fits the canvas.

**What to derive for each character**

- **Stride width** from leg length. Short legs take a small stride; a
  character with three leg rows cannot show the stride of one with six.
- **Bob height** from overall height. One pixel suits a sprite around 25 rows.
  A much smaller sprite may have no room for a bob at all.
- **Arm swing** from arm length and from what the character carries. A hand
  holding something does not swing.
- **Clothing.** A long coat or skirt hides the legs; show the step through the
  hem and the feet instead.
- **Weight and manner.** A heavy or old character takes a smaller, flatter
  step. A child bounces more. Decide this in the clip plan.

**Opposite step.** In Front and Back views the opposite step may be the first
step's body rows mirrored left to right, but only if the body is symmetric. If
the character has an asymmetric detail below the head, such as a bag on one
shoulder, draw the opposite step by hand.

## Run

**Mechanics that hold for every character**

- Four frames in the order **stride, mid, opposite stride, mid**.
- The mid pose is its own frame. It is a compact, crouched pose with the legs
  gathered, lower than the idle. Run does not reuse the idle frame.
- Strides are wider than walk steps and the arms pump further.
- The body reads as leaning into the motion: shoulders drawn up beside the
  chin in Front and Back, the torso angled in the side view.

**What to derive for each character**

- **Crouch depth.** The reference character's mid pose is two to three rows
  shorter than its idle. Scale this to the character's height and stay inside
  the checker's two-row limit, or record an owner-approved exception.
- **Stride reach** from leg length, as for the walk.
- **Lean.** A forward-tilted head in the side run needs a head-lock exemption.
  Leave the head upright unless the owner asks for the lean.
- **Whether the character runs at all.** Many NPCs only walk. Do not draw a
  run that the game will never play.

## Timing and playback speed

Frame rate sets how the clip looks on its own. In the game, locomotion clips
are played at a rate tied to ground speed through the Blueprint's stride
distances, so the feet match the ground:

```text
stride distance = clip length in seconds x ground speed
```

| Clip | Frames | Frame rate | Clip length | Ground speed | Stride distance |
| --- | --- | --- | --- | --- | --- |
| MC walk | 4 | 7 fps | 0.571 s | 80 | 45.7 |
| MC run | 4 | 8 fps | 0.500 s | 160 | 80 |

Set `WalkStrideDistance` and `RunStrideDistance` on the character's Blueprint
from this formula whenever a clip's frame count or frame rate changes.

## Any other activity

Fishing, cycling, riding, surfing, throwing and anything else follow the same
method. There are no fixed specifications for them, because the right poses
depend on the character and on what the owner wants the action to look like.

1. **Get the brief.** What happens, how long it lasts, whether it loops, and
   which views the game will actually show.
2. **Find the key poses.** The fewest poses that tell the action: usually a
   start, an extreme and a recovery. Describe each in one sentence.
3. **Decide what holds still.** Name the parts that do not move. They stay
   pixel-identical across the clip.
4. **Derive each pose from the idle** with `_pose`, changing only what the
   pose sentence describes.
5. **Handle props as part of the character.** A rod, a bicycle or a mount is
   drawn into the frame and connected to the body, in the same palette
   discipline and outline. If it widens the sprite, check the canvas.
6. **Set order, frame rate and loop**, then build and watch the preview.
7. **Show the owner the preview** before importing.

Two things activities often need:

- **Held poses.** A pose that should linger, such as waiting for a bite, is
  given a run in the clip's order: `("MC_Left_Fish_Wait", 6)` holds that frame
  for six frame-times. Never repeat a frame as consecutive entries; the
  checker rejects that as a dead frame.
- **Fewer than three views.** An action the game only ever shows from some
  views is declared in the definition, for example
  `ACTION_VIEWS = {"Fish": ["Left"]}`. Without that declaration the checker
  expects all three views. Do not draw placeholder views to satisfy it.

## Reference measurements

Measured from one reference character's clips. They illustrate the mechanics
above. They are not a template for other characters.

| Clip | Frames | Rate | Order | Height against idle |
| --- | --- | --- | --- | --- |
| Walk | 4 | 7 fps | step, idle, opposite step, idle | steps one row taller |
| Run | 4 | 8 fps | stride, mid, opposite stride, mid | strides two rows shorter in Front, mid two to three rows shorter |
| Cycling | 4 | 15 fps | four pedal poses | not measured |
| Fishing | 4 | 15 fps | poses held for 2, 6, 2 and 10 frames | not measured |

The reference material is under
`C:/Users/phong/Downloads/Solaris/characters/brendan/`. It is for studying
motion only. Do not import, trace or copy its art.

## Review before showing the owner

Run the build, then look at every clip's GIF in `out/previews/`.

- **At real speed:** does the action read at a glance?
- **Frame by frame:** does anything pop, flicker or change that should hold
  still? Compare each frame with the idle.
- **At the loop seam:** is the jump from last frame to first the same size as
  the others?
- **Feet:** does a planted foot stay planted? Does the sole line hold?
- **Silhouette:** does each pose read as a different shape, or do two poses
  look the same?
- **Across views:** do Front, Back and Left show the same step at the same
  point in the clip?

## Animation failure modes

- **Redrawn frames.** A frame drawn fresh instead of derived, so the character
  shifts between frames. The head lock and mass checks catch this.
- **Sliding feet.** A stride distance that does not match the clip.
- **Dead frames.** Two frames so alike the motion stalls.
- **Popping.** One frame much taller, wider or heavier than its neighbours.
- **Wrong-side limbs.** Arm and leg on the same side moving forward together.
- **Borrowed motion.** Copying another character's stride onto a body that
  could not make it.
- **Unplanned extras.** Blinks, bounces and secondary motion nobody asked for.
