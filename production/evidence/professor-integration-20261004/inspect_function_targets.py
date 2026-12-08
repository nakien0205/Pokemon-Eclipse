import json
from pathlib import Path
import unreal
from editor_toolset.toolsets.blueprint import BlueprintTools
from editor_toolset.toolsets.object import ObjectTools

bp = unreal.load_asset('/Game/Blueprints/Overworld/NPCs/BP_Professor_NPC')
result = {}
for name in ['PlayNextIdle', 'UpdateConversationIdle', 'EventGraph']:
    graph = BlueprintTools.get_graph(bp, name)
    calls = []
    for node in BlueprintTools.find_nodes(graph, ''):
        info = BlueprintTools._get_node_info(node)
        if 'RestoreNeutral' in info.type_id or 'UpdateConversationIdle' in info.type_id:
            fields = json.loads(ObjectTools.list_properties(node))
            calls.append({'node': node.get_path_name(), 'type_id': info.type_id, 'fields': fields,
                'self_pins': [{'type': p.type_id, 'value': p.value, 'connections': [str(c) for c in p.connected_pins]}
                              for p in info.input_pins if p.name == 'self'],
                'properties': ObjectTools.get_properties(node, [p for p in fields if 'function' in p.lower() or 'member' in p.lower()])})
    result[name] = {'calls': calls, 'dsl': BlueprintTools.read_graph_dsl(graph)}
Path(unreal.Paths.project_dir(), '../production/evidence/professor-integration-20261004/function-targets.json').write_text(json.dumps(result, indent=2))
