> Archived 2026-11-15. Superseded by `docs/asset-pipeline/sprite-creation.md` and
> `sprite-animation.md`. Kept as the record of the first NPC's 64x64 source art.

# Character sprite source folder

Owner decision recorded on 2026-10-03.

For new sprite creation use the hand-pixel pipeline:
[sprite-creation.md](sprite-creation.md) and [sprite-animation.md](sprite-animation.md).

All future character sprite source assets belong under:

`C:/Users/phong/Downloads/Solaris/characters/<character>/`

Keep each character in its own subfolder. Save its static sprites, animation
frames and sheets, previews, references and authoring files there. The current
first NPC uses `office_workder/`; preserve that exact folder spelling.

The folder's `README.md` records the character's approval and current source
files. This is the source-art location; Unreal imports and runtime connections
are separate work. This prospective rule does not migrate existing asset libraries.

## First NPC completed

The owner approved the first NPC sprite on 2026-10-03: an exhausted adult male
office worker with black hair. Its accepted source folder is:

`C:/Users/phong/Downloads/Solaris/characters/office_workder/`

Completed source art:

- Three static 64x64 PNGs: Front, Back and Left.
- Accepted v2 SleepyClose, Yawn and Talk sheets for all three views: nine clips
  and 54 native 64x64 key frames, with animated previews and timing notes.
- The three static PNGs are the only pixel anchors. Front/Left preserve every
  pixel outside the animated eyes/mouth; Back uses only owner-authorized rigid
  head/shoulder movement of at most one pixel. All neutral poses equal their
  static anchor.
- `animations/v2/pixel-continuity-report.json` passed 54 frame checks and 306
  frame comparisons with zero unintended pixel changes.

Current animation manifest: `office_workder/animations/animation-manifest.json`
under the character source root. It points to accepted v2 files. Generated v1
animation sheets are rejected historical drafts.

This acceptance completes the first NPC sprite source-art package. Walking
animation, Unreal import and conditional dialogue behavior are separate work.

## Worker idle integration — 2026-10-03

The owner requested the worker in StartTown, using the already placed
`Worker_NPC` actor, with frequent eye-closing and occasional yawning.
That native Character actor is now the Blueprint
`/Game/Blueprints/Overworld/NPCs/BP_Worker_NPC`, at its original placement.
Its independently editable `WorkerSprite` component has a real neutral
preview asset in the Blueprint viewport and level editor.

Accepted v2 idle sheets and neutral poses for Front, Back and Left are imported
under `/Game/Art/Characters/OfficeWorker`. Blueprint Graph plays three
eye-closing actions per yawn, with an editable three-second pause between actions.
Original clip timing and static source anchors are preserved. Walking and
dialogue are deferred. Saved editor checks passed; the owner accepted this idle
integration in PIE on 2026-10-03 ("okay, PIE approve").

Editing details and the exact owner PIE expectation:
`Game/Tools/Characters/OfficeWorker/README.md`.

## Hand-pixel pipeline — owner direction 2026-11-13 and 2026-11-15

New character sprites are hand-placed pixel grids in the art style of
`design/img-references/ref_emerald_front.png`, `ref_emerald_back.png` and
`ref_emerald_side.png`. Grid size varies by character. The rules live in two
guides, which are the single source for style and method:

- [sprite-creation.md](sprite-creation.md): stages, style rules, the definition
  file, checking, export and import.
- [sprite-animation.md](sprite-animation.md): idle, walk, run and the method
  for any other activity.

Where a hand-pixel character's files live:

- **Definition file and generated output:** in the repository under
  `Game/Tools/Characters/<Character>/`. The definition is the source of truth.
- **Concept and reference images:** in the external source folder above.

The first character made this way is the MC, accepted in PIE on 2026-11-13:
`Game/Tools/Characters/Player/handpixel/README.md`. The office worker and the
professor remain earlier 64x64 generated sprites until the owner asks for a
redraw.
