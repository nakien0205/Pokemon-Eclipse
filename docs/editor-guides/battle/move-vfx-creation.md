# Move VFX creation

How to design and build a battle move's visual effect. The effect and its
camera are designed together (see `move-camera.md`). Each move belongs to one
VFX family, a shared shape such as Beam, Stream, or Fang; the type changes the
colours, not the shape.

This page only says what applies everywhere and where the details are. Keep
it short: details go in `move-presentation/`.

## Rules for every move

- The reference is Pokemon Ultra Sun/Ultra Moon (USUM). Take its structure,
  timing, and colour language. Never copy its textures, frames, models, or
  animations; generator scripts draw every shape fresh.
- Every move plays five phases: Announce, Anticipation, Release, Impact,
  Return. The impact on the target is the largest, brightest moment.
- Build a family once and give each move its own material values.
- Every Niagara emitter reads the presenter's `User.StartTime` and
  `User.LoopDuration`, so one timeline drives the whole effect.

## Where the details are

| Need | File |
| --- | --- |
| One move's effect and camera shots | `move-presentation/moves/<MoveName>.md` |
| A VFX family's shape, and the moves that use it | `move-presentation/families/<camera family>.md` (each VFX family is listed under the camera family it uses) |
| Readability rules, family variants, type colours | `move-presentation/reference/effect-design.md` |
| USUM phases, measured timings, footage links | `move-presentation/reference/usum-reference.md` |
| Build steps, placement rules, checklist per move | `move-presentation/reference/build-pipeline.md` |

## Finding a move or family

Search; do not read every file:

```text
rg --files docs/editor-guides/battle/move-presentation/moves | rg -i earthquake
rg -n "^\| Earthquake \|" docs/editor-guides/battle/move-presentation/families
rg -n "^\| Beam \|" docs/editor-guides/battle/move-presentation/families
```

The first finds the move's own file, the second the family of any defined
move, and the third the file that describes a VFX family.
