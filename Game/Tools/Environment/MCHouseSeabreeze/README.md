# Seabreeze cottage source tools

Bounded Blender source authoring and the owner-authorized Unreal replacement
of `ST_PlayerHouse`. Gameplay and recovered artwork remain outside this task.

File responsibilities:

- `pixel_textures.py`: original deterministic first-pass pixel painting.
- `house_geometry.py`: independent cottage mesh parts and their UVs.
- `house_materials.py`: first-pass texture/material connections.
- `house_presentation.py`: removable preview stage, cameras and lights.
- `build_source.py`: coordinate first source creation, save and export.
- `revise_materials.py`: preserve v1 and create the separate v2 material study.
- `bake_material_study.py`: preserve native graphs and bake portable diffuse maps.
- `validate_source.py`: reopened-source mesh/UV/scale and FBX round-trip checks.
- `render_source.py`: front and reverse source renders.
- `open_review.py`: frame v2 in the live editor and start the installed MCP server.
- `surface_finishes.py`: original surface-only pixel finishes, with the darker
  owner-selected review palette.
- `roof_tiles.py`: independent thick roof tiles and fitted ridge/hip caps.
- `house_joint_repairs.py`: this house's clean wall/window/rail joints and real
  deck, footing and stair parts.
- `build_physical_parts.py`: coordinate v3 creation from preserved v2.
- `mesh_surface_contacts.py`: positive-area coplanar conflict audit, with a
  bounded centroid-ray visibility classification.
- `apply_review_palette.py`: preserve live work and match the reference palette
  plus scene-lit rendered inspection mode.
- `seat_ridge_caps.py`: one-time live seating correction for the reported slit.

Geometry helpers are local to the house builder. No gameplay contracts, state,
RNG or public APIs are changed. No automated test suite is added.

The committed source is
`Game/SourceAssets/Environment/StartTown/MC_House_Seabreeze_v3/`; the earlier
`MC_House_Seabreeze_v1/` and `_v2/` folders are local only (git-ignored). Do not rerun creation/revision over an existing source.
The build/revision/bake entry points deliberately stop on existing outputs.
For validation, run Blender in background with the selected saved `.blend`
followed by `--python` and `validate_source.py`. Run `render_source.py` the same
way for visual evidence. Read the resulting `validation.json`; Blender's exit
status alone does not prove checks passed.

V1's texture direction was owner-rejected. V2 remains a visual study pending
owner judgment. Passing source checks is not visual acceptance or Unreal proof.

V3 supersedes v2 for current review. Its creation entry point stops on an
existing source; `--replace-unreviewed-v3` is only for regenerating an unreviewed
agent draft. Do not use that option over owner edits. The two live correction
scripts preserve the live geometry, selection and view rather than rebuilding
from the older source. `seat_ridge_caps.py` stops if already applied. V3's
validation adds exposed coplanar conflicts and 101 rays through the reported
ridge opening. These checks are scoped to this house, not a general asset audit.

Unreal import scripts export the latest saved owner source without rebuilding
it, inspect native imported mesh dimensions/pivots/triangles, configure surface
textures, attach independent mesh components to the existing actor, fit simple
collision and save only the new content folder plus StartTown. Each script
owns the workflow named by its filename. `snapshot_unreal_house.py` records
the pre-change scene. `probe_unreal_house_ground.py` measured local terrain
and exposed the obsolete interior blocker before it was replaced. MCP scripts
run through the existing `StartTown/editor_rpc.py` official editor connection.

Current import evidence is in `production/evidence/player-house-import-20261023/`.
The owner's saved source hash is recorded in `unreal-export/parts.json`. The
new folder contains 697 assets; current house geometry has 665 parts and 19,608
triangles. Saving succeeded and background throttling was restored. Final
editor image inspection and saved/reopened collision validation remain pending
after Computer Use was stopped with Escape. Do not rerun assembly scripts over
the placed components. Never regenerate v3 over the owner's edits.
