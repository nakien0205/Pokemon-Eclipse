"""Focused saved-asset and Graph checks; never runs gameplay or PIE."""
import json
from pathlib import Path
import unreal
from editor_toolset.toolsets.blueprint import BlueprintTools
from editor_toolset.toolsets.object import ObjectTools


NPC = "/Game/Blueprints/Overworld/Dialogue/BP_NPCDialogueComponent"
PLAYER = "/Game/Blueprints/Overworld/Dialogue/BP_PlayerConversationComponent"
DEBUG = "/Game/Blueprints/Overworld/Dialogue/BP_TextboxDebugComponent"
SPEECH = "/Game/UI/Overworld/Dialogue/WBP_NPCDialogue"
MENU = "/Game/UI/Overworld/Debug/WBP_TextboxDebugMenu"
TRAINER = "/Game/Art/trainer/idle/BP_Trainer"
WORKER = "/Game/Blueprints/Overworld/NPCs/BP_Worker_NPC"
PRESET = "/Game/Blueprints/Overworld/NPCs/BP_WorkerDialogueComponent"
REPORT = Path(unreal.Paths.project_dir()) / "../production/evidence/worker-dialogue-20261003/focused-validation.json"


def graph_nodes(path, name):
    graph = BlueprintTools.get_graph(unreal.load_asset(path), name)
    return BlueprintTools.get_node_infos(BlueprintTools.find_nodes(graph, ""))


def graph_text(path, name):
    return BlueprintTools.read_graph_dsl(BlueprintTools.get_graph(unreal.load_asset(path), name)).lower()


def properties(obj, names):
    return json.loads(ObjectTools.get_properties(obj, names))


def pin(node, direction, name):
    return next(item for item in getattr(node, direction + "_pins") if item.name == name)


def check_input():
    events = graph_nodes(TRAINER, "EventGraph")
    routes = {"IA_NPCInteract": ("Started",), "IA_NPCAdvance": ("Started", "Completed", "Canceled"),
              "IA_TextboxDebug": ("Started",), "IA_TextboxPrevious": ("Started",),
              "IA_TextboxNext": ("Started",), "IA_TextboxClose": ("Started",), "IA_Move": ("Triggered",)}
    for action, triggers in routes.items():
        matches = [node for node in events if node.type_id.endswith("EnhancedInputAction" + action)]
        assert len(matches) == 1, (action, len(matches))
        for trigger in triggers:
            assert pin(matches[0], "output", trigger).connected_pins, (action, trigger)
    move = next(node for node in events if node.type_id.endswith("EnhancedInputActionIA_Move"))
    assert pin(move, "output", "ActionValue").connected_pins
    context = unreal.load_asset("/Game/Input/Overworld/Dialogue/IMC_OverworldDialogue")
    mappings = properties(context, ["defaultKeyMappings"])["defaultKeyMappings"]["mappings"]
    expected = {"C": "IA_NPCInteract", "X": "IA_NPCAdvance", "F9": "IA_TextboxDebug",
                "Left": "IA_TextboxPrevious", "Right": "IA_TextboxNext", "Escape": "IA_TextboxClose"}
    assert len(mappings) == len(expected)
    for mapping in mappings:
        assert mapping["action"]["refPath"].endswith("." + expected[mapping["key"]])
    for function in ("HandleNPCInteractInput", "HandleTextboxDebugPrevious", "HandleTextboxDebugNext"):
        suffix = {"HandleNPCInteractInput": "ApplyPreview", "HandleTextboxDebugPrevious": "SelectPrevious",
                  "HandleTextboxDebugNext": "SelectNext"}[function]
        call = next(node for node in graph_nodes(TRAINER, function) if node.type_id.endswith("|" + suffix))
        assert pin(call, "input", "self").type_id == "BP Textbox Debug Component Object Reference"
    return "Six separate Enhanced Input actions, X release paths, and original movement wiring are connected"


def check_conversation():
    interact = graph_text(PLAYER, "Interact")
    assert all(term in interact for term in ("getisrevealing", "revealall", "setmouthmoving", "advancemessage"))
    assert "advancemessage" in graph_text(PLAYER, "AdvancePressed")
    advance = graph_text(PLAYER, "AdvanceMessage")
    assert "showcurrentmessage" in advance and "endconversation" in advance
    update = graph_text(PLAYER, "UpdateConversation")
    assert "getisrevealing" in update and "advancemessage" in update and "getholdrepeatseconds" in update
    selection = graph_text(PLAYER, "FindFacingNPC")
    assert '"/script/engine.pawn"' in selection and "getmessages" in selection and "dot" in selection
    gate = graph_text(PLAYER, "UpdateMovementGate")
    assert "setignoremoveinput" in gate and "getmenuopen" in gate and "stopmovementimmediately" in gate
    assert "setignoremoveinput" in graph_text(PLAYER, "ReleaseConversationInput")
    facing = graph_nodes(NPC, "FacePlayer")
    outputs = [pin(node, "input", "FacingIndex").value for node in facing if node.type_id.endswith("SetFacingIndex")]
    assert sorted(int(value) for value in outputs) == [0, 0, 1, 2, 3], outputs
    return "C reveals unfinished text or advances finished text; X advance/repeat, NPC targeting, mouth gating, facing, and movement cleanup exist"


def check_widget_layout():
    show = graph_text(SPEECH, "ShowMessage")
    assert "getdesiredsize" in show and "force" in show and "getpadding" in show
    assert show.index("settext") < show.index("setwidthoverride") < show.index("refreshrevealedtext")
    events = graph_text(SPEECH, "EventGraph")
    assert "setwidthoverride" not in events and "setheightoverride" not in events
    reveal = graph_text(SPEECH, "RefreshRevealedText")
    assert "<hidden>" in reveal and "getsubstring" in reveal
    cdo = BlueprintTools.get_default_object(unreal.load_asset(SPEECH))
    styles = properties(cdo, ["frameBrushes", "tailBrushes", "textStyleTables"])
    assert all(len(value) == 3 for value in styles.values())
    tree = SPEECH + ".WBP_NPCDialogue:WidgetTree."
    text = unreal.find_object(None, tree + "MessageText")
    values = properties(text, ["wrapTextAt", "autoWrapText", "textStyleSet"])
    assert values["wrapTextAt"] > 0 and not values["autoWrapText"]
    for name in ("FrameBody", "SpeakerTail"):
        widget = unreal.find_object(None, tree + name)
        assert properties(widget, ["brush"])["brush"]["resourceObject"]["refPath"].startswith("/Game/UI/Overworld/Dialogue/Materials/")
    return "Authored frame/tail/styles, word wrapping, full-message measurement, and no per-tick resizing are saved"


def check_carousel():
    for name in ("SelectPrevious", "SelectNext"):
        text = graph_text(MENU, name)
        assert "array|length" in text and ("%" in text or "modulo" in text)
    assert "getpreviewindex" in graph_text(MENU, "ApplyPreview")
    bindings = [node for node in graph_nodes(DEBUG, "OpenMenu") if "BindEventtoOn" in node.type_id]
    assert len(bindings) == 2
    assert all(pin(node, "input", "Delegate").connected_pins for node in bindings)
    for name in ("PreviousPreview", "NextPreview"):
        widget = unreal.find_object(None, MENU + ".WBP_TextboxDebugMenu:WidgetTree." + name)
        path = properties(widget, ["brush"])["brush"]["resourceObject"]["refPath"]
        assert "MI_TextboxPreviewBlur_" in path
    template = unreal.find_object(None, TRAINER + ".BP_Trainer_C:TextboxDebug_GEN_VARIABLE")
    assert len(properties(template, ["textboxTextures"])["textboxTextures"]) == 3
    return "Array-length carousel wrapping, current-preview Apply, both callbacks, and independent real blur brushes are connected"


def check_worker():
    actors = [actor for actor in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
              if actor.get_actor_label() == "Worker_NPC"]
    assert len(actors) == 1
    worker = actors[0]
    npc = worker.get_component_by_class(unreal.load_class(None, NPC + ".BP_NPCDialogueComponent_C"))
    assert npc.get_class() == unreal.load_asset(PRESET).generated_class()
    values = properties(npc, ["messages", "neutralFlipbooks", "talkFlipbooks"])
    assert len(values["messages"]) == 2
    assert len(values["neutralFlipbooks"]) == len(values["talkFlipbooks"]) == 4
    idle = properties(worker, ["sleepyCloseByFacing", "yawnByFacing"])
    assert len(idle["sleepyCloseByFacing"]) == len(idle["yawnByFacing"]) == 4
    for view in ("Front", "Back", "Left"):
        flipbook = unreal.load_asset("/Game/Art/Characters/OfficeWorker/Flipbooks/FB_OfficeWorker_" + view + "_Talk")
        assert len(flipbook.get_editor_property("key_frames")) == 6
        assert flipbook.get_editor_property("frames_per_second") == 10
        assert abs(flipbook.get_total_duration() - 0.6) < 0.00001
    assert "cleartimer" in graph_text(WORKER, "UpdateConversationIdle")
    assert "getconversationactive" in graph_text(WORKER, "PlayNextIdle")
    location = worker.get_actor_location()
    scale = worker.get_actor_scale3d()
    assert abs(location.x - 150) < 0.01 and abs(location.y + 1400) < 0.01 and abs(location.z - 348) < 0.01
    assert abs(scale.x - 0.7775) < 0.0001
    return "Placed worker keeps the owner's transform, has two messages and four facing slots, and retains gated sleepy/yawn idle"


def run():
    results = []
    try:
        for path in (NPC, PRESET, PLAYER, DEBUG, SPEECH, MENU, TRAINER, WORKER):
            BlueprintTools.compile_blueprint(unreal.load_asset(path), warnings_as_errors=True)
        results.append("All eight scoped Blueprints compile with warnings treated as errors")
        for check in (check_input, check_conversation, check_widget_layout, check_carousel, check_worker):
            results.append(check())
        REPORT.write_text(json.dumps({"success": True, "checks": results, "scope": "Editor structure only; owner PIE pending"}, indent=2))
    except Exception as error:
        import traceback
        REPORT.write_text(json.dumps({"success": False, "checks": results, "error": str(error), "traceback": traceback.format_exc()}, indent=2))
        raise


run()
