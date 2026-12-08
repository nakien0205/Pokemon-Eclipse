"""Repair this cottage's coincident joins and construct real deck and footing parts."""

from collections import defaultdict
import math
import bpy
import bmesh


def remove_object(obj):
    data=obj.data
    bpy.data.objects.remove(obj,do_unlink=True)
    if data.users==0:
        bpy.data.meshes.remove(data)


def remove_cell_interfaces(obj):
    bm=bmesh.new()
    bm.from_mesh(obj.data)
    duplicates=defaultdict(list)
    for face in bm.faces:
        key=tuple(sorted(tuple(round(v,6) for v in vertex.co) for vertex in face.verts))
        duplicates[key].append(face)
    internal=[face for faces in duplicates.values() if len(faces)>1 for face in faces]
    bmesh.ops.delete(bm,geom=internal,context='FACES_ONLY')
    bmesh.ops.remove_doubles(bm,verts=list(bm.verts),dist=1e-6)
    bmesh.ops.delete(bm,geom=[edge for edge in bm.edges if not edge.link_faces],context='EDGES')
    bmesh.ops.delete(bm,geom=[vertex for vertex in bm.verts if not vertex.link_edges],context='VERTS')
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bm.to_mesh(obj.data)
    bm.free()
    obj.data.update()


def repair_existing_joints(builder):
    scene=builder.scene
    for obj in list(scene.objects):
        if obj.name.startswith('Wall_') and obj.type=='MESH' and obj.name in ('Wall_Front','Wall_Back','Wall_West','Wall_East'):
            remove_cell_interfaces(obj)
        if obj.name.startswith('Wall_CornerPost_'):
            for vertex in obj.data.vertices:
                vertex.co.x*=.24/.18
                vertex.co.y*=.24/.18
        if obj.name.endswith('_Crossbar'):
            center=obj.location.copy()
            axis=1 if obj.name.startswith(('West_','East_')) else 0
            size=list(obj.dimensions)
            width=size[axis]
            half_width=(width-.055)/2
            name=obj.name
            group=obj.users_collection[0].name
            for sign,label in [(-1,'Negative'),(1,'Positive')]:
                position=center.copy()
                position[axis]+=sign*(width+.055)/4
                part_size=size[:]
                part_size[axis]=half_width
                builder.box(name+'_'+label+('X' if axis==0 else 'Y'),position,part_size,'ivory',group)
            remove_object(obj)
            continue
        if obj.name in ('Veranda_RailWest_Cap','Veranda_RailEast_Cap'):
            old_width=obj.dimensions.x
            for vertex in obj.data.vertices:
                vertex.co.x*=(old_width-.144)/old_width
        if obj.name in ('Entry_JambWest','Entry_JambEast'):
            for vertex in obj.data.vertices:
                vertex.co.z*=2.08/2.12
            obj.location.z-=.02
    # Butt-jointed fascia boards; no same-plane corner intersection.
    for label,y in [('Front',-3.0),('Back',3.0)]:
        builder.box('MainFascia_'+label,(0,y,3.15),(8.0,.12,.18),'timber','02_RoofUnderlays')
    for label,x in [('West',-3.94),('East',3.94)]:
        builder.box('MainFascia_'+label,(x,0,3.15),(.12,5.88,.18),'timber','02_RoofUnderlays')


def build_deck_boards(builder):
    length=7.04
    depth=1.78
    rows=12
    for row in range(rows):
        y=-4.21+(row+.5)*depth/rows
        joint=-.48 if row%2 else .48
        cuts=[-length/2,joint,length/2]
        for index,(start,end) in enumerate(zip(cuts,cuts[1:]),1):
            builder.box('DeckBoard_R%02d_P%d'%(row+1,index),((start+end)/2,y,.435),
                        (end-start-.006,depth/rows-.006,.11),'planks','03_DeckBoards')


def stone_course(builder,label,start,end,z,height,width=.53):
    # The exposed face is a sequence of real, individually selectable stone blocks.
    from mathutils import Vector
    start,end=Vector(start),Vector(end)
    axis=end-start
    count=math.ceil(axis.length/width)
    for i in range(count):
        a=start.lerp(end,i/count)
        b=start.lerp(end,(i+1)/count)
        center=(a+b)/2
        center.z=z+height/2
        size=(axis.length/count-.006,.14,height) if abs(axis.x)>abs(axis.y) \
             else (.14,axis.length/count-.006,height)
        builder.box(label+'_%02d'%(i+1),center,size,'stone','00_StoneBlocks')


def build_foundation(builder):
    builder.box('Foundation_MortarCore',(0,0,.21),(6.82,5.02,.38),'mortar','00_Foundation')
    builder.box('Veranda_MortarCore',(0,-3.335,.19),(6.70,1.45,.34),'mortar','00_Foundation')
    for row in range(2):
        z=row*.21
        height=.204
        for label,a,b in [('HouseWest',(-3.44,-2.61,0),(-3.44,2.61,0)),
                          ('HouseEast',(3.44,-2.61,0),(3.44,2.61,0)),
                          ('HouseBack',(-3.37,2.54,0),(3.37,2.54,0)),
                          ('HouseFront',(-3.37,-2.54,0),(3.37,-2.54,0)),
                          ('VerandaFront',(-3.45,-4.09,0),(3.45,-4.09,0)),
                          ('VerandaWest',(-3.38,-4.02,0),(-3.38,-2.61,0)),
                          ('VerandaEast',(3.38,-4.02,0),(3.38,-2.61,0))]:
            stone_course(builder,'Stone_'+label+'_R%d'%(row+1),a,b,z,min(height,.38-z))


def build_stairs(builder):
    for index in range(3):
        front=-5.11+index*.30
        top=.16*(index+1)
        builder.box('Entry_Riser%d'%(index+1),(-.82,front+.15,(top-.04)/2),
                    (1.48,.30,top-.04),'stone','05_Entry')
        builder.box('Entry_Tread%d'%(index+1),(-.82,front+.15,top-.02),
                    (1.52,.30,.04),'sandstone','05_Entry')


def normalize_mesh_normals(scene):
    for obj in scene.objects:
        if obj.type!='MESH' or obj.name.startswith('Preview'):
            continue
        bm=bmesh.new()
        bm.from_mesh(obj.data)
        bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
        bm.to_mesh(obj.data)
        bm.free()
        obj.data.update()
