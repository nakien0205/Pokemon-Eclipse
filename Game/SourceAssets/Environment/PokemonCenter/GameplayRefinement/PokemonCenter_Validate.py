"""Reopen the source, validate independent meshes, and round-trip the FBX."""
import json
import math
from pathlib import Path
import bpy
import bmesh
from mathutils import Vector

ROOT=Path(__file__).resolve().parent
SOURCE=ROOT/'PokemonCenter_GameplayRefined.blend'
EXPORT=ROOT/'PokemonCenter_GameplayRefined.fbx'


def bounds(obj):
    points=[obj.matrix_world@Vector(v) for v in obj.bound_box]
    return [min(p[a] for p in points) for a in range(3)]+[max(p[a] for p in points) for a in range(3)]


def inspect(obj):
    data=obj.data
    bm=bmesh.new()
    bm.from_mesh(data)
    invalid_edges=sum(not e.is_manifold for e in bm.edges)
    bad_faces=sum(f.calc_area()<1e-10 for f in bm.faces)
    volume=bm.calc_volume(signed=True)
    bm.free()
    uv=data.uv_layers.active
    uv_valid=bool(uv) and all(math.isfinite(v) and -.001<=v<=1.001 for item in uv.data for v in item.uv)
    scale_valid=all(abs(v-1)<1e-5 for v in obj.scale)
    valid=(not invalid_edges and not bad_faces and volume>1e-9 and uv_valid and scale_valid
           and not obj.parent and not obj.hide_render and not obj.hide_get())
    data.calc_loop_triangles()
    return {'name':obj.name,'passed':bool(valid),'vertices':len(data.vertices),
            'triangles':len(data.loop_triangles),'nonmanifold_edges':invalid_edges,
            'degenerate_faces':bad_faces,'volume_m3':volume,'uv_valid':uv_valid,
            'unit_scale':scale_valid,'bounds':bounds(obj),
            'materials':[s.material.name for s in obj.material_slots]}


def validate():
    bpy.ops.wm.open_mainfile(filepath=str(SOURCE))
    scene=bpy.data.scenes['PCSV_Exterior']
    bpy.context.window.scene=scene
    objects=[o for o in scene.objects if o.type=='MESH' and not o.name.startswith('PC_Review_')]
    records=[inspect(o) for o in objects]
    report={'source':str(SOURCE),'source_reopened':True,'blender_version':bpy.app.version_string,
            'mesh_count':len(records),'triangles':sum(x['triangles'] for x in records),
            'meters_per_unit':scene.unit_settings.scale_length,'meshes':records,
            'geometry_passed':all(x['passed'] for x in records),
            'textures':'None required. Owner-editable material colors; nonoverlapping face UV islands.',
            'limitations':'No interior, collision, Unreal import or PIE. No automated self-intersection test. Rear is interpretation.'}
    if not report['geometry_passed']:
        (ROOT/'PokemonCenter_GameplayValidation.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
        raise AssertionError('Source geometry checks failed: '+str([x['name'] for x in records if not x['passed']]))
    for obj in scene.objects:
        obj.select_set(False)
    for obj in objects:
        obj.select_set(True)
    bpy.context.view_layer.objects.active=objects[0]
    bpy.ops.export_scene.fbx(filepath=str(EXPORT),use_selection=True,object_types={'MESH'},
        bake_anim=False,apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
        axis_forward='-Y',axis_up='Z',use_triangles=True,use_custom_props=True)
    # Read back into a disposable in-memory scene, not the saved source.
    check=bpy.data.scenes.new('PC_FBXRoundTrip')
    check.unit_settings.system='METRIC'
    check.unit_settings.scale_length=1
    bpy.context.window.scene=check
    bpy.ops.import_scene.fbx(filepath=str(EXPORT),use_anim=False,use_image_search=False,
                            mtl_name_collision_mode='REFERENCE_EXISTING')
    imported={o.name:o for o in check.objects if o.type=='MESH'}
    comparisons=[]
    for row in records:
        # Existing source names force Blender's imported objects to acquire suffixes.
        candidates=[o for o in imported.values() if o.name.rsplit('.',1)[0]==row['name'] or o.name==row['name']]
        if len(candidates)!=1:
            comparisons.append({'name':row['name'],'passed':False,'reason':'missing or ambiguous mesh'})
            continue
        obj=candidates[0]
        delta=max(abs(a-b) for a,b in zip(bounds(obj),row['bounds']))
        slots=[s.material.name for s in obj.material_slots]
        obj.data.calc_loop_triangles()
        ok=(delta<.0001 and len(obj.data.loop_triangles)==row['triangles']
            and bool(obj.data.uv_layers) and slots==row['materials'])
        comparisons.append({'name':row['name'],'passed':bool(ok),'max_bounds_delta_m':delta,
                            'materials_match':slots==row['materials']})
    report['fbx']={'mesh_count':len(imported),'passed':len(imported)==len(objects) and all(x['passed'] for x in comparisons),
                   'checks':comparisons}
    report['passed']=report['geometry_passed'] and report['fbx']['passed']
    (ROOT/'PokemonCenter_GameplayValidation.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
    print(json.dumps({k:v for k,v in report.items() if k not in ('meshes','fbx')}))
    print('FBX round-trip:',report['fbx']['passed'])
    assert report['passed'], 'FBX round-trip checks failed'


if __name__=='__main__':
    validate()
