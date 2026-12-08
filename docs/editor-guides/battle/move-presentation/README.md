# Move presentation

Sub documents for `../move-camera.md` and `../move-vfx-creation.md`: how each
battle move is shown (camera shots and visual effect).

| Folder | Holds |
| --- | --- |
| `moves/` | One file per move that has its own presentation, built or planned. Camera and VFX for that move together. Not listed here: search for it. |
| `families/` | One file per camera family: its shot sequence, the VFX families that use it, and every defined move in it. |
| `reference/` | Shared rules: `usum-reference.md`, `effect-design.md`, `build-pipeline.md`, `camera-stage.md`, `choosing-families.md`. |

Family files: `ranged.md`, `bite.md`, `contact.md`, `self.md`, `status.md`,
`debuff.md`, `field.md`, `side.md`, `quake.md`, `charge.md`, `signature.md`,
`quick.md`.

## Finding a move

```text
rg --files docs/editor-guides/battle/move-presentation/moves | rg -i earthquake
rg -n "^\| Earthquake \|" docs/editor-guides/battle/move-presentation/families
```

The first finds the move's own file; the second finds the family of any
defined move. A move without its own file follows its family file.

## Move file layout

Name the file after the move ID without the prefix: `Move.IceBeam` is
`moves/IceBeam.md`. Sections, in order:

- A header list: move ID with type and category, status (planned, built,
  owner-accepted with date), camera family and VFX family (linking the family
  file), and length.
- `## Camera`: shots per side, with camera actor, start time, location, look
  at, and FOV.
- `## VFX`: assets and their roles, and the timeline.
- `## Placement`: FoundationMap actors and how they are positioned.
- `## Scripts`: the build scripts and the order to run them.

Planned moves keep only the header, Camera, and VFX sections.
