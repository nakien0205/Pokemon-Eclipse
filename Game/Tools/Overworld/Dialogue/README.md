# Worker conversation authoring

Runtime behavior lives in saved Blueprint Graph, not Python or C++. The owner
editing surfaces and exact PIE check are in
`docs/editor-guides/overworld/npc-dialogue.md` and `textbox-debug-menu.md`.

The shared component owns facing, mouth state and messages. The worker's child
`BP_WorkerDialogueComponent` supplies its actual message/clip Class Defaults.
Using child defaults avoids the observed loss of placed-component animation
arrays when the actor recompiles. Its behavior remains inherited from
`BP_NPCDialogueComponent`; no duplicate interaction implementation exists.

The `.dsl` files each describe one Blueprint function or event graph. To update
an approved graph, prepare `graph-batch.json` with a report name and a mapping
of scoped Blueprint package paths to graph names/source text, then submit
`write_typed_dialogue_graphs.py` through the editor Python console. This uses
Epic's DSL authoring API with explicit member classes and delegate connections.
Compilation runs after all selected graphs in one Blueprint are written.
The adapter is editor tooling only; the owner can edit the resulting Graph
normally without running these scripts.

The `create_*` scripts create these specific assets/contracts. Component
attachment, Enhanced Input routes, frame/tail materials, text tables, Designer
previews and worker clip defaults each have their own authoring script. The
separate `Game/Tools/UI/TextboxDebug` scripts author the carousel visuals.
Do not rerun first-import scripts over existing sprite or texture assets.

`validate_dialogue_assets.py` compiles the eight scoped Blueprints and checks
the saved input, state flow, frozen layout, carousel and placed worker defaults.
`Game/Tools/Overworld/validate_ground_movement.py` checks preservation of the
existing movement contract. `save_dialogue_assets.py` saves an explicit scoped
asset list and StartTown, then checks dirty flags; it does not use Save All.
Evidence is under `production/evidence/worker-dialogue-20261003/`.

These scripts do not enter or inspect PIE. User execution and acceptance are
required for talking, timing, facing, sizing and F9 behavior in gameplay.
