"""Create v3 from the preserved new-house source, replacing depicted parts with geometry."""

from pathlib import Path
import json
import sys
import bpy

TOOLS=Path(__file__).resolve().parent
if str(TOOLS) not in sys.path:
    sys.path.insert(0,str(TOOLS))
from house_geometry import HouseGeometry
from roof_tiles import build_roof_tiles
from surface_finishes import make_finishes
from house_joint_repairs import (remove_object,repair_existing_joints,build_deck_boards,
                                 build_foundation,build_stairs,normalize_mesh_normals)
from mesh_surface_contacts import inspect_contacts
from house_presentation import set_camera


def build_physical_parts():
    source=Path(bpy.data.filepath)
    if source.stem!='MC_House_Seabreeze_v2':
        raise RuntimeError('This revision starts from the preserved v2 cottage only')
    output=source.parent.parent/'MC_House_Seabreeze_v3'
    blend=output/'MC_House_Seabreeze_v3.blend'
    if blend.exists() and '--replace-unreviewed-v3' not in sys.argv:
        raise RuntimeError('V3 already exists: inspect before replacing it')
    output.mkdir(parents=True,exist_ok=True)
    scene=bpy.context.scene
    scene.name=blend.stem
    materials=make_finishes(output/'textures')
    for obj in list(scene.objects):
        if obj.type!='MESH' or obj.name.startswith('Preview'):
            continue
        if obj.name.startswith('Roof_') or obj.name.startswith('Veranda_RoofCourse') or \
           obj.name in ('House_StoneFoundation','Veranda_StoneBase','Veranda_Deck') or \
           obj.name.startswith('Entry_Step'):
            remove_object(obj)
            continue
        old=obj.data.materials[0].name.removeprefix('M_Seabreeze_')
        obj.data.materials.clear()
        obj.data.materials.append(materials[old])
    builder=HouseGeometry(scene,materials)
    # Reuse semantic collections, never add duplicate objects under an alias collection.
    builder.collections={c.name:c for c in scene.collection.children}
    repair_existing_joints(builder)
    build_deck_boards(builder)
    build_foundation(builder)
    build_stairs(builder)
    tile_count=build_roof_tiles(builder)
    normalize_mesh_normals(scene)
    scene['construction_rule']='Textures depict only surface finish. Roof tiles, caps, deck boards and footing blocks are real independent meshes.'
    scene['surface_material_count']=len(materials)
    scene['physical_roof_tile_count']=tile_count
    scene['ridge_seating_version']=1
    scene['texture_provenance']='Original low-contrast surface finishes; no depicted tiles, blocks, planks or reflected objects'
    scene['material_study']='V3 physical construction and joint correction; pending owner acceptance'
    preview=next(c for c in scene.collection.children if c.name.startswith('90_'))
    set_camera(scene,preview,'Preview_JointDetail',(5,-8,3.2),(2.6,-3.4,1.8),2.9)
    set_camera(scene,preview,'Preview_RoofDetail',(4,-6,6),(1.8,-1.5,3.8),3.4)
    # Keep close inspection depth ranges sensible; this does not replace geometry repairs.
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type=='VIEW_3D':
                area.spaces.active.clip_start=.02
                area.spaces.active.clip_end=100
                area.spaces.active.shading.type='RENDERED'
                area.spaces.active.shading.use_scene_lights_render=True
                area.spaces.active.shading.use_scene_world_render=True
    scene.cycles.preview_samples=32
    scene.cycles.use_preview_denoising=True
    objects=[o for o in scene.objects if o.type=='MESH' and not o.name.startswith('Preview')]
    bpy.context.view_layer.update()
    for obj in scene.objects:
        obj.select_set(obj in objects)
    fbx=output/('SM_'+blend.stem+'.fbx')
    bpy.ops.export_scene.fbx(filepath=str(fbx),use_selection=True,object_types={'MESH'},
                             apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
                             axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE',
                             path_mode='COPY',embed_textures=True,bake_anim=False,add_leaf_bones=False)
    for obj in scene.objects:
        obj.select_set(False)
    for image in bpy.data.images:
        if image.name.startswith('T_SeabreezeV3_'):
            image.filepath='//textures/'+Path(image.filepath).name
    scene.render.filepath=str(output/(blend.stem+'_Preview.png'))
    bpy.ops.wm.save_as_mainfile(filepath=str(blend),relative_remap=False)
    audit=inspect_contacts(scene)
    (output/'surface-contact-audit.json').write_text(json.dumps(audit,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({'blend':str(blend),'roof_tiles':tile_count,'parts':len(objects),
                      'exposed_coplanar':len(audit['exposed_coplanar_conflicts']),
                      'samples':audit['exposed_coplanar_conflicts'][:12]}),flush=True)


if __name__=='__main__':
    build_physical_parts()
