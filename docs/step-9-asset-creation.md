# Step 9 — Asset Creation

## Purpose and Scope

Create reusable environment source assets for Hau'oli Outskirts. This guide
covers source work only: it does not authorize Unreal import, map editing,
gameplay, PIE, or Git changes.

Use this guide as the complete default context for one named Step 9 asset task.
Do not load unrelated project documents, logs, GDDs, or source assets unless a
concrete missing fact requires them.

## Current Source Goal

Create the three confirmed missing Hau'oli Outskirts building exteriors, one
bounded family at a time:

1. `PokemonCenter_Exterior`
2. `TrainerSchool_Exterior`
3. `KukuiResearchLab_Exterior`

[USUM location evidence](https://www.wikidex.net/wiki/Afueras_de_Hauoli)
identifies the Pokemon Center, Trainer's School, and Professor Kukui's lab as
the three facility landmarks in addition to the already-created player house.
This goal covers reusable exterior source assets only. Interiors, shop or cafe
furnishing, gameplay use, Unreal import, map placement, collision, PIE, and Git
publication remain separate work.

Each family still completes its own research and style gates before authoring.
Do not merge the buildings into one asset: their form, role, and future map
placement remain independently editable.

## Research and Style Gates

Before reference inspection, Blender work, or file edits:

1. Launch an in-session, research-only ChatGPT Web / High subagent for the
   named asset's USUM form and placement role. It must not use a worktree,
   branch, checkout, projectless task, or separate session.
2. Read the saved Gamma Emerald baseline below. Refresh it only if the task
   needs an absent Gamma Emerald fact, public evidence materially changes, or
   the owner requests a refresh. Add refreshed evidence to this guide first.
3. Tell the owner the planned asset names, confirmed USUM facts, and the Gamma
   Emerald-style treatment before authoring. Research is not visual approval.

The USUM research prompt must request source links; confirmed form and placement
facts; a clear distinction between evidence and interpretation; useful variants;
and a bounded recommendation for the named task only.

The owner owns visual direction and acceptance. Preserve independently editable
objects, transforms, materials, textures, and alternate treatments whenever
they can have separate authoring responsibility.

## Saved Gamma Emerald 2.5D Style Baseline — 2026-09-18

Public developer material identifies Gamma Emerald as 2.5D pixel art in Unreal
Engine 5 with real-time lighting and a day/night system. Its public gameplay
uses an elevated oblique view and shows readable ground, vegetation, buildings,
fences, rocks, paths, shorelines, and water. Exact camera, shader, texture, and
asset-construction details are not public. Sources: [demo](https://undreamedpanic.itch.io/gamma-emerald-demo),
[developer gameplay](https://www.youtube.com/watch?v=EnhpRFwc_aU),
[early-access page](https://undreamedpanic.itch.io/gamma-emerald-ea), and
[trailer](https://www.youtube.com/watch?v=jRWxsfQEgY0).

Apply this as treatment, not as a claim that Solarus assets are Gamma Emerald
assets: elevated oblique readability, silhouette-first simplified geometry,
broad color/material regions, directional light separation, and
pixel-art-compatible detail at gameplay distance. Exact proportions, palettes,
materials, textures, lighting, and outlines remain owner decisions.

## Source Location and Naming

Store sources, exports, baked textures, and rebuild recipes under:

`Game/SourceAssets/Environment/`

Use meaningful names in the form `{asset name}_{meaningful suffix}`. The suffix
must state a real variant, role, or file purpose; never use `Final`, `New`, or
`Test`.

```text
Game/SourceAssets/Environment/
  Fences/
    Fence_WoodStraight/
      Fence_WoodStraight.blend
      Fence_WoodStraight.fbx
      Fence_WoodStraight_BaseColor.png
```

## Workflow and Handoff

1. Complete the research and style gates.
2. Create the bounded, owner-directed asset family in Blender.
3. Save editable `.blend` sources, required exports, textures, and rebuild
   recipes in the Environment source tree.
4. Reopen every source; verify independently authorable parts remain separately
   selectable and editable. When relevant, validate geometry, UVs, unit scale,
   and FBX reimport.
5. Hand off paths, variants, completed checks, evidence versus interpretation,
   and explicit deferrals.

An asset is ready for owner review only after the task-specific research and
saved-style gates are complete, sources reopen, naming and location comply, and
the handoff states what was and was not created.

## Completed Source Families

These records are a compact inventory, not authorization to modify the family.
Each new task still needs its own scope and research.

| Family | Location | Current result |
| --- | --- | --- |
| Fence | `Fences/` | Six editable wooden boundary/gate variants; gate leaves retain independent hinge pivots. |
| Bushes and flowers | `Bushes/`, `Flowers/` | Two bushes and four orchid colors; flowers are separate from bushes. |
| Rocks and cliffs | `RocksCliffs/` | Two boulders and three modular cliff pieces; breakable chunks and cliff layers are independent. |
| Paths | `Paths/` | Six accepted variants with independently editable restrained surface detail; pre-refinement backup retained. |
| Coast | `Coast/` | Fourteen owner-approved shoreline, beach, and water assets; clean and wet-foam treatments remain independent. |
| Small props | `SmallProps/` | Sign, item marker, and stair, each retained in pixel-shaded and `_FlatColor` forms. |
| Coastal palms | `Palms/` | Upright and shoreline-swept coconut palms; source-only handoff. |
| Grass and sprout | `Grass/`, `Sprouts/` | Rebuilt tall/short grass plus `Sprout_TwoLeaf`; pre-rebuild Grass backup retained. |
| Ground turf | `Ground/` | Upright, raised-pixel, and mixed turf variants; the later Unreal wind preview is separately recorded under `Ground/Wind/`. |
| Player house | `House/` | Proportional and compact owner-accepted exterior variants; source-only handoff. |

## Existing Sources Requiring Status Review

| Family | Location | Current known state |
| --- | --- | --- |
| Pokemon Center exterior | `PokemonCenter/` | Owner accepted the `SketchfabBackbone/` structure on 2026-09-20. Separate `GameplayRefinement/` pass adds screenshot-led facade details and brighter colors; awaiting owner review. 337 independent meshes, five previews, source/geometry/UV/FBX checks pass. Accepted backbone and rejected first design remain preserved. See `GameplayRefinement/PokemonCenter_GameplayEditing.md`. |
| Trees | `Trees/` | Editable tropical-canopy and palm sources exist, but this guide does not yet record a current owner-review or source-validation result for them. Verify that status before reuse rather than recreating them. |

Unless a record explicitly says otherwise, these are source-asset results only;
Unreal import, map placement, collision, animation, gameplay, PIE, and Git
publication remain separate tasks.
