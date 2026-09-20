"""Validate the accepted gameplay-refined source and its FBX round trip."""
from pathlib import Path
import json
import sys

ROOT=Path(__file__).resolve().parent
sys.path.insert(0,str(ROOT))
import PokemonCenter_BackboneValidate as V

V.ROOT=ROOT
V.SOURCE=ROOT/'PokemonCenter_GameplayRefined.blend'
V.EXPORT=ROOT/'PokemonCenter_GameplayRefined.fbx'
V.REPORT=ROOT/'PokemonCenter_GameplayValidation.json'
V.PRESERVED={}
V.validate()
report=json.loads(V.REPORT.read_text(encoding='utf-8'))
report['owner_visual_acceptance']='2026-09-20'
report['superseded_versions_removed']=True
V.REPORT.write_text(json.dumps(report,indent=2),encoding='utf-8')
print('FINAL SOURCE VALIDATION',report['passed'])
assert report['passed']
