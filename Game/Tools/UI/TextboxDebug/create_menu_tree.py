"""Create the textbox carousel's independent, Designer-editable widget tree.

Run once through editor_rpc.py call_tool --script. Refuses an existing asset.
This script only establishes widget identity and hierarchy; layout and brushes
are applied after inspecting each live widget and CanvasPanelSlot schema.
"""

import json


FOLDER = "/Game/UI/Overworld/Debug"
NAME = "WBP_TextboxDebugMenu"
PATH = FOLDER + "/" + NAME


def call(toolset, method, arguments):
    result = execute_tool(toolset + "." + method, json.dumps(arguments))
    if not isinstance(result, dict) or "returnValue" not in result:
        raise RuntimeError(f"{toolset}.{method} failed: {result}")
    return result["returnValue"]


def add(blueprint, widget_type, name, parent=None):
    arguments = {
        "widgetBlueprint": blueprint,
        "widgetClass": {"refPath": "/Script/UMG." + widget_type},
        "widgetDisplayName": name,
    }
    if parent is not None:
        arguments["parentWidget"] = parent
    info = call("UMGToolSet.UMGToolSet", "AddWidget", arguments)
    if not info or not info.get("widget"):
        raise RuntimeError(f"Could not add {widget_type} {name}: {info}")
    return info


def run():
    if call("editor_toolset.toolsets.asset.AssetTools", "exists", {"path": PATH}):
        blueprint = {"refPath": PATH + "." + NAME}
        existing = call("UMGToolSet.UMGToolSet", "GetWidgets", {
            "widgetBlueprint": blueprint,
        })["widgets"]
        if len(existing) != 1 or existing[0]["widgetName"] != "CarouselCanvas":
            raise RuntimeError(f"Refusing to overwrite existing menu: {PATH}")
        root = existing[0]
    else:
        blueprint = call("UMGToolSet.UMGToolSet", "CreateWidgetBlueprint", {
            "folderPath": FOLDER, "assetName": NAME,
            "parentClass": {"refPath": "/Script/UMG.UserWidget"},
        })
        root = add(blueprint, "CanvasPanel", "CarouselCanvas")
    if not blueprint:
        raise RuntimeError("Widget Blueprint creation returned no asset")
    widgets = {}
    for name in ("PreviousPreview", "CurrentPreview", "NextPreview"):
        widgets[name] = add(blueprint, "Image", name, root["widget"])
    for name, label in (("PreviousButton", "<"),
                        ("NextButton", ">"), ("ApplyButton", "Apply")):
        button = add(blueprint, "Button", name, root["widget"])
        widgets[name] = button
        widgets[name + "Label"] = add(blueprint, "TextBlock", name + "Label", button["widget"])
    for name in ("PreviousPreview", "CurrentPreview", "NextPreview",
                 "PreviousButton", "NextButton", "ApplyButton"):
        call("UMGToolSet.UMGToolSet", "ToggleWidgetAsVariable", {
            "widgetBlueprint": blueprint, "widget": widgets[name]["widget"],
            "bIsVariable": True,
        })
    return {"blueprint": blueprint, "widgets": widgets,
            "tree": call("UMGToolSet.UMGToolSet", "GetWidgets", {
                "widgetBlueprint": blueprint,
            })}
