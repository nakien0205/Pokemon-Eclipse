"""Non-PIE structural checks, run with Unreal MCP execute_tool_script.

Requires StartTown loaded. This validates authored assets and graph wiring;
it does not execute gameplay or establish movement-feel/PIE acceptance.
"""
import json

BP = "/Game/Art/trainer/idle/BP_Trainer.BP_Trainer"
PLAYER = "/Game/Maps/Overworld/StartTown.StartTown:PersistentLevel.BP_Trainer_C_1"
INPUT_ROOT = "/Game/Art/trainer/idle/"


def properties(path, names):
    result = execute_tool("editor_toolset.toolsets.object.ObjectTools.get_properties",
                          json.dumps({"instance": {"refPath": path}, "properties": names}))
    return json.loads(result["returnValue"])


def graphs():
    return execute_tool("editor_toolset.toolsets.blueprint.BlueprintTools.list_graphs",
                        json.dumps({"blueprint": {"refPath": BP}}))["returnValue"]


def nodes(graph):
    refs = execute_tool("editor_toolset.toolsets.blueprint.BlueprintTools.find_nodes",
                        json.dumps({"graph": graph, "title": ""}))["returnValue"]
    return execute_tool("editor_toolset.toolsets.blueprint.BlueprintTools.get_node_infos",
                        json.dumps({"nodes": refs}))["returnValue"]


def variables():
    return execute_tool("editor_toolset.toolsets.blueprint.BlueprintTools.list_variables",
                        json.dumps({"blueprint": {"refPath": BP}}))["returnValue"]


def compile_blueprint():
    return execute_tool("editor_toolset.toolsets.blueprint.BlueprintTools.compile_blueprint",
                        json.dumps({"blueprint": {"refPath": BP}, "warnings_as_errors": True}))


def is_pie_running():
    return execute_tool("EditorToolset.EditorAppToolset.IsPIERunning", "{}")["returnValue"]


def pin(node, direction, name):
    return next(p for p in node[direction + "_pins"] if p["name"] == name)


def one_node(items, suffix):
    matches = [n for n in items if n["type_id"].endswith(suffix)]
    assert len(matches) == 1, (suffix, len(matches))
    return matches[0]


def connected(source, output_name, target, input_name):
    return pin(target, "input", input_name)["pin_id"] in pin(source, "output", output_name)["connected_pins"]


def run():
    assert not is_pie_running(), "Do not inspect or control owner PIE"
    compile_blueprint()
    checks = ["Blueprint compiles with warnings treated as errors"]
    graph_nodes = {g["refPath"].split(":")[-1]: nodes(g) for g in graphs()}
    assert "TryStartStep" not in graph_nodes
    assert not set(variables()).intersection({"StepDistance", "StepDuration", "StepTarget",
        "UpHeld", "DownHeld", "LeftHeld", "RightHeld", "RunStepDuration", "ActiveStepDuration",
        "StepIsRunning", "AnimationCyclesPerStep"})
    all_nodes = [n for items in graph_nodes.values() for n in items]
    assert not any("SetActorLocation" in n["type_id"] or "KeyboardEvents" in n["type_id"] for n in all_nodes)
    checks.append("No grid state, grid function, direct-key events, or teleport movement remains")

    events = graph_nodes["EventGraph"]
    move_event = one_node(events, "EnhancedInputActionIA_Move")
    move_call = one_node(events, "|ApplyGroundMovementInput")
    assert connected(move_event, "Triggered", move_call, "execute")
    assert connected(move_event, "ActionValue", move_call, "Input")
    checks.append("IA_Move Triggered and ActionValue feed the ground-input function")
    move = graph_nodes["ApplyGroundMovementInput"]
    split = one_node(move, "|BreakVector2D")
    vector = one_node(move, "|MakeVector")
    clamp = one_node(move, "|Vector_ClampSizeMax2D")
    add = one_node(move, "|AddMovementInput")
    assert connected(split, "Y", vector, "X") and connected(split, "X", vector, "Y")
    assert connected(vector, "ReturnValue", clamp, "A")
    assert float(pin(clamp, "input", "Max")["value"]) == 1.0
    assert connected(clamp, "ReturnValue", add, "WorldDirection")
    checks.append("Correct world-axis conversion and unit-length diagonal clamp are connected")

    mapping = properties(INPUT_ROOT + "IMC_Player.IMC_Player", ["defaultKeyMappings"])
    mappings = mapping["defaultKeyMappings"]["mappings"]
    by_key = {m["key"]: m for m in mappings}
    expected_keys = {"LeftShift", "Up", "Down", "Left", "Right", "Gamepad_Left2D",
        "Gamepad_DPad_Up", "Gamepad_DPad_Down", "Gamepad_DPad_Left", "Gamepad_DPad_Right",
        "Gamepad_FaceButton_Right"}
    assert len(mappings) == len(expected_keys) and set(by_key) == expected_keys
    for key, mapping in by_key.items():
        expected_action = "IA_Run" if key in {"LeftShift", "Gamepad_FaceButton_Right"} else "IA_Move"
        assert mapping["action"]["refPath"] == INPUT_ROOT + expected_action + "." + expected_action
        assert not mapping["triggers"]
    for key in ["Right", "Gamepad_Left2D", "Gamepad_DPad_Right", "Gamepad_FaceButton_Right", "LeftShift"]:
        assert not by_key[key]["modifiers"]
    for key, kinds in [("Left", ["Negate"]), ("Up", ["SwizzleAxis"]),
                       ("Down", ["Negate", "SwizzleAxis"]),
                       ("Gamepad_DPad_Left", ["Negate"]),
                       ("Gamepad_DPad_Up", ["SwizzleAxis"]),
                       ("Gamepad_DPad_Down", ["Negate", "SwizzleAxis"])]:
        modifiers = by_key[key]["modifiers"]
        assert len(modifiers) == len(kinds)
        for modifier, kind in zip(modifiers, kinds):
            path = modifier["refPath"]
            assert "InputModifier" + kind in path
            if kind == "Negate":
                assert properties(path, ["bX"])["bX"]
            else:
                assert properties(path, ["order"])["order"] == "YXZ"
    action = properties(INPUT_ROOT + "IA_Move.IA_Move", ["valueType", "accumulationBehavior", "triggers", "modifiers"])
    assert action == {"valueType": "Axis2D", "accumulationBehavior": "Cumulative", "triggers": [], "modifiers": []}
    checks.append("Keyboard and gamepad mappings share the new movement/run actions with correct modifiers")

    for path in [BP, PLAYER]:
        values = properties(path, ["walkSpeed", "runSpeed", "animationStartSpeed", "animationStopSpeed",
            "runAnimationSpeed", "facingAxisHysteresis", "walkStrideDistance", "runStrideDistance", "bUseControllerRotationYaw"])
        assert values["walkSpeed"] == 80 and values["runSpeed"] == 160
        assert 0 <= values["animationStopSpeed"] < values["animationStartSpeed"] < values["walkSpeed"]
        assert values["walkSpeed"] < values["runAnimationSpeed"] < values["runSpeed"]
        assert values["facingAxisHysteresis"] > 1
        assert values["walkStrideDistance"] > 0 and values["runStrideDistance"] > 0
        assert not values["bUseControllerRotationYaw"]
    checks.append("Blueprint and placed player have valid tuning and preserve paper-facing rotation")
    for path in ["/Game/Art/trainer/idle/BP_Trainer.Default__BP_Trainer_C:CharMoveComp", PLAYER + ".CharMoveComp"]:
        values = properties(path, ["movementMode", "defaultLandMovementMode", "maxWalkSpeed", "maxAcceleration",
            "brakingDecelerationWalking", "groundFriction", "bOrientRotationToMovement", "bUseControllerDesiredRotation", "bTickBeforeOwner"])
        assert values["movementMode"] == values["defaultLandMovementMode"] == "MOVE_Walking"
        assert values["maxWalkSpeed"] == 80 and values["maxAcceleration"] == 1600
        assert values["brakingDecelerationWalking"] == 2400 and values["groundFriction"] == 8
        assert not values["bOrientRotationToMovement"] and not values["bUseControllerDesiredRotation"]
        assert values["bTickBeforeOwner"]
    checks.append("CharacterMovement enabled on Blueprint and placed player with expected settings")
    sprite = properties(PLAYER + ".Sprite0", ["relativeLocation", "relativeRotation", "relativeScale3D", "sourceFlipbook"])
    assert sprite["relativeLocation"] == {"x": 0, "y": 0, "z": -130}
    assert sprite["relativeRotation"] == {"pitch": 0, "yaw": 90, "roll": 0}
    assert sprite["relativeScale3D"] == {"x": 0.16, "y": 0.16, "z": 0.16}
    assert sprite["sourceFlipbook"]["refPath"] == INPUT_ROOT + "front_idle.front_idle"
    checks.append("Authored sprite transform and editor preview flipbook unchanged")
    return {"status": "PASS", "scope": "non-PIE asset and graph validation", "checks": checks,
            "graph_count": len(graph_nodes), "node_count": len(all_nodes), "owner_PIE": "NOT RUN - required"}
