"""Author separate pixel-textured paths that connect StartTown's exterior."""
import sys, math
from pathlib import Path
import bpy
sys.path.insert(0,str(Path(__file__).resolve().parent))
from blender_asset_io import ROOT,material,mesh,export_group,preview,validate_saved
bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)
bpy.context.scene.unit_settings.system='METRIC'
bpy.context.scene.unit_settings.scale_length=1
earth=material('M_StartTown_Path',(.56,.43,.25),ROOT.parent/'Paths/Path_EarthBaseColor.png')
edge=material('M_StartTown_PathEdge',(.38,.34,.17))
paths={
 'Central': [(-4,0),(0,0),(9,0),(17,0),(22,0)],
 'HomeLane':[(0,-23),(0,-16),(0,-8),(0,0),(0,9),(0,16),(0,23)],
 'Route1':[(22,0),(25,-5),(26,-12),(29,-20),(34,-24),(40,-24)],
 'Route2':[(22,0),(25,5),(26,12),(29,20),(34,24),(40,24)],
}
objects=[]
for name,points in paths.items():
    verts=[]
    for i,(x,y) in enumerate(points):
        p=points[max(0,i-1)]; q=points[min(len(points)-1,i+1)]
        dx,dy=q[0]-p[0],q[1]-p[1]; length=math.hypot(dx,dy)
        nx,ny=-dy/length,dx/length
        for width,z in [(-2.15,2.80),(-1.93,2.81),(1.93,2.81),(2.15,2.80)]:
            # FBX flips Y on import: negate authoring Y to match the level.
            verts.append((x+nx*width,-(y+ny*width),z))
    faces=[]
    for i in range(len(points)-1):
        for j in range(3):faces.append((4*i+j,4*i+j+1,4*(i+1)+j+1,4*(i+1)+j))
    obj=mesh('SM_StartTown_Path'+name,verts,faces,earth,4)
    obj.data.materials.append(edge)
    for p in obj.data.polygons:p.material_index=0 if p.index%3==1 else 1
    objects.append(obj)
entries=[export_group(o.name,[o]) for o in objects]
preview('StartTown_Paths',(-50,-50,65),(15,0,2.8),78)
validate_saved('StartTown_Paths',entries)
