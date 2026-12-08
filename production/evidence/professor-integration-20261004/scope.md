# Professor StartTown integration

Authorized: integrate the current v4 professor idle and talk source clips into
the owner's placed `Proffesor` Character, and add editable welcome dialogue.
PLAYABLE mode. Blueprint Graph runtime behavior; no new C++.

## Owning files and assets

- `Game/Tools/Characters/Professor/import_animation_assets.py`: import the
  existing source pixels and exact timeline holds into professor Paper2D assets.
- `configure_professor_blueprints.py`: author Character, shared-dialogue child
  preset, and independently editable whistle-note actor components/defaults.
- `professor-*.dsl`: professor idle scheduling and conversation interruption.
- `notes-*.dsl`: independent note flipbook playback and facing.
- `write_professor_graphs.py`: author only those Blueprint graphs.
- `place_professor_blueprint.py`: convert the placed Character, preserving its
  label, transform, tags, folder and collision settings.
- `validate_professor_assets.py`: focused non-PIE import/graph/instance checks.
- `README.md`: editing locations and exact owner PIE expectations.
- New assets only under `/Game/Art/Characters/Professor` and three NPC
  Blueprints: `BP_Professor_NPC`, `BP_ProfessorDialogueComponent`,
  `BP_ProfessorWhistleNotes`.
- Save StartTown with the professor integration and the owner's current map
  edits. Preserve the worker's current transform and all other actors.

The Character inherits `Character`, as the worker does. The dialogue preset
inherits `BP_NPCDialogueComponent`; shared interaction, facing, textbox and
input graphs remain unchanged. Music notes have their own child-actor Blueprint,
component, assets and editable transform, so shared dialogue sprite discovery
continues to find only the professor's character sprite on the Character.

Idle order: Whistle, ScrollSmile, ScrollOhReally, with an editable neutral pause.
Front and Left use source clips; Right mirrors Left. Back remains neutral except
for Talk. Whistle is 10 seconds; phone clips include 10 seconds of scrolling plus
retrieval and putaway. Dialogue interrupts idle/effects and resumes a neutral
pause afterward. All timing comes from the current source manifest.

## Validation and exclusions

Check source hashes, native 64x64 cells, frame holds/durations, crisp import
settings, facing slots, compile diagnostics, conversation interruption links,
saved placed defaults and editor-rendered preview. The user alone runs PIE.
Do not change source art, worker/trainer/shared dialogue assets, textbox visuals,
Battle, camera, geometry, opening-story triggers, unrelated dirty files or Git.

Recovery: preserve the map file before saving, then preserve the owner's saved
pre-integration map outside the repository before actor conversion.
