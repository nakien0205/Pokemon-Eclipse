"""Apply the proven mesh/FBX checks to this variant and prove backbone preservation."""
from pathlib import Path
import json
import sys
import bpy

ROOT=Path(__file__).resolve().parent
sys.path.insert(0,str(ROOT.parent/'SketchfabBackbone'))
import PokemonCenter_BackboneValidate as V

V.ROOT=ROOT
V.SOURCE=ROOT/'PokemonCenter_GameplayRefined.blend'
V.EXPORT=ROOT/'PokemonCenter_GameplayRefined.fbx'
V.REPORT=ROOT/'PokemonCenter_GameplayValidation.json'
V.PRESERVED['SketchfabBackbone/PokemonCenter_SketchfabBackbone.blend']='8519CAC756062BA538AFB0BEC08E2848F75179C98270D2400E5B593106383EAB'
V.validate()
report=json.loads(V.REPORT.read_text(encoding='utf-8'))
scene=bpy.data.scenes['PCSV_Exterior']
new_meshes={o.name:o for o in scene.objects if o.type=='MESH'}
baseline={}
with bpy.data.libraries.load(str(ROOT.parent/'SketchfabBackbone'/'PokemonCenter_SketchfabBackbone.blend')) as (src,dst):
    dst.objects=[n for n in src.objects if n in new_meshes and not n.startswith('PCSV_Review_')]
allowed={'PCSV_CanopyPost_-1','PCSV_CanopyPost_1'}
allowed.update(o.name for o in bpy.data.collections['PCSV_FacadeEmblem'].objects)
for old in dst.objects:
    name=old.name.rsplit('.',1)[0] if old.name.rsplit('.',1)[-1].isdigit() else old.name
    if name in allowed:
        continue
    new=new_meshes[name]
    baseline[name]=(len(old.data.vertices)==len(new.data.vertices) and
                    all((old.matrix_basis@a.co-new.matrix_basis@b.co).length<1e-6
                        for a,b in zip(old.data.vertices,new.data.vertices)))
report['accepted_backbone_geometry_unchanged']=all(baseline.values())
report['backbone_meshes_compared']=len(baseline)
report['unexpected_mesh_changes']=[name for name,ok in baseline.items() if not ok]
report['deliberate_detail_edits']=sorted(allowed)
report['passed']=report['passed'] and report['accepted_backbone_geometry_unchanged']
V.REPORT.write_text(json.dumps(report,indent=2),encoding='utf-8')
print('BACKBONE PRESERVATION',report['accepted_backbone_geometry_unchanged'],len(baseline))
assert report['passed']
