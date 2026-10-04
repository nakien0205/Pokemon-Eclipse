"""Set the menu's real Designer previews and owner-editable layout."""

import json


BLUEPRINT = {"refPath": "/Game/UI/Overworld/Debug/WBP_TextboxDebugMenu.WBP_TextboxDebugMenu"}
ASSET_ROOT = "/Game/UI/Overworld"


def call(name, arguments):
    result = execute_tool(name, json.dumps(arguments))
    if not isinstance(result, dict) or "returnValue" not in result:
        raise RuntimeError(f"{name} failed: {result}")
    return result["returnValue"]


def get(instance, names):
    schema = json.loads(call("editor_toolset.toolsets.object.ObjectTools.list_properties", {
        "instance": instance,
    }))
    unknown = set(names) - set(schema)
    if unknown:
        raise RuntimeError(f"Unknown properties {unknown} on {instance}")
    return json.loads(call("editor_toolset.toolsets.object.ObjectTools.get_properties", {
        "instance": instance, "properties": names,
    }))


def set_values(instance, values):
    get(instance, list(values))
    call("editor_toolset.toolsets.object.ObjectTools.set_properties", {
        "instance": instance, "values": json.dumps(values),
    })


def canvas_slot(slot, x, y, width, height, z):
    data = get(slot, ["layoutData"])["layoutData"]
    data["anchors"] = {"minimum": {"x": 0.5, "y": 0.5},
                       "maximum": {"x": 0.5, "y": 0.5}}
    data["alignment"] = {"x": 0.5, "y": 0.5}
    data["offsets"] = {"left": x, "top": y,
                       "right": width, "bottom": height}
    set_values(slot, {"layoutData": data, "zOrder": z, "bAutoSize": False})


def image(widget, resource):
    brush = get(widget, ["brush"])["brush"]
    brush["resourceObject"] = {"refPath": resource + "." + resource.rsplit("/", 1)[-1]}
    brush["imageSize"] = {"x": 1672, "y": 941}
    brush["drawAs"] = "Image"
    set_values(widget, {"brush": brush})


def run():
    tree = call("UMGToolSet.UMGToolSet.GetWidgets", {"widgetBlueprint": BLUEPRINT})
    widgets = {item["widgetName"]: item for item in tree["widgets"]}
    placements = {
        "PreviousPreview": (-735, -120, 320, 180, 0),
        "CurrentPreview": (0, -120, 880, 495, 1),
        "NextPreview": (735, -120, 320, 180, 0),
        "PreviousButton": (-735, 55, 90, 64, 2),
        "NextButton": (735, 55, 90, 64, 2),
        "ApplyButton": (0, 330, 260, 72, 2),
    }
    for name, placement in placements.items():
        canvas_slot(widgets[name]["slot"], *placement)
    image(widgets["PreviousPreview"]["widget"],
          ASSET_ROOT + "/Debug/MI_TextboxPreviewBlur_Left")
    image(widgets["CurrentPreview"]["widget"],
          ASSET_ROOT + "/Dialogue/Textures/T_Textbox_1")
    image(widgets["NextPreview"]["widget"],
          ASSET_ROOT + "/Debug/MI_TextboxPreviewBlur_Right")
    for name, caption, size in (("PreviousButtonLabel", "<", 40),
                                ("NextButtonLabel", ">", 40),
                                ("ApplyButtonLabel", "Apply", 32)):
        widget = widgets[name]["widget"]
        font = get(widget, ["font"])["font"]
        font["size"] = size
        set_values(widget, {"text": caption, "font": font})
    for name in ("PreviousButton", "NextButton", "ApplyButton"):
        set_values(widgets[name]["widget"], {"isFocusable": False})
    return {"designer": "configured", "placements": placements,
            "asset": BLUEPRINT}
