# Technical Preferences

<!-- Populated by /setup-engine. Updated as the user makes decisions throughout development. -->
<!-- All agents reference this file for project-specific standards and conventions. -->

## Engine & Language

- **Engine**: Unreal Engine 5.8.1 (changelist 56057345)
- **Language**: C++ (primary), Blueprint (gameplay prototyping)
- **Rendering**: Use ordinary UE 5.8 defaults until measured needs justify changes; no advanced rendering architecture is approved for the first battle
- **Physics**: No dedicated physics system is required for the first battle; use only basic engine collision if the design calls for it

## Input & Platform

<!-- Written by /setup-engine. Read by /ux-design, /ux-review, /test-setup, /team-ui, and /dev-story -->
<!-- to scope interaction specs, test helpers, and implementation to the correct input methods. -->

- **Target Platforms**: Windows PC only
- **Input Methods**: Keyboard only for the current prototype; no mouse or touch gameplay
- **Primary Input**: Keyboard arrows plus C Confirm, X Cancel, and V Battle Info
- **Gamepad Support**: Frozen indefinitely until the project owner explicitly reopens controller work; not a current implementation or validation target
- **Touch Support**: None
- **Platform Notes**: Keep Unreal's `ABattlePlayerController` as minimal keyboard/HUD plumbing. See `docs/engine-reference/unreal/modules/input.md` for current keyboard mappings and `docs/future/battle/input-gamepad.md` for non-authoritative frozen gamepad notes.

## Naming Conventions

- **Classes**: Unreal-prefixed PascalCase (`A` Actor, `U` UObject, `F` struct, `E` enum, `I` interface)
- **Variables**: PascalCase; boolean variables use the `b` prefix
- **Signals/Events**: PascalCase functions and delegates; event names describe the completed or requested action clearly
- **Files**: Match the primary class name without its Unreal type prefix where practical (for example, `BattleController.h/.cpp`)
- **Scenes/Prefabs**: Use Unreal maps and assets; the final content-asset prefix list is deferred until the asset pipeline is designed
- **Constants**: PascalCase, following Epic's Unreal C++ coding standard

## Performance Budgets

- **Target Framerate**: [TO BE CONFIGURED after the real project and target quality settings exist]
- **Frame Budget**: [TO BE CONFIGURED from the target framerate]
- **Draw Calls**: [TO BE MEASURED in the real battle scene]
- **Memory Ceiling**: [TO BE MEASURED in the real battle scene]

## Testing

- **Framework**: Unreal Automation Testing Framework after the real project is approved
- **Minimum Coverage**: [TO BE CONFIGURED after the battle architecture exists]
- **Required Tests**: Battle formulas, turn order, accuracy, fainting, input resolution, and a complete two-Pokémon battle flow; networking is not applicable

## Forbidden Patterns

<!-- Add patterns that should never appear in this project's codebase -->
- [None configured yet — add as architectural decisions are made]

## Allowed Libraries / Addons

<!-- Add approved third-party dependencies here -->
- [None configured yet — add as dependencies are approved]

## Architecture Decisions Log

<!-- Quick reference linking to full ADRs in docs/registry/architecture/ -->
- [No ADRs yet — use /architecture-decision-production to create one]

## First-Battle Scope Boundary

- Build one polished, single-player battle between two Pokémon.
- Include a simple 3D arena, one fixed camera, two animated 2D Pokémon,
  four damaging moves per Pokemon, nature and Ability behavior, Fight, Bag,
  Pokemon, and Run flows, one Hyper Potion, one unavailable Revive, HP display,
  small reusable effects, and placeholder audio.
- Do not introduce GAS, replication, multiplayer, full CommonUI architecture,
  advanced rendering, overworld systems, a general Bag/Registered Items system,
  saving, quests, or unrelated Unreal subsystems without separate approval.
- Do not create the real `.uproject` without separate user approval.

## Engine Specialists

<!-- Written by /setup-engine when engine is configured. -->
<!-- Read by /code-review, /architecture-decision-production, /architecture-review-production, and team skills -->
<!-- to know which specialist to spawn for engine-specific validation. -->

- **Primary**: unreal-specialist
- **Language/Code Specialist**: unreal-specialist (C++) or ue-blueprint-specialist (Blueprint graphs)
- **Shader Specialist**: unreal-specialist (materials and shaders; no dedicated shader specialist)
- **UI Specialist**: ue-umg-specialist (basic UMG for the first battle)
- **Additional Specialists**: ue-gas-specialist and ue-replication-specialist exist but are outside the first-battle scope
- **Routing Notes**: Read `UE.md` and the UE 5.8.1 reference before advice. Use the primary specialist for broad engine and C++ decisions, Blueprint specialist for the BP/C++ boundary, and UMG specialist for the battle UI. Do not route to GAS or replication unless the user separately expands scope.

### File Extension Routing

<!-- Skills use this table to select the right specialist per file type. -->
<!-- If a row says [TO BE CONFIGURED], fall back to Primary for that file type. -->

| File Extension / Type | Specialist to Spawn |
|-----------------------|---------------------|
| Game code (`.cpp`, `.h`) | unreal-specialist |
| Shader / material files (`.usf`, `.ush`, Material assets) | unreal-specialist |
| UI / screen files (UMG Widget Blueprints) | ue-umg-specialist |
| Scene / level and general content assets (`.umap`, `.uasset`) | unreal-specialist |
| Native plugin/module files (`.uplugin`, `Build.cs`) | unreal-specialist |
| Blueprint graphs (`.uasset` Blueprint classes) | ue-blueprint-specialist |
| General architecture review | unreal-specialist |
