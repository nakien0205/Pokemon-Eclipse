"""Author only the professor and independent notes' editable Blueprint graphs."""
import json
from pathlib import Path

import unreal
from editor_toolset.toolsets.blueprint import BlueprintTools
from editor_toolset.toolsets.blueprint_dsl import Transpiler, Decompiler


TOOL_DIR = Path(unreal.Paths.project_dir()) / 'Tools/Characters/Professor'
FOLDER = '/Game/Blueprints/Overworld/NPCs/'
NPC_CLASS = '/Game/Blueprints/Overworld/Dialogue/BP_NPCDialogueComponent.BP_NPCDialogueComponent_C'
NOTES_CLASS = FOLDER + 'BP_ProfessorWhistleNotes.BP_ProfessorWhistleNotes_C'
GRAPHS = {
    'BP_ProfessorWhistleNotes': {
        'PlayNotes': 'notes-play.dsl', 'StopNotes': 'notes-stop.dsl',
        'UserConstructionScript': 'notes-preview.dsl', 'EventGraph': 'notes-events.dsl'},
    'BP_Professor_NPC': {
        'PlayWhistleNotes': 'professor-start-notes.dsl', 'StopWhistleNotes': 'professor-stop-notes.dsl',
        'RestoreNeutral': 'professor-neutral.dsl', 'PlayNextIdle': 'professor-next-idle.dsl',
        'UpdateConversationIdle': 'professor-conversation-idle.dsl',
        'UserConstructionScript': 'professor-preview.dsl', 'EventGraph': 'professor-events.dsl'}}


def read_graph(bp, graph):
    local_functions = {g.get_name().casefold() for g in BlueprintTools.list_graphs(bp)}

    def find_types(target, term, pins):
        if term.startswith('|') and term[1:].casefold() in local_functions:
            return ['CallFunction' + term]
        return BlueprintTools.find_node_types(target, term, pins)

    return Decompiler(graph, BlueprintTools._get_node_info,
        lambda target: BlueprintTools.find_nodes(target),
        find_node_types_fn=find_types).decompile()


def write_graph(bp, name, source):
    graph = BlueprintTools.get_graph(bp, name)
    # These are newly authored task graphs. Remove their old body before a
    # rebuild: the stock DSL snapshot can retain stale macro continuation links.
    for existing in BlueprintTools.find_nodes(graph, ''):
        if not isinstance(existing, (unreal.K2Node_FunctionEntry, unreal.K2Node_Event)):
            BlueprintTools.delete_node(existing)

    def create_node(target, type_id, position):
        prefix, _, member = type_id.partition('|')
        declaring_class = None
        if prefix in ('NPC', 'Notes'):
            class_name, class_path = ('BPNPCDialogueComponent', NPC_CLASS) if prefix == 'NPC' else ('BPProfessorWhistleNotes', NOTES_CLASS)
            type_id = 'Class|' + class_name + '|' + member
            declaring_class = unreal.load_class(None, class_path)
        elif prefix == 'CallFunction':
            declaring_class = bp.generated_class()
        elif type_id.startswith('Variables|'):
            variable = type_id.rsplit('|', 1)[-1]
            matches = [candidate for candidate in BlueprintTools.find_node_types(target, variable)
                       if candidate.startswith('Variables|') and candidate.rsplit('|', 1)[-1].casefold() == variable.casefold()]
            if len(matches) == 1:
                type_id = matches[0]
        node = BlueprintTools.create_node(target, type_id, position, declaring_class)
        assert 'BPWorkerNPC' not in BlueprintTools._get_node_info(node).type_id
        return node

    Transpiler(graph, create_node, BlueprintTools.connect_pins,
               BlueprintTools._get_node_info, BlueprintTools.set_pin_value,
               lambda target: BlueprintTools.find_nodes(target),
               delete_node_fn=BlueprintTools.delete_node,
               find_node_types_fn=lambda term: BlueprintTools.find_node_types(graph, term)).transpile(source)
    result = read_graph(bp, graph)
    assert 'BPWorkerNPC' not in result, name
    return result


def run():
    result = {}
    for asset_name, graph_files in GRAPHS.items():
        bp = unreal.load_asset(FOLDER + asset_name)
        assert bp is not None
        result[asset_name] = {name: write_graph(bp, name, (TOOL_DIR / filename).read_text())
                              for name, filename in graph_files.items()}
        BlueprintTools.compile_blueprint(bp, warnings_as_errors=True)
        assert unreal.EditorAssetLibrary.save_loaded_asset(bp, only_if_is_dirty=False)
    report = Path(unreal.Paths.project_dir()) / '../production/evidence/professor-integration-20261004/saved-graphs.json'
    report.write_text(json.dumps(result, indent=2))


run()
