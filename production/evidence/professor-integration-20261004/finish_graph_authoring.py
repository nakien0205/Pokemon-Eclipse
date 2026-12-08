"""Compile the current correct graphs and export faithful local call names."""
import json
from pathlib import Path
import unreal
from editor_toolset.toolsets.blueprint import BlueprintTools
from editor_toolset.toolsets.blueprint_dsl import Decompiler


def run():
    result = {}
    for name in ['BP_ProfessorWhistleNotes', 'BP_Professor_NPC', 'BP_ProfessorDialogueComponent']:
        bp = unreal.load_asset('/Game/Blueprints/Overworld/NPCs/' + name)
        local = {g.get_name().casefold() for g in BlueprintTools.list_graphs(bp)}
        def find_types(graph, term, pins):
            if term.startswith('|') and term[1:].casefold() in local:
                return ['CallFunction' + term]
            return BlueprintTools.find_node_types(graph, term, pins)
        result[name] = {}
        for graph in BlueprintTools.list_graphs(bp):
            for node in BlueprintTools.find_nodes(graph, ''):
                info = BlueprintTools._get_node_info(node)
                assert 'BPWorkerNPC' not in info.type_id
                if isinstance(node, unreal.K2Node_CallFunction) and info.type_id.startswith('|') and info.type_id[1:].casefold() in local:
                    target = next(p for p in info.input_pins if p.name == 'self')
                    assert target.type_id == 'Self Object Reference' and not target.connected_pins and not target.value
            result[name][graph.get_name()] = Decompiler(graph, BlueprintTools._get_node_info,
                lambda target: BlueprintTools.find_nodes(target),
                find_node_types_fn=find_types).decompile()
        BlueprintTools.compile_blueprint(bp, warnings_as_errors=True)
        assert unreal.EditorAssetLibrary.save_loaded_asset(bp, only_if_is_dirty=False)
    Path(unreal.Paths.project_dir(), '../production/evidence/professor-integration-20261004/saved-graphs.json').write_text(json.dumps(result, indent=2))


run()
