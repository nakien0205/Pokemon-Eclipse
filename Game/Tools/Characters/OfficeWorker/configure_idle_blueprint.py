"""Add owner-editable idle settings to the worker through Unreal MCP tools.

Run with editor_rpc.py --script. Sprite assets must already be imported.
The live Blueprint Graph owns runtime behavior; this is editor authoring only.
"""
import json


BLUEPRINT = {"refPath": "/Game/Blueprints/Overworld/NPCs/BP_Worker_NPC.BP_Worker_NPC"}
SPRITE = {"refPath": "/Game/Blueprints/Overworld/NPCs/BP_Worker_NPC.BP_Worker_NPC_C:WorkerSprite_GEN_VARIABLE"}
FLIPBOOK_ROOT = "/Game/Art/Characters/OfficeWorker/Flipbooks/"


def blueprint_tool(name, arguments):
    return execute_tool("editor_toolset.toolsets.blueprint.BlueprintTools." + name, json.dumps(arguments))


def object_tool(name, arguments):
    if name == "set_properties":
        arguments = {"instance": arguments["instance"], "values": json.dumps(arguments["properties"])}
    return execute_tool("editor_toolset.toolsets.object.ObjectTools." + name, json.dumps(arguments))


def run():
    existing = {name.casefold() for name in json.loads(object_tool("list_properties", {"instance": BLUEPRINT})["returnValue"])}
    settings = [
        ("IdlePauseSeconds", "float", True),
        ("EyeClosingsBetweenYawns", "int", True),
        ("EyeClosingsSinceYawn", "int", False),
    ]
    for name, type_name, editable in settings:
        if name.casefold() not in existing:
            blueprint_tool("add_variable", {"blueprint": BLUEPRINT, "name": name, "type_name": type_name})
        blueprint_tool("set_variable_instance_editable", {"blueprint": BLUEPRINT, "variable_name": name, "instance_editable": editable})
        blueprint_tool("set_variable_category", {"blueprint": BLUEPRINT, "variable_name": name, "category": "Idle Animation" if editable else "Idle State"})
    for name in ["NeutralFlipbook", "SleepyCloseFlipbook", "YawnFlipbook"]:
        if name.casefold() not in existing:
            blueprint_tool("add_object_variable", {"blueprint": BLUEPRINT, "name": name, "object_class": {"refPath": "/Script/Paper2D.PaperFlipbook"}})
        blueprint_tool("set_variable_instance_editable", {"blueprint": BLUEPRINT, "variable_name": name, "instance_editable": True})
        blueprint_tool("set_variable_category", {"blueprint": BLUEPRINT, "variable_name": name, "category": "Idle Animation"})
    blueprint_tool("compile_blueprint", {"blueprint": BLUEPRINT, "warnings_as_errors": True})
    object_tool("list_properties", {"instance": BLUEPRINT})
    object_tool("list_properties", {"instance": SPRITE})
    defaults = {"IdlePauseSeconds": 3.0, "EyeClosingsBetweenYawns": 3, "EyeClosingsSinceYawn": 0}
    for variable, action in [("NeutralFlipbook", "Neutral"), ("SleepyCloseFlipbook", "SleepyClose"), ("YawnFlipbook", "Yawn")]:
        name = "FB_OfficeWorker_Front_" + action
        defaults[variable] = {"refPath": FLIPBOOK_ROOT + name + "." + name}
    object_tool("set_properties", {"instance": BLUEPRINT, "properties": defaults})
    object_tool("set_properties", {"instance": SPRITE, "properties": {
        "sourceFlipbook": defaults["NeutralFlipbook"],
        "relativeLocation": {"x": 0, "y": 0, "z": -104},
        "relativeRotation": {"pitch": 0, "yaw": 90, "roll": 0},
        "relativeScale3D": {"x": 3.2, "y": 3.2, "z": 3.2},
        "mobility": "Movable", "bVisible": True, "bHiddenInGame": False,
        "bGenerateOverlapEvents": False, "castShadow": False, "playRate": 1.0,
    }})
    return {"defaults": object_tool("get_properties", {"instance": BLUEPRINT, "properties": list(defaults)})["returnValue"],
            "sprite": object_tool("get_properties", {"instance": SPRITE, "properties": ["sourceFlipbook", "relativeLocation", "relativeRotation", "relativeScale3D"]})["returnValue"]}
