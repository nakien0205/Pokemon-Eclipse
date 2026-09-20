"""Review-only studio and five cameras for checking the copied structural design."""
from pathlib import Path
import sys
import bpy
from mathutils import Vector

ROOT=Path(__file__).resolve().parent
sys.path.insert(0,str(ROOT))
import PokemonCenter_BackboneGeometry as B

VIEWS={'ThreeQuarter':((-11,-17,12),13.4),'Front':((0,-24,8.5),11.9),
       'Side':((-24,0,9.5),12.1),'Rear':((10,18,11),13.0),'Top':((0,0,25),11.6)}


def comparison_cameras(scene):
    for name,position in {'Front':(0,-18,6.9),'ThreeQuarter':(-10,-15,6.9),
                          'Side':(-18,0,6.9),'Rear':(0,18,6.9)}.items():
        camera=scene.objects['PCSV_Review_'+name]
        camera.data.type='PERSP'
        camera.data.lens=48
        camera.location=position
        aim(camera,(0,-.2,2.8))


def aim(obj,target):
    obj.rotation_euler=(Vector(target)-obj.location).to_track_quat('-Z','Y').to_euler()


def setup(scene,m):
    c=B.collection(scene,'PCSV_ReviewOnly')
    B.G.box('PCSV_Review_Ground',(0,0,-.085),(2000,2000,.14),m['Ground'],c)
    for name,(position,scale) in VIEWS.items():
        data=bpy.data.cameras.new('PCSV_Review_'+name)
        data.type='ORTHO'
        data.ortho_scale=scale
        obj=bpy.data.objects.new(data.name,data)
        c.objects.link(obj)
        obj.location=position
        aim(obj,(0,-.25,2.8) if name!='Top' else (0,-.3,0))
    for name,position,power,size in [('Key',(-5,-8,13),1500,7),('Fill',(7,-4,9),650,8),('Rim',(2,8,12),1000,6)]:
        data=bpy.data.lights.new('PCSV_Review_'+name,'AREA')
        data.energy=power
        data.size=size
        obj=bpy.data.objects.new(data.name,data)
        c.objects.link(obj)
        obj.location=position
        aim(obj,(0,0,2.5))
    world=bpy.data.worlds.new('PCSV_Review_World')
    world.use_nodes=True
    node=next(n for n in world.node_tree.nodes if n.type=='BACKGROUND')
    node.inputs['Color'].default_value=(.7,.8,.9,1)
    node.inputs['Strength'].default_value=.45
    scene.world=world
    scene.render.engine='BLENDER_EEVEE'
    scene.render.resolution_x=1100
    scene.render.resolution_y=800
    scene.render.resolution_percentage=100
    scene.render.image_settings.file_format='PNG'
    # Standard is verified in the installed Blender 5.2 OCIO config; preserves saturation.
    scene.view_settings.view_transform='Standard'
    scene.view_settings.exposure=-.30
    scene.camera=scene.objects['PCSV_Review_ThreeQuarter']
    for obj in c.objects:
        obj.hide_set(True)
    frame_view(scene)


def frame_view(scene):
    if bpy.context.screen:
        for area in bpy.context.screen.areas:
            if area.type=='VIEW_3D':
                area.spaces.active.shading.type='MATERIAL'
                area.spaces.active.overlay.show_overlays=False
                view=area.spaces.active.region_3d
                view.view_rotation=scene.camera.rotation_euler.to_quaternion()
                view.view_location=(0,0,2.9)
                view.view_distance=17


def render(scene,names=None):
    bpy.context.window.scene=scene
    comparison_cameras(scene)
    for name in names or VIEWS:
        scene.camera=scene.objects['PCSV_Review_'+name]
        scene.render.filepath=str(ROOT/('PokemonCenter_SketchfabBackbone_'+name+'.png'))
        bpy.ops.render.render(write_still=True,scene=scene.name)
    scene.camera=scene.objects['PCSV_Review_ThreeQuarter']


if __name__=='__main__':
    render(bpy.data.scenes['PCSV_Exterior'])
