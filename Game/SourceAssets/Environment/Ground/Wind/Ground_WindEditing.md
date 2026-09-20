# Ground wind — Unreal editing

All three Ground versions are imported with adjustable material wind in
`/Game/Environment/Ground/Wind`. Each tile is 400 × 400 cm at scale 1.

## Open or place a version

Open the matching folder in Unreal's Content Browser, then open its Blueprint
to preview it, or drag the Blueprint into your level:

| Folder | Blueprint | Separate mesh components |
| --- | --- | --- |
| `Ground_TurfUpright` | `BP_Ground_TurfUpright_Wind` | Surface, Upright |
| `Ground_TurfRaisedPixels` | `BP_Ground_TurfRaisedPixels_Wind` | Surface, RaisedPixels |
| `Ground_TurfMixed` | `BP_Ground_TurfMixed_Wind` | Surface, Upright, RaisedPixels |

The viewport must have Realtime enabled to show wind. Keep the main Unreal
window restored; a minimized main window suspended asset-preview updates during
this session. No Play or Simulation button is needed for asset preview.

## Adjust the wind

Open `Wind/Materials/MI_Ground_<version>_<treatment>` — for example
`MI_Ground_TurfMixed_Upright`. Expand **Wind** and adjust:

| Parameter | Upright default | Raised-pixel default | Effect |
| --- | --- | --- | --- |
| `WindStrength` | 0.06 | 0.012 | Amount of sway. Set to 0 to stop it. |
| `WindSpeed` | 0.6 | 0.6 | Rate of movement. |

The mixed version has independent upright and raised-pixel material instances.
Changing one instance affects every mesh using that instance. For an individual
placed tile, duplicate its material instance and assign the duplicate to that
tile's grass component under **Materials**.

The **Wind Mask / WindHeightCm** setting describes the geometry, rather than the
breeze: 7.8 for upright blades and 2.2 for raised pixels. Leave it at these values
unless changing mesh height. It uses mesh-local space, so moving or rotating a
tile does not move its root mask. The bottom 0.001 cm is fixed, and influence
increases toward the top. Heights are clamped to at least 0.1 cm internally.

`M_GroundGrassWind` contains the editable native material graph. It uses Epic's
`SimpleGrassWind`, which provides general, non-directional sway. This is native
Unreal material animation; the FBX files contain static geometry and do not
contain an animation clip. No rig, skeletal animation, actor Tick logic, or
external animation plug-in is needed.

`M_GroundSurface` keeps the base flat and stationary. The grass material limits
displacement to 3 cm, with matching mesh bounds padding. Very high strength
values will reach that limit; adjust the material limit and mesh bounds together
if deliberately extending it.

## Source preservation and export copies

The owner approved combining only the Unreal grass copies, per treatment and
per tile. Seven runtime meshes replace 2,278 individually editable source
meshes; the base surfaces remain separate. The original Blender files are
unchanged and their grass parts remain independent.

`Ground_WindExport.py` creates the seven FBX files here and the seven-color
palette texture. Grass uses one material slot per treatment. It also exports
vertex-color weights for reuse, but the final Unreal material derives its mask
from local height: the editor's FBX import defaults ignored vertex colors.
Consequently, reimporting with that default cannot unpin the roots.

Blender changes require exporting again and reimporting the matching Unreal
mesh. Unreal material changes do not update Blender. Preserve each mesh's local
root plane at Z=0 when changing its geometry.

The authoring scripts under `Game/Tools/Environment/GroundWind` run through
Epic's Programmatic Toolset (`execute_tool_script`), not ordinary Python. For a
fresh empty destination, the recorded order is `create_material_nodes.py`,
`import_assets.py`, `configure_material_inputs.py`, `finish_materials.py`,
`create_root_mask.py`, `finish_root_mask.py`, `create_blueprints.py`, then
`finish_blueprints.py`. Creation scripts are not intended to overwrite an
existing authored destination. `validate_assets.py` checks the finished assets.

## Validation and owner check

`Ground_WindValidation.json` records successful material and Blueprint compile,
mesh/material/component assignments, parameter readback, bounds padding, saved
state for all 23 Unreal assets, and unchanged Blender source hashes. All three
Blueprint previews rendered; time-separated upright and raised-pixel captures
show movement. Setting raised-pixel strength to zero stopped it, and its default
was restored. The base surface remained stationary in the inspected previews.
The adjacent `*_Wind_Editor*.png` files are actual editor captures.

**PIE is still for the owner to verify:**

1. Place the three Blueprints side by side in a suitable test level, at scale 1.
2. Start PIE yourself and watch for at least ten seconds from the intended game
   camera. Upright blades should sway, raised pixels should move more gently,
   and the mixed version should show both. Ground surfaces and roots should stay
   fixed, with no grass disappearing as the camera moves.
3. Stop PIE yourself. Set one grass instance's strength to 0 and run again: that
   treatment should be still. Restore its default afterward.
4. Report the version and parameter values, with a short clip if motion looks
   wrong, roots slide, shadows flicker, or grass disappears.

The owner passed PIE testing and accepted the visual motion for all three Ground
versions on 2026-09-19. No project map was modified for this wind task.

References: [Epic's wind function documentation](https://dev.epicgames.com/documentation/en-us/unreal-engine/world-position-offset-material-functions-in-unreal-engine)
and [local-position material expression](https://dev.epicgames.com/documentation/en-us/unreal-engine/vector-material-expressions-in-unreal-engine).
