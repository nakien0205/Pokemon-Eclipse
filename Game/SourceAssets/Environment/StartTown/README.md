# StartTown exterior sources

The owner delegated exterior art decisions for this task on 2026-09-30.
Characters remain 2D. Buildings, coast, vegetation and stairs are 3D with pixel
textures. Existing HauoliOutskirts environment assets and their local source
textures are reused; no new external asset downloads were introduced.

## Editing

- `StartTown_Observatory.blend`: house shell, dome, telescope mount, tube and
  lens. The five exports are independent actors in the level. The house is
  intentionally closed; interiors and story interactions are future work.
- `StartTown_Coast.blend`: beach, wet sand, foam and tessellated sea. Each is
  exported separately. The sea has real vertex relief, not a flat card.
- `StartTown_Paths.blend`: central path, home lane and two route approaches.
- `StartTown_Backdrop.blend`: three separate landscape extensions behind trees.
- `StartTown_HouseProportionalRepaired.blend` and `StartTown_HouseCompactRepaired.blend`:
  local house versions with outward-facing surfaces and duplicate porch parts removed.
- `StartTown_Surf.blend`: sloped shoreline foam and wet sand, following the beach.
- Each source has a rendered preview and a JSON source/export validation report.
  Texture images are packed into the blend files and exported beside the FBXs.

The source scripts live in `Game/Tools/Environment/StartTown`. Blender source
units are metres; imported Unreal coordinates are centimetres. Path/backdrop
meshes carry world-relative coordinates intentionally and are placed at origin.
The coast actors share a -400cm X placement offset.

## Unreal authoring surfaces

Open `/Game/Maps/Overworld/StartTown`. The Outliner `StartTown` folders separate
buildings, coast, paths, planting, lighting, stairs and collision. All visible
objects are rendered and editable in the level viewport without PIE.

New content is under `/Game/Environment/StartTown`. `Beach` uses its `Extended`
mesh to continue beyond the playable boundary. Earlier foam, wet-sand and sea
exports are retained as unused authoring versions.

The current beach uses `Beach/MI_StartTown_UnrealSand`, a project-owned instance
of Epic's `/Landmass/Landscape/OldPrototype_BP/Mats/Preview/SandMesh`. It exposes
Sand Albedo, Sand Roughness and detail scale/normal parameters. The existing
extended beach mesh supplies the shape; its old Blender-exported material is
replaced by this Unreal material. Epic's parent asset is unchanged.

The owner replaced the Blender sea direction with Unreal's native ocean.
`ST_UnrealOcean` is a Water Body Ocean using Epic's
`/Water/Materials/WaterSurface/Water_Material_Ocean` and
`/Water/Waves/GerstnerWaves_Ocean`. `ST_OceanWaterZone` owns native water meshing
and the far horizon. Select these actors under `StartTown/Coast/NativeOcean` to
edit the water. The beach's `BeachWaterTerrain` component supplies terrain depth
to the water renderer. Landscape modification is disabled.

The old `ST_Sea3D`, `ST_ShoreFoam` and `ST_WetSand` actors were removed. Their
source exports and materials are historical and unused; do not reimport or rerun
the old sea authoring scripts into the current map. A separate beach support and
shoreline boundary retain responsibility for walking collision.

`ST_ExteriorLook` owns exposure/bloom settings; the existing DirectionalLight
and SkyLight own scene lighting. StartTownCamera uses the recovered original
Perspective projection, 90-degree field of view and -25-degree pitch. Its original
offset from the player is preserved at the new spawn; its follow Graph is unchanged.
Both village houses are static, with physics simulation disabled. Ground tiles
remain at scale 1.

Invisible collision actors are in `StartTown/Collision`; reveal their mesh
visibility temporarily to inspect placement, or use collision visualization.
The thirteen stair treads use 20cm rises. House interior blockers close the
three buildings for this exterior-only delivery.

Do not blindly rerun the composition/import scripts over later owner edits.
They document this authoring pass, and some initial import steps require new
asset names. Reimport a selected mesh in Unreal when revising its source.

## Owner PIE check

Only the owner runs PIE. Start from the saved StartTown map with the existing
StartTownPlayer and camera. Walk from the player house along the home lane,
through the centre to both closed route gates, then down and up the central
stairs. Walk around the observatory and approach the shoreline and side edges.

Expected: a 2D character, continuous floors, usable stairs without jumping,
closed routes/interiors, blocked cliff and water edges, stable camera following,
the original low camera angle, fixed upright houses, a closed observatory roof,
and moving native Unreal ocean waves. Stand beside the player house
for ten seconds, then walk against its exterior: it must not rise or tip.
Failures include spawning stuck, feet sinking or
floating, slipping through blockers, blocked open paths, missing surfaces,
flicker, unacceptable framing or unreadable pixel textures. Report the location,
movement direction and a screenshot or clip for any failure. Editor traces do
not replace this movement and visual acceptance check.
