"""Author the shaped StartTown sand, 3D sea, and separate foam shoreline."""
import math
import sys
from pathlib import Path
import bpy
sys.path.insert(0, str(Path(__file__).resolve().parent))
from blender_asset_io import ROOT, material, mesh, export_group, preview, validate_saved

bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)
ROOT.mkdir(parents=True, exist_ok=True)
bpy.context.scene.unit_settings.system = 'METRIC'
bpy.context.scene.unit_settings.scale_length = 1

sand = material('M_StartTown_Sand', (.69,.52,.29),ROOT.parent/'Coast/Beach_Sand_Open/Beach_Sand_Open_Sand_BaseColor.png')
water = material('M_StartTown_Sea', (.035,.40,.47),ROOT.parent/'Coast/Water_Open/Water_Open_Water_BaseColor.png')
foam = material('M_StartTown_Foam', (.64,.91,.86))
wet = material('M_StartTown_WetSand', (.40,.38,.23))


def shore(y):
    return -28 + .55*math.sin(y*.22) + .22*math.sin(y*.57)


def strip(name, inland, seaward, mat, height):
    vertices = []
    for i in range(129):
        y=-100+i*200/128
        x=shore(y)
        vertices.extend([(x+inland,y,height),(x+seaward,y,height)])
    faces=[(2*i,2*i+2,2*i+3,2*i+1) for i in range(128)]
    return mesh(name,vertices,faces,mat,2)


# Closed beach slab, with a sandy slope entering the water.
vertices=[]
for i in range(129):
    y=-100+i*200/128
    x=shore(y)
    vertices.extend([(1,y,0),(x+1.3,y,0),(x-.7,y,-.35),(x-.7,y,-1.6),(1,y,-1.6)])
faces=[]
for i in range(128):
    for j in range(5):
        faces.append((5*i+j,5*(i+1)+j,5*(i+1)+(j+1)%5,5*i+(j+1)%5))
faces.extend([(4,3,2,1,0),tuple(640+j for j in range(5))])
beach=mesh('SM_StartTown_Beach',vertices,faces,sand,3)

# This is a tessellated 3D sea: waves have physical height even without animation.
vertices=[]
nx,ny=160,192
for i in range(nx+1):
    for j in range(ny+1):
        y=-160+j*320/ny
        x=-190+(i/nx)*(190+shore(y)+.4)
        fade=min(1,max(0,(-28-x)/7))
        z=-.18+fade*(.11*math.sin(x*.78+y*.11)+.055*math.sin(y*.6-x*.35))
        vertices.append((x,y,z))
faces=[]
for i in range(nx):
    for j in range(ny):
        k=i*(ny+1)+j
        faces.extend([(k,k+ny+1,k+ny+2),(k,k+ny+2,k+1)])
ocean=mesh('SM_StartTown_Sea3D',vertices,faces,water,5)
for polygon in ocean.data.polygons:
    polygon.use_smooth=False
shorefoam=strip('SM_StartTown_ShoreFoam',.06,-.22,foam,-.02)
wetsand=strip('SM_StartTown_WetSand',1.1,.05,wet,-.005)
exports=[export_group(obj.name,[obj]) for obj in [beach,ocean,shorefoam,wetsand]]
preview('StartTown_Coast',(-70,-60,60),(-28,0,0),90)
validate_saved('StartTown_Coast',exports)
