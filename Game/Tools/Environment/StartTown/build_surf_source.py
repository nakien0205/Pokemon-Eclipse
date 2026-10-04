"""Author foam and damp sand following the beach slope instead of floating planes."""
import math,sys,bpy
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from blender_asset_io import ROOT,material,mesh,export_group,preview,validate_saved
bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete(use_global=False)
bpy.context.scene.unit_settings.system='METRIC'; bpy.context.scene.unit_settings.scale_length=1
foam=material('M_StartTown_SwashFoam',(.65,.87,.80))
wet=material('M_StartTown_DampSand',(.42,.39,.25))
objects=[]
for name,mat,isfoam in [('SwashFoam',foam,True),('DampSand',wet,False)]:
    verts=[]
    for i in range(513):
        y=-100+i*200/512
        shore=-28+.55*math.sin(y*.22)+.22*math.sin(y*.57)
        width=.16+.08*math.sin(y*1.7)+.05*math.sin(y*4.1)
        offsets=[.35-width,.35+width] if isfoam else [.05,1.2]
        for off in offsets:
            z=-.175*(1.3-off)+(.025 if isfoam else .012)
            verts.append((shore+off,y,z))
    faces=[(2*i,2*i+1,2*i+3,2*i+2) for i in range(512)]
    objects.append(mesh('SM_StartTown_'+name,verts,faces,mat,2))
entries=[export_group(o.name,[o]) for o in objects]
preview('StartTown_Surf',(-38,-16,18),(-28,0,0),32)
validate_saved('StartTown_Surf',entries)
