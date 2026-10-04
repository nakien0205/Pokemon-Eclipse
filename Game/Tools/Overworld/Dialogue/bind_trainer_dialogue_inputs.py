"""Append Enhanced Input actions without rewriting existing movement events."""
import json
from pathlib import Path
import unreal
from editor_toolset.toolsets.blueprint import BlueprintTools


PATH = "/Game/Art/trainer/idle/BP_Trainer"
ROUTES = {
    "IA_NPCInteract": {"Started": "HandleNPCInteractInput"},
    "IA_NPCAdvance": {"Started": "HandleNPCAdvancePressed", "Completed": "HandleNPCAdvanceReleased", "Canceled": "HandleNPCAdvanceReleased"},
    "IA_TextboxDebug": {"Started": "HandleTextboxDebugToggle"},
    "IA_TextboxPrevious": {"Started": "HandleTextboxDebugPrevious"},
    "IA_TextboxNext": {"Started": "HandleTextboxDebugNext"},
    "IA_TextboxClose": {"Started": "HandleTextboxDebugClose"},
}


def pin(info, direction, name):
    return next(item["pin_id"] for item in info[direction + "_pins"] if item["name"] == name)


def run():
    blueprint = unreal.load_asset(PATH)
    graph = BlueprintTools.get_graph(blueprint, "EventGraph")
    baseline = BlueprintTools.get_node_infos(BlueprintTools.find_nodes(graph, ""))
    old_inputs = [info for info in baseline if "EnhancedInputActionIA_Move" in info.type_id]
    if len(old_inputs) != 1:
        raise RuntimeError("Existing movement event must remain unique")
    for index, (action, routes) in enumerate(ROUTES.items()):
        event = BlueprintTools.create_node(graph, "Input|EnhancedActionEvents|" + action,
                                           unreal.IntPoint(0, 1800 + index * 600))
        event_info = BlueprintTools._get_node_info(event)
        for offset, (trigger, function) in enumerate(routes.items()):
            call = BlueprintTools.create_node(graph, "CallFunction|" + function,
                unreal.IntPoint(480 + offset * 320, 1800 + index * 600 + offset * 140))
            call_info = BlueprintTools._get_node_info(call)
            output = next(item.pin_id for item in event_info.output_pins if item.name == trigger)
            input_pin = next(item.pin_id for item in call_info.input_pins if item.name == "execute")
            BlueprintTools.connect_pins(output, input_pin)
    BlueprintTools.compile_blueprint(blueprint, warnings_as_errors=True)
    if not unreal.EditorAssetLibrary.save_loaded_asset(blueprint, only_if_is_dirty=False):
        raise RuntimeError("Saving trainer input Graph failed")
    report = Path(unreal.Paths.project_dir()) / "../production/evidence/worker-dialogue-20261003/trainer-input-wiring.json"
    report.write_text(json.dumps({"actions": ROUTES, "existing_move_event_preserved": True}, indent=2))


run()
