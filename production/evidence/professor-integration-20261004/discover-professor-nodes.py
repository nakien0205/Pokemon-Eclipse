import json
from pathlib import Path
import unreal
from editor_toolset.toolsets.blueprint import BlueprintTools

result = {}
for name in ['BP_Professor_NPC', 'BP_ProfessorWhistleNotes']:
    bp = unreal.load_asset('/Game/Blueprints/Overworld/NPCs/' + name)
    graph = BlueprintTools.get_graph(bp, 'EventGraph')
    result[name] = {term: list(BlueprintTools.find_node_types(graph, term)) for term in
        ['ProfessorWhistleNotes', 'Professor_NPC', 'SetPlaybackPositioninFrames']}
Path(unreal.Paths.project_dir(), '../production/evidence/professor-integration-20261004/node-types.json').write_text(json.dumps(result, indent=2))
