# Asset Creation

This contract governs every Solarus asset created in Blender. Visual decisions
remain owner-controlled.

## Start an asset task

Research comes first when an asset represents a real Pokemon-world form or
placement. Research informs the visual proposal; it never replaces it.

The owner may provide visual references. When none exist, the agent presents
three to five visual concept images. Written descriptions alone are not
acceptable visual proposals. Blender authoring begins only after the owner
approves a reference or concept image.

Before authoring, each asset declares one style class: `2.5D`, `Textured 3D`,
or `Hybrid`. Decide the class asset by asset and record approved decisions in a
living asset-style registry.

## Author assets

Use the existing Blender setup by default. Installing or using a new Blender
add-on, MCP server, automation repository, or external asset source requires
explicit owner approval first.

Create only the approved asset. Do not add a city, biome, set dressing, or
decorative complexity that is not in the approved visual direction.

Keep independently useful parts independently editable. The editable `.blend`
is the durable source, even when automation or Blender Python assists
construction.

### Physical parts and surface textures

Owner direction, 2026-10-23: a texture must not stand in for another distinct
physical object. Model roof tiles, ridge caps, deck boards, stone blocks,
frames and other separately identifiable construction parts as independent
geometry. Textures describe the material finish of those parts; they must not
paint a collection of parts onto a flat substitute.

Check how parts fit together, not only each mesh in isolation. Avoid exposed,
same-facing coplanar overlaps, duplicate internal faces and accidental
intersections. Physical lap joints must have real thickness and fit; visible
gaps must not be hidden by a flattering preview angle. Inspect close views
and low angles as well as the whole asset. A closed mesh and a successful
FBX round trip do not prove clean assembly.

The owner's Blender inspection view must use the preview's scene lights,
world and color management when comparing appearance. Material Preview's
separate studio environment is not equivalent to a rendered scene view.

## Deliverables and validation

Every completed source asset includes an editable `.blend`, FBX export,
required textures, one preview image showing the whole asset, animation files
or data when animation exists, and a validation record.

The default is one preview. Additional images are required only when that image
cannot prove a required feature, such as modular connections, animation, or a
relevant unseen side.

Every source asset must pass save/reopen, mesh, UV, scale, and FBX round-trip
checks. Animated assets also require playback validation. Complex, modular, or
animated assets require a short editing note.

## Completion gates

Asset progress has three separate gates:

1. **Blender/source completion** — source files and required validation pass.
2. **Unreal import** — imported Unreal assets are verified separately.
3. **Owner visual acceptance** — the owner accepts the visible result.

Passing one gate does not pass another. Source completion does not imply Unreal
import or visual acceptance. Imported assets are not visually accepted until
the owner says so. Preserve useful rejected variants rather than overwriting
them.
