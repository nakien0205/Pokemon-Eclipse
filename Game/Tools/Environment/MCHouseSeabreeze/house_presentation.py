"""Set up the source asset's removable preview stage, cameras and lighting."""

import bpy
from mathutils import Vector


def set_camera(scene,collection,name,position,target,scale):
    data=bpy.data.cameras.new(name+'_Lens')
    data.type='ORTHO'
    data.ortho_scale=scale
    data.lens=45
    obj=bpy.data.objects.new(name,data)
    collection.objects.link(obj)
    obj.location=position
    obj.rotation_euler=(Vector(target)-obj.location).to_track_quat('-Z','Y').to_euler()
    return obj


def create_preview(scene):
    collection=bpy.data.collections.new('90_PreviewOnly_DoNotExport')
    scene.collection.children.link(collection)
    scene.render.engine='CYCLES'
    scene.cycles.samples=32
    scene.cycles.use_denoising=True
    scene.render.resolution_x=1400
    scene.render.resolution_y=1200
    scene.render.resolution_percentage=100
    scene.render.image_settings.file_format='PNG'
    scene.render.film_transparent=False
    scene.world=bpy.data.worlds.new('Preview_SoftSky')
    scene.world.use_nodes=True
    background=next(n for n in scene.world.node_tree.nodes if n.type=='BACKGROUND')
    background.inputs['Color'].default_value=(.65,.76,.79,1)
    background.inputs['Strength'].default_value=.55
    scene.view_settings.view_transform='Standard'
    scene.view_settings.look='None'
    scene.view_settings.exposure=0
    scene.view_settings.gamma=1
    mesh=bpy.data.meshes.new('PreviewGround_Mesh')
    mesh.from_pydata([(-200,-200,-.035),(200,-200,-.035),(200,200,-.035),(-200,200,-.035)],[],[(0,1,2,3)])
    ground=bpy.data.objects.new('PreviewGround_NotAnAsset',mesh)
    collection.objects.link(ground)
    mat=bpy.data.materials.new('PreviewGround_Sage')
    mat.use_nodes=True
    shader=next(n for n in mat.node_tree.nodes if n.type=='BSDF_PRINCIPLED')
    shader.inputs['Base Color'].default_value=(.23,.29,.26,1)
    shader.inputs['Roughness'].default_value=1
    ground.data.materials.append(mat)
    for name,position,power,size in [('Preview_Key',(-5,-7,11),1450,7),
                                      ('Preview_Fill',(7,-2,7),650,6),
                                      ('Preview_Rim',(2,6,9),1050,5)]:
        data=bpy.data.lights.new(name,'AREA')
        data.energy=power
        data.shape='DISK'
        data.size=size
        obj=bpy.data.objects.new(name,data)
        collection.objects.link(obj)
        obj.location=position
        obj.rotation_euler=(Vector((0,-.7,1.8))-obj.location).to_track_quat('-Z','Y').to_euler()
    scene.camera=set_camera(scene,collection,'Preview_ThreeQuarter',(10,-14,10),(0,-.55,2.0),12.2)
    set_camera(scene,collection,'Preview_Rear',(-10,12,8),(0,-.25,2.0),12.0)
    set_camera(scene,collection,'Preview_GameHeight',(10,-18,10),(0,-.5,1.7),12.2)
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type=='VIEW_3D':
                space=area.spaces.active
                space.shading.type='MATERIAL'
                space.overlay.show_overlays=False
                space.region_3d.view_location=(0,-.6,2)
                space.region_3d.view_distance=13
                space.region_3d.view_rotation=Vector((10,-14,9)).to_track_quat('Z','Y')
                space.clip_end=1000
    return collection
