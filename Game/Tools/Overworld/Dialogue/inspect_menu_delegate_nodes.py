"""Read menu callback node pins and layout padding signatures."""


def run():
    graph = ref("/Game/Blueprints/Overworld/Dialogue/BP_TextboxDebugComponent.BP_TextboxDebugComponent:OpenMenu")
    nodes = invoke(BLUEPRINT_TOOLS, "find_nodes", {"graph": graph, "title": ""})
    infos = invoke(BLUEPRINT_TOOLS, "get_node_infos", {"nodes": nodes})
    speech = ref("/Game/UI/Overworld/Dialogue/WBP_NPCDialogue.WBP_NPCDialogue:ShowMessage")
    return {"delegates": [n for n in infos if "BindEvent" in n["type_id"] or "CreateEvent" in n["type_id"]],
            "padding": {kind: invoke(BLUEPRINT_TOOLS, "get_node_type_pins", {"graph": speech, "type_id": kind})
                        for kind in ("Slot|SlotasOverlaySlot", "Class|OverlaySlot|GetPadding", "Utilities|Struct|BreakMargin")}}
