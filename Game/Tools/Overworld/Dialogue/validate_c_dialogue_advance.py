"""Check C's mutually exclusive reveal/advance Graph paths without gameplay."""
import json
from pathlib import Path
import unreal
from editor_toolset.toolsets.asset import AssetTools
from editor_toolset.toolsets.blueprint import BlueprintTools


PATH = "/Game/Blueprints/Overworld/Dialogue/BP_PlayerConversationComponent"
REPORT = Path(unreal.Paths.project_dir()) / "../production/evidence/worker-dialogue-20261003/c-advance-validation.json"


def pin(node, direction, name):
    return next(value for value in getattr(node, direction + "_pins") if value.name == name)


def run():
    checks = []
    try:
        blueprint = unreal.load_asset(PATH)
        BlueprintTools.compile_blueprint(blueprint, warnings_as_errors=True)
        graph = BlueprintTools.get_graph(blueprint, "Interact")
        nodes = BlueprintTools.get_node_infos(BlueprintTools.find_nodes(graph, ""))
        revealing = next(node for node in nodes if node.type_id.endswith("|GetIsRevealing"))
        assert len(revealing.output_pins) == 1
        branch_pin = revealing.output_pins[0].connected_pins
        assert len(branch_pin) == 1
        branch = next(node for node in nodes if node.node == branch_pin[0].node)
        assert branch.type_id.endswith("IfThenElse") or branch.type_id.endswith("Branch"), branch.type_id
        reveal = next(node for node in nodes if node.type_id.endswith("|RevealAll"))
        advance = next(node for node in nodes if node.type_id.endswith("|AdvanceMessage"))
        assert pin(branch, "output", "then").connected_pins[0].node == reveal.node
        assert pin(branch, "output", "else").connected_pins[0].node == advance.node
        mouth = next(node for node in nodes if node.type_id.endswith("|SetMouthMoving"))
        assert pin(reveal, "output", "then").connected_pins[0].node == mouth.node
        assert pin(mouth, "input", "Moving").value.lower() == "false"
        assert not pin(mouth, "output", "then").connected_pins
        checks.append("Unfinished C reveals and stops the mouth, then ends its execution path; finished C advances")
        advance_graph = BlueprintTools.read_graph_dsl(BlueprintTools.get_graph(blueprint, "AdvanceMessage")).lower()
        assert "showcurrentmessage" in advance_graph and "endconversation" in advance_graph
        checks.append("C uses the existing advance operation for the next message and final-message close")
        trainer = unreal.load_asset("/Game/Art/trainer/idle/BP_Trainer")
        inputs = BlueprintTools.get_node_infos(BlueprintTools.find_nodes(BlueprintTools.get_graph(trainer, "EventGraph"), ""))
        interact = next(node for node in inputs if node.type_id.endswith("EnhancedInputActionIA_NPCInteract"))
        assert pin(interact, "output", "Started").connected_pins
        assert not pin(interact, "output", "Triggered").connected_pins
        checks.append("C is still routed once per press; holding C does not repeat")
        assert unreal.EditorAssetLibrary.save_loaded_asset(blueprint, only_if_is_dirty=False)
        assert not AssetTools.is_dirty(PATH)
        REPORT.write_text(json.dumps({"success": True, "checks": checks,
            "saved_package": PATH, "scope": "Editor Graph structure only; adjusted C behavior awaits owner PIE"}, indent=2))
    except Exception as error:
        import traceback
        REPORT.write_text(json.dumps({"success": False, "checks": checks,
            "error": str(error), "traceback": traceback.format_exc()}, indent=2))
        raise


run()
