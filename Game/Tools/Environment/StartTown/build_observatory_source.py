"""Author the beach observatory exterior and independently editable telescope."""
import math
import sys
from pathlib import Path
import bpy
from mathutils import Vector
sys.path.insert(0,str(Path(__file__).resolve().parent))
from blender_asset_io import ROOT, material, mesh, box, export_group, preview, validate_saved

bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)
bpy.context.scene.unit_settings.system='METRIC'
bpy.context.scene.unit_settings.scale_length=1
tex=ROOT.parent/'House'
wall=material('M_Observatory_Plaster',(.66,.72,.63))
trim=material('M_Observatory_Ivory',(.87,.86,.66))
roof=material('M_Observatory_TealRoof',(.08,.27,.31),tex/'T_House_BlueShingles.png')
base=material('M_Observatory_Stone',(.36,.38,.34),tex/'T_House_Foundation.png')
wood=material('M_Observatory_Wood',(.36,.19,.095),tex/'T_House_PorchWood.png')
glass=material('M_Observatory_Glass',(.09,.36,.39))
metal=material('M_Observatory_Brass',(.52,.38,.16))
dark=material('M_Observatory_DeepTeal',(.04,.15,.20))
parts=[]


def block(name,loc,size,mat):
    obj=box(name,loc,size,mat)
    parts.append(obj)
    return obj


block('StoneFoundation',(0,0,.22),(10,14,.44),base)
block('PlasterWalls',(0,0,2.6),(9.8,13.8,4.36),wall)
for z in [.55,1.5,2.5,3.5,4.5]:
    block('FrontSidingTrim_'+str(z),(-4.925,0,z),(.07,13.9,.045),trim)
for y in [-6.85,6.85]:
    for x in [-4.88,4.88]:
        block('CornerPost', (x,y,2.7),(.18,.18,4.5),trim)
# A closed roof with broad faces and visible shingle UVs.
verts=[(-5.4,-7.4,4.8),(5.4,-7.4,4.8),(0,-7.4,6.95),
       (-5.4,7.4,4.8),(5.4,7.4,4.8),(0,7.4,6.95)]
parts.append(mesh('BlueShingleRoof',verts,[(1,2,0),(5,4,3),(2,5,3,0),(1,4,5,2),(3,4,1,0)],roof,2))
block('RidgeCap',(0,0,6.96),(.18,15,.18),dark)
for x in [-5.4,5.4]:
    block('EaveFascia',(x,0,4.82),(.18,15,.2),trim)
# Door and porch are intentionally simple at the gameplay camera distance.
block('FrontDoor',(-4.96,0,1.65),(.12,1.65,2.5),wood)
for y in [-.91,.91]:
    block('DoorFrame',(-5.055,y,1.65),(.15,.16,2.75),trim)
block('DoorLintel',(-5.055,0,3.05),(.15,1.98,.18),trim)
block('DoorHandle',(-5.09,-.49,1.5),(.09,.09,.23),metal)
block('Porch',(-5.7,0,.32),(1.6,3.1,.32),wood)
for n in range(3):
    block('EntryStep_'+str(n),(-6.65-.34*n,0,.24-.08*n),(.38,3.2,.16),base)
for y in [-4.7,-2.8,2.8,4.7]:
    block('WindowGlass',(-4.96,y,2.7),(.09,1.35,1.65),glass)
    for off in [-.74,.74]:
        block('WindowUpright',(-5.04,y+off,2.7),(.13,.13,1.91),trim)
    for z in [1.78,2.65,3.62]:
        block('WindowRail',(-5.055,y,z),(.13,1.6,.13),trim)
    block('WindowMullion',(-5.06,y,2.7),(.14,.09,1.75),trim)
for y in [-6.94,6.94]:
    for x in [-2.7,2.7]:
        block('SideWindow',(x,y,2.7),(1.65,.09,1.55),glass)
        for z in [1.85,3.55]:
            block('SideWindowTrim',(x,y,z),(1.85,.13,.12),trim)
block('ObservatoryPlaque',(-5.08,0,3.9),(.12,2.5,.58),dark)
# Small brass star motif built into the exterior plaque.
for angle in [0,math.pi/2,math.pi/4,-math.pi/4]:
    ray=block('StarRay',(-5.16,0,3.9),(.05,.5,.07),metal)
    ray.rotation_euler.x=angle


def cylinder(name,loc,radius,depth,mat,vertices=16):
    bpy.ops.mesh.primitive_cylinder_add(vertices=vertices,radius=radius,depth=depth,location=loc)
    obj=bpy.context.object
    obj.name=name
    obj.data.materials.append(mat)
    return obj


domeparts=[cylinder('DomeDrum',(1.2,3,6.3),2,1.3,trim)]
vs=[]
segments=24
for ring in range(7):
    a=(math.pi/2)*ring/6
    for n in range(segments):
        t=2*math.pi*n/segments
        vs.append((1.2+2.15*math.cos(a)*math.cos(t),3+2.15*math.cos(a)*math.sin(t),6.92+1.8*math.sin(a)))
fs=[]
for ring in range(5):
    for n in range(segments):
        k=ring*segments+n
        fs.append((k,ring*segments+(n+1)%segments,(ring+1)*segments+(n+1)%segments,k+segments))
top=len(vs)
vs.append((1.2,3,8.72))
for n in range(segments):
    fs.append((5*segments+n,5*segments+(n+1)%segments,top))
fs.append(tuple(reversed(range(segments))))
domeparts.append(mesh('FacetedDome',vs,fs,roof,2))
mount=cylinder('SM_StartTown_TelescopeMount',(-.25,3,7.1),.4,1.4,metal)
direction=Vector((-1,0,1)).normalized()
tube=cylinder('SM_StartTown_TelescopeTube',(-1.3,3,8.1),.38,2.9,trim)
tube.rotation_euler=direction.to_track_quat('Z','Y').to_euler()
rim=cylinder('TelescopeRim',Vector((-1.3,3,8.1))+direction*1.4,.46,.23,metal)
rim.rotation_euler=tube.rotation_euler
lens=cylinder('SM_StartTown_TelescopeLens',Vector((-1.3,3,8.1))+direction*1.54,.37,.055,glass)
lens.rotation_euler=tube.rotation_euler
exports=[export_group('SM_StartTown_Observatory',parts),
    export_group('SM_StartTown_ObservatoryDome',domeparts),
    export_group('SM_StartTown_TelescopeMount',[mount]),
    export_group('SM_StartTown_TelescopeTube',[tube,rim]),
    export_group('SM_StartTown_TelescopeLens',[lens])]
preview('StartTown_Observatory',(-24,-27,23),(0,0,3.5),25)
validate_saved('StartTown_Observatory',exports)
