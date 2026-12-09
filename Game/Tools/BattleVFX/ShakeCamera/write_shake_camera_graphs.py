"""Write BP_BattleShakeCamera's graphs from the .dsl files beside this script (Unreal editor Python).

  shake-camera-strength.dsl  GetShakeStrength: the delay/ramp/hold/fade envelope
  shake-camera-apply.dsl     ApplyShake: Perlin-noise rotation scaled by strength
  shake-camera-stop.dsl      StopShake: back to the authored rotation
  shake-camera-events.dsl    EventGraph: start/stop with the player's view target

Rerunning replaces these four graphs, so review owner Graph edits first.

Run headless with the editor closed, in a separate session after
create_shake_camera_blueprint.py:
    UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script=<this file>
"""
from pathlib import Path

import unreal
from editor_toolset.toolsets.blueprint import BlueprintTools
from editor_toolset.toolsets.blueprint_dsl import Transpiler

ASSET = "/Game/Blueprints/Battle/BP_BattleShakeCamera"
TOOL_DIR = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())) / "Tools/BattleVFX/ShakeCamera"
GRAPHS = {
    "GetShakeStrength": "shake-camera-strength.dsl",
    "ApplyShake": "shake-camera-apply.dsl",
    "StopShake": "shake-camera-stop.dsl",
    "EventGraph": "shake-camera-events.dsl",
}


def write_graph(bp, graph_name, source):
    graph = BlueprintTools.get_graph(bp, graph_name)
    # The transpiler reads the function's outputs from an existing return
    # node and adds one return node per (return ...), so the old return nodes
    # stay until the new ones exist.
    old_returns = []
    for existing in BlueprintTools.find_nodes(graph, ""):
        if isinstance(existing, unreal.K2Node_FunctionResult):
            old_returns.append(existing)
        elif not isinstance(existing, (unreal.K2Node_FunctionEntry, unreal.K2Node_Event)):
            BlueprintTools.delete_node(existing)

    own_variables = set(BlueprintTools.list_variables(bp))

    def create_node(target, type_id, position):
        # This Blueprint's own variables and functions are missing from the
        # headless editor's node list, so their nodes are created directly.
        editor = unreal.BlueprintGraphEditor.get_graph_editor(target)
        member = type_id.rsplit("|", 1)[-1]
        node = None
        if type_id.startswith("CallFunction|"):
            node = editor.add_call_function_node(f"{bp.generated_class().get_path_name()}:{member}")
        elif type_id.startswith("Variables|") and member[3:] in own_variables:
            add = editor.add_get_member_variable_node if member.startswith("Get") else editor.add_set_member_variable_node
            node = add(member[3:])
        elif type_id.startswith("Variables|"):
            # An inherited variable: its category spelling comes from the
            # node list, so resolve it by the Get/Set member name.
            candidates = list(BlueprintTools.find_node_types(target, member[3:]))
            matches = [candidate for candidate in candidates
                       if candidate.startswith("Variables|")
                       and candidate.rsplit("|", 1)[-1].casefold() == member.casefold()]
            assert len(matches) == 1, (type_id, candidates[:20])
            type_id = matches[0]
        if node is None:
            return BlueprintTools.create_node(target, type_id, position)
        assert isinstance(node, unreal.EdGraphNode), type_id
        node.set_node_pos(position)
        return node

    Transpiler(graph, create_node, BlueprintTools.connect_pins,
               BlueprintTools._get_node_info, BlueprintTools.set_pin_value,
               lambda target: BlueprintTools.find_nodes(target),
               delete_node_fn=BlueprintTools.delete_node,
               find_node_types_fn=lambda term: BlueprintTools.find_node_types(graph, term)).transpile(source)
    returns = [node for node in BlueprintTools.find_nodes(graph, "")
               if isinstance(node, unreal.K2Node_FunctionResult)]
    if len(returns) > len(old_returns):
        for stale in old_returns:
            BlueprintTools.delete_node(stale)


def run():
    bp = unreal.load_asset(ASSET)
    assert bp is not None, f"{ASSET} missing: run create_shake_camera_blueprint.py first."
    for graph_name, filename in GRAPHS.items():
        write_graph(bp, graph_name, (TOOL_DIR / filename).read_text(encoding="utf-8"))
    BlueprintTools.compile_blueprint(bp, warnings_as_errors=True)
    assert unreal.EditorAssetLibrary.save_loaded_asset(bp, only_if_is_dirty=False)
    unreal.log("BP_BattleShakeCamera graphs written and saved.")


run()
