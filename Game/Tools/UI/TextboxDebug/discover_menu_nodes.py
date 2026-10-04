"""Read Blueprint node IDs relevant to the textbox carousel Graph."""

import json


GRAPH = {"refPath": "/Game/UI/Overworld/Debug/WBP_TextboxDebugMenu.WBP_TextboxDebugMenu:RefreshPreviews"}
QUERIES = ("Array|Length", "Array|Get", "SetBrushFromTexture", "GetDynamicMaterial",
           "SetTextureParameterValue", "SetVisibility", "OnVariantApplied",
           "OnCloseRequested", "GetTextboxTextures", "GetPreviewIndex")


def run():
    results = {}
    for query in QUERIES:
        reply = execute_tool("editor_toolset.toolsets.blueprint.BlueprintTools.find_node_types",
                             json.dumps({"graph": GRAPH, "type_id_filter": query,
                                         "context_pins": []}))
        results[query] = reply.get("returnValue")
    return results
