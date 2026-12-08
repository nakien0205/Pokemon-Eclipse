import json
from pathlib import Path
import unreal
import editor_toolset.toolsets.blueprint as blueprint_module
from editor_toolset.toolsets.blueprint import BlueprintTools

result = {'unreal_names': [n for n in dir(unreal) if 'container' in n.lower()],
          'module_names': [n for n in dir(blueprint_module) if 'container' in n.lower()],
          'docs': BlueprintTools.add_object_variable.__doc__}
Path(unreal.Paths.project_dir(), '../production/evidence/professor-integration-20261004/blueprint-enums.json').write_text(json.dumps(result, indent=2))
