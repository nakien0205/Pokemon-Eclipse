"""Author dialogue Graphs through Epic's DSL with explicit class disambiguation.

Run in the editor Python console after preparing graph-batch.json next to this
file. MCP's stock DSL writer cannot supply create_node's declaring_class; this
small editor-only adapter uses that existing API for ambiguous UMG/member calls.
Runtime behavior remains ordinary Blueprint Graph, fully owner-editable.
"""
import json
from pathlib import Path

import unreal
from editor_toolset.toolsets.blueprint import BlueprintTools
from editor_toolset.toolsets.blueprint_dsl import Transpiler


TOOL_DIR = Path(unreal.Paths.project_dir()) / "Tools/Overworld/Dialogue"
NPC_CLASS = "/Game/Blueprints/Overworld/Dialogue/BP_NPCDialogueComponent.BP_NPCDialogueComponent_C"
SPEECH_CLASS = "/Game/UI/Overworld/Dialogue/WBP_NPCDialogue.WBP_NPCDialogue_C"
DEBUG_CLASS = "/Game/Blueprints/Overworld/Dialogue/BP_TextboxDebugComponent.BP_TextboxDebugComponent_C"
MENU_CLASS = "/Game/UI/Overworld/Debug/WBP_TextboxDebugMenu.WBP_TextboxDebugMenu_C"
TRAINER_CLASS = "/Game/Art/trainer/idle/BP_Trainer.BP_Trainer_C"
PLAYER_CONVERSATION_CLASS = "/Game/Blueprints/Overworld/Dialogue/BP_PlayerConversationComponent.BP_PlayerConversationComponent_C"


def resolve_alias(type_id):
    if type_id == "Utilities|Operators|Modulo":
        return "Math|Integer|%(Integer)", None
    prefix, _, suffix = type_id.partition("|")
    owners = {"NPC": NPC_CLASS, "Speech": SPEECH_CLASS, "Debug": DEBUG_CLASS,
              "Menu": MENU_CLASS, "Trainer": TRAINER_CLASS,
              "PlayerConversation": PLAYER_CONVERSATION_CLASS,
              "Image": "/Script/UMG.Image", "ImageFunction": "/Script/UMG.Image"}
    if prefix not in owners:
        return type_id, None
    class_names = {"NPC": "BPNPCDialogueComponent", "Speech": "WBPNPCDialogue",
                   "Debug": "BPTextboxDebugComponent", "Menu": "WBPTextboxDebugMenu", "Trainer": "BPTrainer",
                   "PlayerConversation": "BPPlayerConversationComponent"}
    if prefix in class_names:
        return "Class|" + class_names[prefix] + "|" + suffix, unreal.load_class(None, owners[prefix])
    real_id = {
        "NPC|GetMessages": "Variables|Dialogue|GetMessages",
        "NPC|GetFacingIndex": "Variables|Facing|GetFacingIndex",
        "NPC|GetNeutralFlipbooks": "Variables|FacingAnimation|GetNeutralFlipbooks",
        "NPC|GetConversationActive": "Variables|ConversationState|GetConversationActive",
        "Speech|GetIsRevealing": "Variables|RevealState|GetIsRevealing",
        "Speech|SetSpeaker": "Variables|Placement|SetSpeaker",
        "Debug|GetMenuOpen": "Variables|MenuState|GetMenuOpen",
        "Debug|GetAppliedVariantIndex": "Variables|TextboxStyles|GetAppliedVariantIndex",
        "Trainer|GetFacingDirection": "Variables|Default|GetFacingDirection",
        "Image|SetBrush": "Appearance|SetBrush",
        "Image|SetBrushfromTexture": "Appearance|SetBrushfromTexture",
        "Image|GetDynamicMaterial": "Appearance|GetDynamicMaterial",
    }.get(type_id, "CallFunction|" + suffix)
    return real_id, unreal.load_class(None, owners[prefix])


def write_graph(blueprint, name, code):
    graph = BlueprintTools.get_graph(blueprint, name)
    delegates = []

    def create_node(target_graph, type_id, position):
        if type_id.startswith("Delegate|"):
            node = BlueprintTools.create_node(target_graph, "EventDispatchers|CreateEvent", position)
            delegates.append((node, type_id.split("|", 1)[1]))
            return node
        real_id, declaring_class = resolve_alias(type_id)
        if real_id.startswith("Variables|Default|"):
            member = real_id.rsplit("|", 1)[-1]
            matches = [candidate for candidate in BlueprintTools.find_node_types(target_graph, member)
                       if candidate.startswith("Variables|") and candidate.endswith("|" + member)]
            if len(matches) == 1:
                real_id = matches[0]
        return BlueprintTools.create_node(target_graph, real_id, position, declaring_class)

    Transpiler(graph, create_node, BlueprintTools.connect_pins,
               BlueprintTools._get_node_info, BlueprintTools.set_pin_value,
               lambda target: BlueprintTools.find_nodes(target),
               delete_node_fn=BlueprintTools.delete_node,
               find_node_types_fn=lambda term: BlueprintTools.find_node_types(graph, term)).transpile(code)
    for node, function_name in delegates:
        # The DSL omits delegate-valued inputs. Connect this explicit callback
        # before selecting its function, so Unreal knows the required signature.
        dispatcher = {"ApplyVariant": "OnVariantApplied", "CloseMenu": "OnCloseRequested"}[function_name]
        bindings = [candidate for candidate in BlueprintTools.find_nodes(graph, "")
                    if BlueprintTools._get_node_info(candidate).type_id.endswith("BindEventto" + dispatcher)]
        if len(bindings) != 1:
            raise RuntimeError("Expected one binding for " + dispatcher)
        output = next(pin.pin_id for pin in BlueprintTools._get_node_info(node).output_pins
                      if pin.name == "OutputDelegate")
        destination = next(pin.pin_id for pin in BlueprintTools._get_node_info(bindings[0]).input_pins
                           if pin.name == "Delegate")
        BlueprintTools.connect_pins(output, destination)
        BlueprintTools.set_create_event_function(node, function_name)
    return BlueprintTools.read_graph_dsl(graph)


def run():
    batch = json.loads((TOOL_DIR / "graph-batch.json").read_text())
    allowed = {
        "/Game/Blueprints/Overworld/Dialogue/BP_NPCDialogueComponent",
        "/Game/Blueprints/Overworld/Dialogue/BP_PlayerConversationComponent",
        "/Game/Blueprints/Overworld/Dialogue/BP_TextboxDebugComponent",
        "/Game/UI/Overworld/Dialogue/WBP_NPCDialogue",
        "/Game/Blueprints/Overworld/NPCs/BP_Worker_NPC",
        "/Game/Art/trainer/idle/BP_Trainer",
        "/Game/UI/Overworld/Debug/WBP_TextboxDebugMenu",
    }
    report = TOOL_DIR / "../../../.." / "production/evidence/worker-dialogue-20261003" / batch["report_name"]
    report.parent.mkdir(parents=True, exist_ok=True)
    written = {}
    try:
        for path, graphs in batch["blueprints"].items():
            if path not in allowed:
                raise RuntimeError("Out-of-scope Blueprint: " + path)
            blueprint = unreal.load_asset(path)
            if blueprint is None:
                raise RuntimeError("Missing Blueprint: " + path)
            written[path] = {}
            for name, code in graphs.items():
                written[path][name] = write_graph(blueprint, name, code)
                report.write_text(json.dumps({"success": False, "in_progress": True, "graphs": written}, indent=2))
            BlueprintTools.compile_blueprint(blueprint, warnings_as_errors=True)
            if not unreal.EditorAssetLibrary.save_loaded_asset(blueprint, only_if_is_dirty=False):
                raise RuntimeError("Saving failed: " + path)
        report.write_text(json.dumps({"success": True, "graphs": written}, indent=2))
    except Exception as error:
        report.write_text(json.dumps({"success": False, "error": str(error), "graphs": written}, indent=2))
        raise


run()
