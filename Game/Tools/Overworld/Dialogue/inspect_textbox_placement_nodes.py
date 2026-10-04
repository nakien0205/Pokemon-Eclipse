"""Discover live Blueprint signatures used by the textbox placement graphs."""


def run():
    graph = ref("/Game/UI/Overworld/Dialogue/WBP_NPCDialogue.WBP_NPCDialogue:UpdateTailLayout")
    found = invoke(BLUEPRINT_TOOLS, "find_node_types", {
        "graph": graph, "type_id_filter": "IsValid", "context_pins": []})
    nodes = ("Slot|SlotasVerticalBoxSlot", "Layout|VerticalBoxSlot|SetPadding",
             "Widget|Transform|SetRenderTranslation", "Utilities|Struct|MakeMargin",
             "Actor|GetComponentsbyTag", "Transformation|GetWorldLocation")
    return {"valid_types": found, "pins": {
        node: invoke(BLUEPRINT_TOOLS, "get_node_type_pins", {"graph": graph, "type_id": node})
        for node in nodes}}
