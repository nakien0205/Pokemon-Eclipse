"""Bind the three Designer buttons to Blueprint EventGraph handlers."""

import json


BLUEPRINT = {"refPath": "/Game/UI/Overworld/Debug/WBP_TextboxDebugMenu.WBP_TextboxDebugMenu"}


def run():
    bound = []
    for name in ("PreviousButton", "NextButton", "ApplyButton"):
        result = execute_tool("UMGToolSet.UMGToolSet.BindToEventProperty", json.dumps({
            "widgetBlueprint": BLUEPRINT,
            "eventName": "OnClicked",
            "propertyName": name,
            "propertyClass": {"refPath": "/Script/UMG.Button"},
        }))
        if result.get("returnValue") is not True:
            raise RuntimeError(f"Could not bind {name}.OnClicked: {result}")
        bound.append(name)
    return {"bound": bound}
