"""Frame the saved cottage for live review and restore the existing MCP add-on."""

from pathlib import Path
import bpy
from mathutils import Vector


source=Path(bpy.data.filepath)
if source.stem!='MC_House_Seabreeze_v2':
    raise RuntimeError('Review bootstrap is scoped to the new cottage material study')
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type=='VIEW_3D':
            space=area.spaces.active
            space.shading.type='MATERIAL'
            space.region_3d.view_location=(0,-.65,2)
            space.region_3d.view_distance=13
            space.region_3d.view_rotation=Vector((10,-14,9)).to_track_quat('Z','Y')
            space.overlay.show_overlays=False
if not hasattr(bpy.types,'BLENDERMCP_OT_StartServer'):
    bpy.ops.preferences.addon_enable(module='blender_mcp')
bpy.ops.blendermcp.start_server()
print('COTTAGE_READY_FOR_REVIEW',source,flush=True)
