"""Reopen and round-trip only the Sketchfab-backbone variant; keep earlier sources intact."""
import hashlib
import json
from pathlib import Path
import sys
import bpy

ROOT=Path(__file__).resolve().parent
sys.path.insert(0,str(ROOT.parent))
from PokemonCenter_Validate import inspect,bounds

SOURCE=ROOT/'PokemonCenter_SketchfabBackbone.blend'
EXPORT=ROOT/'PokemonCenter_SketchfabBackbone.fbx'
REPORT=ROOT/'PokemonCenter_BackboneValidation.json'
PRESERVED={
    'PokemonCenter_Exterior_Core.blend':'920BE4F5204607BB5F11C8D6A3ACFE4919BA719D976D3981EF58C3B8AA29C64B',
    'PokemonCenter_Exterior_Core.fbx':'9B0EFEB410863B6054EAD8C7C1F86A9728E536BE4BFA717664583382840228C8',
    'PokemonCenter_Exterior_Front.png':'4CF536CBB0F9CECA40D5CDE9B0E2824A030A269F80D4A759CB28917660DAC766',
    'PokemonCenter_Exterior_Rear.png':'223E00DD0EE403B56F1E43106DD3BD1D82B3F36D0B5A2F59FF8B394BD3007B6A',
    'PokemonCenter_Exterior_Side.png':'7E7085D438CC4E2DA37458A9D2D51E4F856A87F2E8BF19BA6785F285184E6E03',
    'PokemonCenter_Exterior_ThreeQuarter.png':'85A7D1546386A7F8D03180171F73F822FA99E72FBCFAB762DA0E215E72FBF40F',
}


def validate():
    bpy.ops.wm.open_mainfile(filepath=str(SOURCE))
    scene=bpy.data.scenes['PCSV_Exterior']
    active_on_open=bpy.context.scene.name
    bpy.context.window.scene=scene
    objects=[o for o in scene.objects if o.type=='MESH' and not o.name.startswith('PCSV_Review_')]
    records=[inspect(o) for o in objects]
    report={'source':str(SOURCE),'reopened':True,'active_scene_on_open':active_on_open,
            'mesh_count':len(objects),'triangles':sum(x['triangles'] for x in records),
            'meters_per_unit':scene.unit_settings.scale_length,'meshes':records,
            'geometry_passed':all(x['passed'] for x in records),
            'preserved_previous_files':{name:hashlib.sha256((ROOT.parent/name).read_bytes()).hexdigest().upper()==h for name,h in PRESERVED.items()},
            'limits':'Visual reconstruction, not measured mesh duplication. No automated inter-object intersection proof. No Unreal/PIE acceptance.'}
    report['structural_parts']={
        'two_blue_panels':sum(o.name.endswith('BluePanelSurface') for o in objects)==2,
        'four_cyan_signs':sum(o.name.endswith('SignFace') for o in objects)==4,
        'roof_pokeball':all(scene.objects.get('PCSV_'+n) for n in ('CrownCyanFace','CrownWhiteBar','CrownCenterButton')),
        'independent_doors':all(scene.objects.get('PCSV_DoorLeaf_'+side) for side in ('Left','Right')),
        'five_review_cameras':sum(o.type=='CAMERA' for o in scene.objects)==5,
    }
    if not report['geometry_passed']:
        REPORT.write_text(json.dumps(report,indent=2),encoding='utf-8')
        raise AssertionError(str([x['name'] for x in records if not x['passed']]))
    for obj in scene.objects:
        obj.select_set(False)
    for obj in objects:
        obj.select_set(True)
    bpy.context.view_layer.objects.active=objects[0]
    bpy.ops.export_scene.fbx(filepath=str(EXPORT),use_selection=True,object_types={'MESH'},
        bake_anim=False,apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
        axis_forward='-Y',axis_up='Z',use_triangles=True,use_custom_props=True)
    check=bpy.data.scenes.new('PCSV_FBXRoundTrip')
    check.unit_settings.system='METRIC'
    check.unit_settings.scale_length=1
    bpy.context.window.scene=check
    bpy.ops.import_scene.fbx(filepath=str(EXPORT),use_anim=False,use_image_search=False,
                            mtl_name_collision_mode='REFERENCE_EXISTING')
    imported=[o for o in check.objects if o.type=='MESH']
    comparisons=[]
    for row in records:
        candidates=[o for o in imported if o.name.rsplit('.',1)[0]==row['name'] or o.name==row['name']]
        if len(candidates)!=1:
            comparisons.append({'name':row['name'],'passed':False,'reason':'missing or ambiguous part'})
            continue
        obj=candidates[0]
        delta=max(abs(a-b) for a,b in zip(bounds(obj),row['bounds']))
        obj.data.calc_loop_triangles()
        slots=[s.material.name for s in obj.material_slots]
        valid=(delta<.0001 and len(obj.data.loop_triangles)==row['triangles'] and bool(obj.data.uv_layers)
               and slots==row['materials'])
        comparisons.append({'name':row['name'],'passed':bool(valid),'bounds_error_m':delta})
    report['fbx']={'mesh_count':len(imported),'passed':len(imported)==len(objects) and all(x['passed'] for x in comparisons),'checks':comparisons}
    report['passed']=(report['geometry_passed'] and report['fbx']['passed']
                      and all(report['preserved_previous_files'].values()) and all(report['structural_parts'].values())
                      and active_on_open=='PCSV_Exterior')
    REPORT.write_text(json.dumps(report,indent=2),encoding='utf-8')
    print(json.dumps({k:v for k,v in report.items() if k not in ('meshes','fbx')}))
    assert report['passed'], 'Validation failed; inspect JSON'


if __name__=='__main__':
    validate()
