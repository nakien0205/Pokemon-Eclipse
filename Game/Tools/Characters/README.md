# Character tools — index

Editor Python and DSL tooling per character. Each folder's README holds the
editing locations, import/validation steps, and owner PIE expectation. Keep
this list current when adding or removing a character folder.

| Folder | Character | Status |
|---|---|---|
| `OfficeWorker/` | Office worker NPC (`BP_Worker_NPC`): idle + talk import, Blueprint configuration, validation | Accepted 2026-10-03 |
| `Professor/` | Professor NPC (`BP_Professor_NPC`): animation import, graph writing, notes actor, placement, validation | Accepted 2026-10-04 |
| `Player/` | Legacy trainer art replacement and rollback tools (Quiet Stargazer, undone 2026-10-11) | Historical |
| `SpritePipeline/` | Shared hand-pixel tooling for every character: definition contract, checker, exporter, reference measuring | Active |
| `Player/handpixel/` | Hand-pixel MC (`BP_MC`): sprite authoring, import, swap | Accepted 2026-11-13 |
| `OfficeWorker/handpixel/` | Hand-pixel worker redraw: definition file | Front idle awaiting owner approval |
| `Professor/handpixel/` | Hand-pixel Professor redraw: definition file | Front idle awaiting owner approval |

Hand-pixel characters keep their definition file and generated output in
their folder here. Concept and reference images live outside the repo under
`C:/Users/phong/Downloads/Solaris/characters/<character>/`. Pipeline:
`docs/asset-pipeline/sprite-creation.md` and `sprite-animation.md`. Blueprint index:
`Game/Content/Blueprints/Overworld/README.md`.
