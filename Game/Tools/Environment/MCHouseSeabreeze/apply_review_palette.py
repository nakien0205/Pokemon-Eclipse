"""Match the owner's darker reference and use the render's lighting in the live viewport."""

from pathlib import Path
import sys
import bpy


TOOLS=Path(__file__).resolve().parent
if str(TOOLS) not in sys.path:
    sys.path.insert(0,str(TOOLS))
from surface_finishes import make_finishes


def apply_review_palette():
    source=Path(bpy.data.filepath)
    if source.stem!='MC_House_Seabreeze_v3':
        raise RuntimeError('Review palette applies only to the current v3 source')
    scene=bpy.context.scene
    # Preserve live work, including the owner's current viewing position, before this change.
    bpy.ops.wm.save_as_mainfile(filepath=str(source.parent/(source.stem+'_BeforeLightingMatch.blend')),copy=True)
    make_finishes(source.parent/'textures')
    scene['review_palette']='Darker palette selected by owner reference on 2026-10-23; explicit sRGB values'
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            shade=area.spaces.active.shading
            shade.type='RENDERED'
            shade.use_scene_lights_render=True
            shade.use_scene_world_render=True
    scene.cycles.preview_samples=32
    scene.cycles.use_preview_denoising=True
    selected=list(bpy.context.selected_objects)
    active=bpy.context.view_layer.objects.active
    for obj in scene.objects:
        obj.select_set(obj.type=='MESH' and not obj.name.startswith('Preview'))
    bpy.ops.export_scene.fbx(filepath=str(source.parent/('SM_'+source.stem+'.fbx')),
                             use_selection=True,object_types={'MESH'},apply_unit_scale=True,
                             apply_scale_options='FBX_SCALE_UNITS',axis_forward='-Y',axis_up='Z',
                             mesh_smooth_type='FACE',path_mode='COPY',embed_textures=True,
                             bake_anim=False,add_leaf_bones=False)
    for obj in scene.objects:
        obj.select_set(obj in selected)
    bpy.context.view_layer.objects.active=active
    for image in bpy.data.images:
        if image.name.startswith('T_SeabreezeV3_'):
            image.filepath='//textures/'+Path(image.filepath).name
    bpy.ops.wm.save_as_mainfile(filepath=str(source),relative_remap=False)
    print('Saved matching review palette and scene-lit rendered viewport; current viewing angle preserved.')


if __name__=='__main__':
    apply_review_palette()
