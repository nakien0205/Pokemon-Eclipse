# Character sprite source folder

Owner decision recorded on 2026-10-03.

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
