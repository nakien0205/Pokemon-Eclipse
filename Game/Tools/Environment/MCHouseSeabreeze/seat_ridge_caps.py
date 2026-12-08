"""Seat the main ridge caps on the terminal tile row, preserving live authoring work."""

from pathlib import Path
import bpy


def seat_ridge_caps():
    source=Path(bpy.data.filepath)
    if source.stem!='MC_House_Seabreeze_v3':
        raise RuntimeError('Ridge seating applies to the current v3 house only')
    scene=bpy.context.scene
    if scene.get('ridge_seating_version')==1:
        raise RuntimeError('Ridge correction already applied')
    bpy.ops.wm.save_as_mainfile(filepath=str(source.parent/(source.stem+'_BeforeRidgeFit.blend')),copy=True)
    caps=[o for o in scene.objects if o.name.startswith('RoofCap_Ridge_')]
    for obj in caps:
        obj.location.z-=.105
    scene['ridge_seating_version']=1
    bpy.context.view_layer.update()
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
    bpy.ops.wm.save_as_mainfile(filepath=str(source),relative_remap=False)
    print('Seated',len(caps),'ridge caps 10.5cm lower; view and other live parts preserved.')


if __name__=='__main__':
    seat_ridge_caps()
