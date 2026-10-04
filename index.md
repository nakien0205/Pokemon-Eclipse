# Pokemon Solarus Repository Index

> Route to the smallest relevant part of the repository.
>
> **Do not recursively read the repo.** Identify the subsystem here, then inspect only the files needed for the task.

## Must read files

1. `AGENTS.md` — Codex rules.
2. `production/session-state/active.md` — current project state.
3. This index.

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

Do not broadly scan `.uasset` or `.umap` files.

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
- `docs/asset-pipeline/character-sprites.md` — owner-approved character sprite
  source folder and first NPC completion record.
- `Game/Tools/Characters/OfficeWorker/README.md` — worker idle Blueprint,
  editable settings, import tools and owner PIE expectation.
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

- `.codex/` — Codex config, hooks, MCP setup, and skills.
- `AGENTS.md` — Codex repository rules.
- `workflow-guide.md` — workflow routing.
- `README.md` — project overview.
- `CLAUDE.md` — Claude-oriented guidance.
- `UE.md` — project-specific Unreal reference.

Do not automatically load all root guidance or `.codex` files.

## Agent routing rules

1. Never recursively read the whole repository.
2. Start with current state and this index.
3. Search inside the owning subsystem before opening files.
4. Read only relevant plans, design docs, ADRs, and tests.
5. Prefer editable source data over generated/imported assets.
6. Do not scan sprite trees, binary Unreal assets, historical gates, or unrelated docs by default.
7. Expand context only when the current evidence is insufficient.
