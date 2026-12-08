"""Coordinate new source creation and export; never imports recovered artwork."""

from pathlib import Path
import json
import sys
import bpy

TOOLS=Path(__file__).resolve().parent
if str(TOOLS) not in sys.path:
    sys.path.insert(0,str(TOOLS))
from house_geometry import HouseGeometry
from house_materials import create_materials
from house_presentation import create_preview


OUTPUT=TOOLS.parents[2]/'SourceAssets'/'Environment'/'StartTown'/'MC_House_Seabreeze_v1'


def build_source():
    OUTPUT.mkdir(parents=True,exist_ok=True)
    blend=OUTPUT/'MC_House_Seabreeze_v1.blend'
    if blend.exists():
        raise RuntimeError('Source already exists; reopen it explicitly rather than replacing it')
    # The previous inspection contains only linked reference objects and an empty scene.
    if not bpy.app.background and (bpy.data.filepath or any(obj.library is None for obj in bpy.data.objects)):
        raise RuntimeError('Live work detected: preserve the current file before creating a new source')
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.name='MC_House_Seabreeze_v1'
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=1
    materials=create_materials(OUTPUT/'textures')
    objects=HouseGeometry(scene,materials).build()
    scene['asset_style_class']='Textured 3D'
    scene['direction']='Original seaside cottage in Gamma Emerald pixel-textured 3D style'
    scene['owner_direction']='Exterior only; different look; surprise me. 2026-10-23'
    scene['reference_policy']='Reference inspection only; all delivered geometry and pixels are new'
    scene['front_axis']='-Y'
    scene['units']='metres; FBX exports explicit metre scale'
    create_preview(scene)
    bpy.context.view_layer.update()
    for obj in bpy.context.view_layer.objects:
        obj.select_set(False)
    for obj in objects:
        obj.select_set(True)
    bpy.context.view_layer.objects.active=objects[0]
    fbx=OUTPUT/'SM_MC_House_Seabreeze_v1.fbx'
    bpy.ops.export_scene.fbx(filepath=str(fbx),use_selection=True,object_types={'MESH'},
                             apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
                             axis_forward='-Y',axis_up='Z',use_mesh_modifiers=True,
                             mesh_smooth_type='FACE',path_mode='COPY',embed_textures=True,
                             bake_anim=False,add_leaf_bones=False)
    for obj in objects:
        obj.select_set(False)
    scene.render.filepath=str(OUTPUT/'MC_House_Seabreeze_v1_Preview.png')
    for image in bpy.data.images:
        if image.source=='FILE' and image.packed_file:
            image.filepath='//textures/'+Path(image.filepath).name
    bpy.ops.wm.save_as_mainfile(filepath=str(blend))
    inventory={'asset':'MC_House_Seabreeze_v1','units':'metres','front':'-Y',
               'source_geometry':'Original, no recovered meshes imported',
               'source_pixels':'Original, no recovered textures sampled',
               'objects':[{'name':o.name,'collection':o.users_collection[0].name,
                           'vertices':len(o.data.vertices),'polygons':len(o.data.polygons)} for o in objects]}
    (OUTPUT/'object-inventory.json').write_text(json.dumps(inventory,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({'blend':str(blend),'fbx':str(fbx),'mesh_objects':len(objects),
                      'triangles':sum(sum(len(p.vertices)-2 for p in o.data.polygons) for o in objects),
                      'textures':len(materials)}))


if __name__=='__main__':
    build_source()
