# Professor in StartTown

The owner's placed `Proffesor` Character is authored as
`/Game/Blueprints/Overworld/NPCs/BP_Professor_NPC`. Its original label and
transform are preserved: (150, -1660, 368), zero rotation, scale 1.

Like the worker, the actor inherits Unreal `Character`. Its `NPCDialogue`
component uses `BP_ProfessorDialogueComponent`, which inherits the existing
`BP_NPCDialogueComponent`. The shared player interaction, facing, reveal,
movement gate and textbox behavior are reused.

## Owner editing locations

- `BP_Professor_NPC` viewport: `ProfessorSprite` and its transform/material;
  `TextboxAnchor` at local Z=100; independently selectable `WhistleNotes`
  child actor and its transform.
- `BP_Professor_NPC` Class Defaults, **Idle Animation**: `IdlePauseSeconds`
  (default 3), and the three idle arrays. Slots are Front, Back, Left, Right.
  Back slots are empty; Right references Left and mirrors through facing.
- `BP_ProfessorDialogueComponent` Class Defaults: four welcome messages,
  `FacingIndex`, four neutral slots, and four Talk slots.
- `BP_ProfessorWhistleNotes` viewport: `NotesSprite` has its own editable
  transform, scale, sorting and material. Class Defaults contains
  `NotesByFacing`. Its editor preview shows a real note frame. It is hidden
  during gameplay until whistling starts.
- `/Game/Art/Characters/Professor`: separate imported textures, native
  64x64 PaperSprites and PaperFlipbooks. Nearest filtering, no mipmaps,
  bottom-center pivots, no sprite collision.

Source pixels remain under
`C:/Users/phong/Downloads/Solaris/characters/professor/`. The current manifest
selects v4. Importing preserves its source hashes and frame repetitions.

## Playback

After a neutral pause, actions cycle through Whistle, ScrollSmile and
ScrollOhReally. Whistle lasts 10 seconds with the separate rainbow note clip.
Phone actions last 11.6 seconds: 0.8 seconds to retrieve, 10 seconds scrolling,
0.8 seconds to put away. Completion restores the exact neutral anchor.

Front and Left have idle clips; Right mirrors Left. Back stays neutral except
while talking. Talk clips loop only during this NPC's text reveal, through the
shared dialogue component. Starting a conversation clears the pending idle
timer and hides notes; shared dialogue switches the body to neutral/talk.
Ending dialogue starts a new neutral pause while preserving the last facing.

Runtime behavior is Blueprint Graph. Python and DSL files are editor authoring
tools, with one responsibility per file; no runtime Python or new C++.
`import_animation_assets.py` refuses existing assets. The configuration tool
only resumes incomplete authoring of its three exact Blueprint assets.
`write_professor_graphs.py` rebuilds these newly authored task graphs, so do
not rerun it over later owner Graph changes without reviewing them first.
`place_professor_blueprint.py` is a first-conversion tool.

## Owner PIE check

The owner reported "PIE pass" on 2026-10-04. This checklist is retained for
future verification. Codex does not run or inspect PIE. For future checks,
open StartTown and start PIE yourself.

1. Find `Proffesor` beside the player. Observe for about 50 seconds: a
   three-second neutral pause precedes each action; whistle lasts 10 seconds;
   each phone action includes 10 seconds of scrolling. Notes show all rainbow
   colors over the whistle, then disappear. His phone is held at chest level.
2. Press C while he whistles or uses his phone. Idle/notes must stop, the
   welcome dialogue must appear at his editable anchor, movement must pause,
   and his mouth must move only while his own text is revealing.
3. C completes unfinished reveal; a subsequent C advances finished text.
   X advances; held X skips. Closing the last message restores movement and
   resumes a neutral pause. The professor keeps facing the player.
4. Talk from each direction. Front, Back and Left use their own Talk clips;
   Right mirrors Left. After facing Back, no whistle or phone idle should
   play. After facing Front/Left/Right, the idle cycle should resume.
5. Confirm the worker still talks and plays his existing sleepy/yawn sequence.

Report the failing step and a screenshot/video if the sprite/effects are
missing, displaced, blurred, duplicated, stuck, keep playing during dialogue,
or movement/text progression fails.

Focused non-PIE evidence is in
`production/evidence/professor-integration-20261004/`. Source art, shared
dialogue assets, worker, trainer, Battle, map geometry and camera are outside
the edit scope. The repository's existing Art ignore policy is preserved.
