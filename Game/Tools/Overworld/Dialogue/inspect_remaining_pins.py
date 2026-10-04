"""Read only remaining menu/window/layout pin signatures."""


def run():
    graph = ref("/Game/Blueprints/Overworld/Dialogue/BP_TextboxDebugComponent.BP_TextboxDebugComponent:OpenMenu")
    signatures = {}
    for kind in ("Class|PlayerController|SetShowMouseCursor", "Input|SetInputModeGameAndUI", "Input|SetInputModeGameOnly",
                 "Default|BindEventtoOnVariantApplied", "Default|BindEventtoOnCloseRequested"):
        signatures[kind] = invoke(BLUEPRINT_TOOLS, "get_node_type_pins", {"graph": graph, "type_id": kind})
    speech = ref("/Game/UI/Overworld/Dialogue/WBP_NPCDialogue.WBP_NPCDialogue:ShowMessage")
    return {"pins": signatures, "padding": {term: invoke(BLUEPRINT_TOOLS, "find_node_types", {
        "graph": speech, "type_id_filter": term, "context_pins": []}) for term in ("BreakMargin", "SlotasOverlaySlot", "OverlaySlot|GetPadding")}}
