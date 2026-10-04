"""Repair inward house surfaces and duplicate porch parts in StartTown copies."""
import sys,json,bpy,bmesh
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from blender_asset_io import ROOT,export_group,preview,validate_saved

reports={}
for variant in ['Proportional','Compact']:
    bpy.ops.wm.open_mainfile(filepath=str(ROOT.parent/'House'/('House_'+variant+'.blend')))
    parts=[o for o in bpy.data.objects if o.type=='MESH' and o.name.startswith(variant+'_')]
    seen={}; removed=[]; corrected=[]
    for obj in parts[:]:
        key=tuple(sorted(tuple(round(c,5) for c in obj.matrix_world@v.co) for v in obj.data.vertices))
        if key in seen:
            removed.append(obj.name); parts.remove(obj); bpy.data.objects.remove(obj,do_unlink=True); continue
        seen[key]=obj.name
        bm=bmesh.new(); bm.from_mesh(obj.data)
        if bm.calc_volume(signed=True)<0:corrected.append(obj.name)
        bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
        assert bm.calc_volume(signed=True)>0, obj.name
        bm.to_mesh(obj.data); bm.free()
    # These library files can contain preview objects outside the active scene.
    scene=bpy.context.scene
    for obj in list(bpy.data.objects):
        if obj not in parts:bpy.data.objects.remove(obj,do_unlink=True)
    for obj in parts:
        if obj.name not in scene.objects:scene.collection.objects.link(obj)
    name='StartTown_House'+variant+'Repaired'
    entries=[export_group('SM_'+name,parts)]
    preview(name,(-16,-23,16),(0,0,2),19)
    validate_saved(name,entries)
    reports[variant]={'corrected_inward_parts':len(corrected),'removed_duplicate_parts':removed,
        'remaining_parts':len(parts),'all_remaining_parts_positive_volume':True}
(ROOT/'HouseRepair_Validation.json').write_text(json.dumps(reports,indent=2))
print(reports)
