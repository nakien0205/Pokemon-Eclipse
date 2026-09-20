"""Editable review cameras and lighting, isolated from the exported asset."""
from pathlib import Path
import sys
import bpy
from mathutils import Vector

ROOT=Path(__file__).resolve().parent
if str(ROOT) not in sys.path:
    sys.path.insert(0,str(ROOT))
import PokemonCenter_Geometry as G
VIEWS={
    'ThreeQuarter':((-12,-18,12.5),15.1),
    'Front':((0,-23,8.2),12.8),
    'Side':((-23,-.1,10.5),12.8),
    'Rear':((12,18,12),15.1),
}


def aim(obj,point):
    obj.rotation_euler=(Vector(point)-obj.location).to_track_quat('-Z','Y').to_euler()


def setup(scene,materials):
    c=bpy.data.collections.new('PC_ReviewOnly')
    scene.collection.children.link(c)
    G.box('PC_Review_Ground',(0,0,-.10),(200,200,.16),materials['Ground'],c)
    for name,(position,scale) in VIEWS.items():
        data=bpy.data.cameras.new('PC_Review_Camera_'+name)
        data.type='ORTHO'
        data.ortho_scale=scale
        obj=bpy.data.objects.new(data.name,data)
        c.objects.link(obj)
        obj.location=position
        aim(obj,(0,-.25,2.75))
    for name,position,power,size in [('Key',(-5,-8,13),2600,7),('Fill',(7,-2,9),1300,8),('Rim',(1,8,12),1900,6)]:
        data=bpy.data.lights.new('PC_Review_'+name,'AREA')
        data.energy=power
        data.shape=next(i.identifier for i in data.bl_rna.properties['shape'].enum_items if i.identifier=='DISK')
        data.size=size
        obj=bpy.data.objects.new(data.name,data)
        c.objects.link(obj)
        obj.location=position
        aim(obj,(0,0,2))
    world=bpy.data.worlds.new('PC_Review_World')
    world.use_nodes=True
    bg=next(n for n in world.node_tree.nodes if n.type=='BACKGROUND')
    bg.inputs['Color'].default_value=(.45,.58,.66,1)
    bg.inputs['Strength'].default_value=.65
    scene.world=world
    try:
        scene.render.engine='BLENDER_EEVEE'
    except TypeError as exc:
        raise RuntimeError('Select a supported render engine: '+str(exc))
    scene.render.resolution_x=1100
    scene.render.resolution_y=900
    scene.render.resolution_percentage=100
    scene.render.image_settings.file_format='PNG'
    scene.render.film_transparent=False
    scene.camera=scene.objects['PC_Review_Camera_ThreeQuarter']
    # Studio helpers stay editable but do not obscure the modeling viewport.
    for obj in c.objects:
        obj.hide_set(True)
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            area.spaces.active.shading.type='MATERIAL'
            area.spaces.active.overlay.show_overlays=False
            view=area.spaces.active.region_3d
            view.view_rotation=scene.camera.rotation_euler.to_quaternion()
            view.view_distance=18
            view.view_location=(0,0,2.8)
    return c


def render_views(scene,names=None):
    for name in names or VIEWS:
        scene.camera=scene.objects['PC_Review_Camera_'+name]
        scene.render.filepath=str(ROOT/('PokemonCenter_Exterior_'+name+'.png'))
        bpy.ops.render.render(write_still=True,scene=scene.name)
    scene.camera=scene.objects['PC_Review_Camera_ThreeQuarter']


if __name__=='__main__':
    render_views(bpy.data.scenes['PC_Exterior'])
