# Technical Preferences

## Engine & Language

- **Engine**: Unreal Engine 5.8.1 (changelist 56057345)
- **Language**: Blueprint Graph is the default for new behavior; C++ when Graph is insufficient. Existing C++ systems (BattleEngine) are stable libraries
- **Rendering**: Use ordinary UE 5.8 defaults until measured needs justify changes; no advanced rendering architecture is approved for the first battle
- **Physics**: No dedicated physics system is required for the first battle; use only basic engine collision if the design calls for it

## Input & Platform

- **Target Platforms**: Windows PC only
- **Input Methods**: Keyboard only for the current prototype; no mouse or touch gameplay
- **Primary Input**: Keyboard arrows plus C Confirm, X Cancel, and V Battle Info
- **Gamepad Support**: Frozen indefinitely until the project owner explicitly reopens controller work; not a current implementation or validation target
- **Touch Support**: None
- **Platform Notes**: Keep Unreal's `ABattlePlayerController` as minimal keyboard/HUD plumbing. See `docs/engineering/unreal/modules/input.md` for the current input contract.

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

- **Framework**: Unreal Automation; native tests in `Game/Source/PokemonSolarus/Private/Tests/`, named `PokemonSolarus.<Area>.<Feature>...`
- **Minimum Coverage**: [TO BE CONFIGURED after the battle architecture exists]
- **Required Tests**: Battle formulas, turn order, accuracy, fainting, input resolution, and a complete two-Pokémon battle flow; networking is not applicable

## Forbidden Patterns

- [None configured yet — add as architectural decisions are made]

## Allowed Libraries / Addons

- [None configured yet — add as dependencies are approved]

## Architecture Decisions Log

Full ADRs in `docs/architecture/adr/`; create new ones with `/architecture-decision-prototype`.

- ADR-0001 — data-driven battle runtime and fail-closed HUD
- ADR-0002 — battle encounter runtime authority and atomic resolution commit
- ADR-0003 — bounded uniform singles opponent policy (partly superseded by ADR-0005)
- ADR-0004 — four-move selector presentation composition
- ADR-0005 — bounded strategic singles opponent policy

## First-Battle Scope Boundary (historical)

The first battle is built (Battle Steps 1–7 accepted). The current milestone and
its scope are in `production/session-state/active.md`; the list below remains
the default exclusion set unless the user expands scope.

- Build one polished, single-player battle between two Pokémon.
- Include a simple 3D arena, one fixed camera, two animated 2D Pokémon,
  four damaging moves per Pokemon, nature and Ability behavior, Fight, Bag,
  Pokemon, and Run flows, one Hyper Potion, one unavailable Revive, HP display,
  small reusable effects, and placeholder audio.
- Do not introduce GAS, replication/multiplayer (planned later), full CommonUI
  architecture, advanced rendering, a general Bag/Registered Items system,
  saving, quests, or unrelated Unreal subsystems without separate approval.
  Overworld work is limited to the StartTown scope in `active.md`.

## Engine Specialists

- **Primary**: unreal-specialist
- **Language/Code Specialist**: unreal-specialist (C++) or ue-blueprint-specialist (Blueprint graphs)
- **Shader Specialist**: unreal-specialist (materials and shaders; no dedicated shader specialist)
- **UI Specialist**: ue-umg-specialist (basic UMG for the first battle)
- **Additional Specialists**: ue-replication-specialist and network-programmer exist for future multiplayer but are outside the first-battle scope
- **Routing Notes**: Read `UE.md` and the UE 5.8.1 reference before advice. Use the primary specialist for broad engine and C++ decisions, Blueprint specialist for the BP/C++ boundary, and UMG specialist for battle and overworld UI code-behind. Do not route to GAS or replication unless the user separately expands scope.

### File Extension Routing

| File Extension / Type | Specialist to Spawn |
|-----------------------|---------------------|
| Game code (`.cpp`, `.h`) | unreal-specialist |
| Shader / material files (`.usf`, `.ush`, Material assets) | unreal-specialist |
| UI / screen files (UMG Widget Blueprints) | ue-umg-specialist |
| Scene / level and general content assets (`.umap`, `.uasset`) | unreal-specialist |
| Native plugin/module files (`.uplugin`, `Build.cs`) | unreal-specialist |
| Blueprint graphs (`.uasset` Blueprint classes) | ue-blueprint-specialist |
| General architecture review | unreal-specialist |
