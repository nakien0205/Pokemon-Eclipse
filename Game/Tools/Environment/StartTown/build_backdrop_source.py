"""Create textured land continuation beyond the closed village boundaries."""
import sys
from pathlib import Path
import bpy
sys.path.insert(0,str(Path(__file__).resolve().parent))
from blender_asset_io import ROOT, material, mesh, export_group, preview, validate_saved
bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)
bpy.context.scene.unit_settings.system='METRIC'
bpy.context.scene.unit_settings.scale_length=1
grass=material('M_StartTown_BackdropGrass',(.2,.37,.06),ROOT.parent/'Ground/Alola_ground_turf_color.png')
objects=[]
for name,x0,x1,y0,y1 in [('North',40,140,-100,100),('West',-4,40,-100,-40),('East',-4,40,40,100)]:
    obj=mesh('SM_StartTown_Backdrop'+name,[(x0,y0,2.5),(x1,y0,2.5),(x1,y1,2.5),(x0,y1,2.5)],[(0,1,2,3)],grass,4)
    objects.append(obj)
entries=[export_group(o.name,[o]) for o in objects]
preview('StartTown_Backdrop',(-120,-120,160),(35,0,0),240)
validate_saved('StartTown_Backdrop',entries)
