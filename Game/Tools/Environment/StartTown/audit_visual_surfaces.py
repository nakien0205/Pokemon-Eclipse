"""Read source face orientations and overlapping house surfaces for visual repair."""
import bpy,bmesh,json
from pathlib import Path
from mathutils import Vector

root=Path(__file__).resolve().parents[3]/'SourceAssets/Environment'
report={}
for filename in ['House/House_Proportional.blend','House/House_Compact.blend',
                 'StartTown/StartTown_Observatory.blend']:
    bpy.ops.wm.open_mainfile(filepath=str(root/filename))
    objects=[]
    faces={}
    duplicates=[]
    for obj in bpy.data.objects:
        if obj.type!='MESH':continue
        verts=[obj.matrix_world@v.co for v in obj.data.vertices]
        bounds=[[round(min(v[k] for v in verts),4),round(max(v[k] for v in verts),4)] for k in range(3)]
        bm=bmesh.new(); bm.from_mesh(obj.data)
        volume=bm.calc_volume(signed=True)
        bm.free()
        objects.append({'name':obj.name,'bounds':bounds,'faces':len(obj.data.polygons),'signed_volume':volume})
        for p in obj.data.polygons:
            key=tuple(sorted(tuple(round(c,4) for c in verts[i]) for i in p.vertices))
            if key in faces:duplicates.append([faces[key],[obj.name,p.index]])
            else:faces[key]=[obj.name,p.index]
    report[filename]={'objects':objects,'duplicate_faces':duplicates}
Path('C:/Users/phong/AppData/Local/Temp/starttown-surface-audit.json').write_text(json.dumps(report,indent=2))
print({k:{'objects':len(v['objects']),'duplicate_faces':len(v['duplicate_faces'])} for k,v in report.items()})
