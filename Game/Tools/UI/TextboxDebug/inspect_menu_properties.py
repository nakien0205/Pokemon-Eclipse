"""Read the exact editable property names and current values of menu widgets."""

import json


BLUEPRINT = {"refPath": "/Game/UI/Overworld/Debug/WBP_TextboxDebugMenu.WBP_TextboxDebugMenu"}


def call(name, arguments):
    result = execute_tool(name, json.dumps(arguments))
    if not isinstance(result, dict) or "returnValue" not in result:
        raise RuntimeError(f"{name} failed: {result}")
    return result["returnValue"]


def inspect(instance):
    names = json.loads(call("editor_toolset.toolsets.object.ObjectTools.list_properties", {
        "instance": instance,
    }))
    selected = [name for name in names if name.lower() in {
        "brush", "position", "size", "anchors", "alignment", "zorder",
        "text", "colorandopacity", "backgroundcolor", "renderopacity",
        "visibility", "padding", "horizontalalignment", "verticalalignment",
        "layoutdata", "widgetstyle", "font",
    }]
    values = call("editor_toolset.toolsets.object.ObjectTools.get_properties", {
        "instance": instance, "properties": selected,
    }) if selected else None
    return {"names": names, "values": values}


def run():
    tree = call("UMGToolSet.UMGToolSet.GetWidgets", {"widgetBlueprint": BLUEPRINT})
    result = {}
    for info in tree["widgets"]:
        result[info["widgetName"]] = {"widget": inspect(info["widget"]),
                                      "slot": inspect(info["slot"]) if isinstance(info.get("slot"), dict) else None,
                                      "ref": info["widget"]}
    return result
