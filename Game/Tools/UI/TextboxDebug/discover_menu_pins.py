"""Read pin signatures before writing the carousel Blueprint DSL."""

import json


GRAPH = {"refPath": "/Game/UI/Overworld/Debug/WBP_TextboxDebugMenu.WBP_TextboxDebugMenu:RefreshPreviews"}
TYPES = ("Utilities|Array|Length", "Utilities|Array|Get(acopy)",
         "Appearance|SetBrushfromTexture", "Appearance|GetDynamicMaterial",
         "Rendering|Material|SetTextureParameterValue", "Widget|SetVisibility",
         "Default|CallOnVariantApplied", "Default|CallOnCloseRequested",
         "Variables|CarouselInput|GetTextboxTextures",
         "Variables|CarouselState|GetPreviewIndex")


def run():
    signatures = {}
    for type_id in TYPES:
        answer = execute_tool("editor_toolset.toolsets.blueprint.BlueprintTools.get_node_type_pins",
                              json.dumps({"graph": GRAPH, "type_id": type_id}))
        signatures[type_id] = answer.get("returnValue")
    return signatures
