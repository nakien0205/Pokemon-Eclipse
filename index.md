# Pokemon Solarus Repository Index

> Route to the smallest relevant part of the repository.
>
> **Do not recursively read the repo.** Identify the subsystem here, then inspect only the files needed for the task.

> Startup context is `AGENTS.md` (via `CLAUDE.md` for Claude) plus
> `production/session-state/active.md`. Read this index only to locate things.

## Unreal project

- `Game/PokemonSolarus.uproject` — authoritative Unreal project.
- `Game/Config/` — engine, project, input, cooking, packaging, and platform configuration.

Only read these for Unreal/project-configuration work.

## C++ game code

### `Game/Source/PokemonSolarus/`

Authoritative C++ implementation.

- `Public/Battle/` — public Battle contracts. See `Public/Battle/README.md`.
- `Private/Battle/` — Battle implementation. See `Private/Battle/README.md`.
- `Private/Tests/` — Battle automated tests. See `Private/Tests/README.md`.
- `Public/UI/` — public Battle presentation contracts. See `Public/UI/README.md`.
- `Private/UI/` — Battle presentation implementation. See `Private/UI/README.md`.
- module/target files — build and module configuration.

**Rule:** Route to the owning folder first, then use its README to narrow the search.

## Battle data

- `Game/SourceData/Battle/` — editable Battle source data, validation, and import tooling. See `Game/SourceData/Battle/README.md`.
- `Game/Content/Data/Battle/` — imported Unreal DataTables.

Prefer editable source data over generated/imported assets.

## Unreal content

- `Game/Content/UI/Battle/` — battle UI assets/widgets.
- `Game/Content/Input/` — battle input assets.
- `Game/Content/Maps/` — maps.
- `Game/Content/Art/Pokemon/` — imported Paper2D Pokemon assets.
- `Game/Content/Python/` — Unreal Editor Python tooling.

For StartTown overworld work:

- `docs/editor-guides/overworld/starttown-camera.md` — independent placed camera and its editor settings.
- `docs/editor-guides/overworld/starttown-movement.md` — continuous ground movement, editable walk/run and flipbook settings, non-PIE checks, and owner PIE checklist.
- `Game/Tools/Overworld/blueprints/` — bounded Blueprint graph source.
- `Game/Content/Blueprints/Overworld/README.md` — index of overworld Blueprints (player, NPCs, dialogue, camera).
- `Game/Tools/Characters/README.md` — index of per-character import and editing tools.

Do not broadly scan `.uasset` or `.umap` files.

## Battle move VFX

- `Game/Content/VFX/Moves/<Move>/` — per-move Niagara systems, materials, and textures.
- `Game/Tools/BattleVFX/<Move>/` — scripts that generate a move's source textures (IceBeam's,
  VineWhip's, and Earthquake's also build the materials, Niagara systems, and FoundationMap
  placement).
- `Game/SourceAssets/Presentation/Battle/MoveVFX/<Move>/` — generated source textures.
- `Game/Content/Blueprints/Battle/README.md` — index of battle Blueprints (`BP_BattleShakeCamera`).
- `Game/Tools/BattleVFX/ShakeCamera/` — authoring tools for the shared move shake camera.
- `docs/editor-guides/battle/move-vfx-creation.md` — short entry page for move effects: shared
  rules and where the details are.
- `docs/editor-guides/battle/move-camera.md` — short entry page for single-battle move cameras:
  shared rules and where the details are.
- `docs/editor-guides/battle/move-presentation/` — the details: `moves/<MoveName>.md` (one
  move's camera and VFX), `families/` (camera families, their VFX families, and every defined
  move), `reference/` (USUM notes, effect rules, build pipeline, camera stage). Search with
  `rg`; see its README.

## Pokemon sprite pipeline

- `Game/SourceAssets/Pokemon/` — large sprite atlas/manifest tree.
- `Game/Tools/PokemonSpriteImporter/` — sprite download/conversion/import tooling and tests.
- `docs/editor-guides/battle/field-and-transition.md` — editable field animation catalog,
  map bindings, current source lookup, and owner PIE checklist.
- `docs/asset-pipeline/source-indexes/pokeapi-sprites.md` — standalone inventory and
  lookup guide for the active PokeAPI animated-sprite source.
- `docs/asset-pipeline/restricted-assets.md` — local-only external-asset map and
  source-library index locations; consult it before inspecting or importing
  third-party Pokemon assets.

**Do not recursively scan `Game/SourceAssets/Pokemon/`.** Open only the specific Pokemon/manifest needed.

## Design

- `design/gdd/game-concept.md` — game-wide approved direction and scope.
- `design/quick-specs/` — feature-specific approved design changes.
- `design/ux/battle-hud.md` — battle HUD design contract.
- `design/registry/` — cross-document design facts.

Read only the design document relevant to the task.

## Battle roadmap and completed mechanics

- `design/gdd/systems-index.md` — current approved playable Battle roadmap.
- `design/gdd/strategic-opponent-ai.md` — implemented Step 7 Fight-choice
  behavior authority; owner-reported PIE pass is recorded in
  `production/acceptance/completed-milestones.md`.
- `docs/archive/completed-roadmaps/battle-mechanics/` — completed Battle mechanics implementation packages for the existing foundation. Consult only when the current task depends on them. See `docs/archive/completed-roadmaps/battle-mechanics/README.md`.
- `docs/archive/completed-roadmaps/battle-mechanics/reference/modern-rules-snapshot.md` — frozen modern-Pokémon rules reference.

Use `production/session-state/active.md` to identify the current milestone and accepted design. Do not treat `docs/archive/completed-roadmaps/battle-mechanics/00-roadmap-index.md` as current project status.

## Architecture and technical docs

- `docs/architecture/architecture.yaml` — compact current architecture registry.
- `docs/architecture/` — accepted ADRs.
- `docs/engineering/code-file-organization.md` — code/test organization rules.
- `docs/asset-pipeline/asset-creation.md` — current Blender-source asset-creation contract.
- `docs/asset-pipeline/sprite-creation.md` — hand-pixel character sprite
  pipeline: stages, style rules, definition file, checker, export and import.
- `docs/asset-pipeline/sprite-animation.md` — character frame animation: idle,
  walk, run and the method for other activities.
- `Game/Tools/Characters/SpritePipeline/` — shared sprite checker and exporter.
- `docs/engineering/unreal/` — version-pinned Unreal references.
- other `docs/*.md` — handoffs, detailed records, and historical evidence.

Prefer `architecture.yaml` before opening full ADRs. Do not load historical docs by default.

## Production

- `production/session-state/active.md` — current active project state.
- `production/acceptance/completed-milestones.md` — concise tracked record of
  completed milestones; local session logs are transient and not authoritative.
- `production/qa/` — bug/QA records.
- `production/acceptance/gate-checks/` — historical validation evidence.
- `production/epics/` — story/feature records.

Only read QA, gate, or epic records when the task depends on them.

## Codex and workflow

- `Game/Tools/Validation/Invoke-Validation.ps1` — one-command build + headless Automation + `index.json` summary.
- `Game/Tools/MoveSweep/` — move interaction sweep: plans one case per interaction class and predicts damage with `@smogon/calc` (see its README).
- `.claude/` — Claude settings and hooks (`hooks/claude-hooks.ps1`).
- `.codex/` — Codex config, hooks, MCP setup, and skills.
- `AGENTS.md` — shared agent rules (Codex and Claude); detail in `workflow-guide.md`.
- `workflow-guide.md` — detailed workflow rules behind `AGENTS.md`.
- `README.md` — project overview.
- `CLAUDE.md` — imports `AGENTS.md` plus Claude-only notes.
- `UE.md` — project-specific Unreal reference.

Do not automatically load all root guidance or `.codex` files.

