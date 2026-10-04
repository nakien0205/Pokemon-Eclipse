"""Inspect exact pins for the bounded conversation Graph authoring step."""


def run():
    npc = ref("/Game/Blueprints/Overworld/Dialogue/BP_NPCDialogueComponent.BP_NPCDialogueComponent:EventGraph")
    player = ref("/Game/Blueprints/Overworld/Dialogue/BP_PlayerConversationComponent.BP_PlayerConversationComponent:EventGraph")
    widget = ref("/Game/UI/Overworld/Dialogue/WBP_NPCDialogue.WBP_NPCDialogue:EventGraph")
    chosen = [
        (npc, "Components|GetOwner"), (npc, "Actor|GetComponentbyClass"),
        (npc, "Utilities|Casting|CastToPaperFlipbookComponent"),
        (npc, "Transformation|SetRelativeScale3D"),
        (npc, "Utilities|Array|Get(acopy)"), (npc, "Utilities|Array|Length"),
        (widget, "Widget|SetText"), (widget, "Widget|SetText(Text)"),
        (widget, "Appearance|SetBrush"), (widget, "Widget|SetTextStyleSet"),
        (widget, "Viewport|ProjectWorldLocationtoWidgetPosition"),
        (widget, "UserInterface|Viewport|SetPositioninViewport"),
        (widget, "UserInterface|Viewport|SetDesiredSizeinViewport"),
        (widget, "Utilities|String|Left"), (widget, "Utilities|String|GetSubstring"),
        (widget, "Utilities|String|Replace"), (widget, "Utilities|String|Append"),
        (widget, "Math|Float|Floor"),
        (player, "UserInterface|CreateWidget"),
        (player, "Input|SetIgnoreMoveInput"), (player, "Math|Vector|Normalize2D(Vector)"),
    ]
    details = {}
    for graph, node_type in chosen:
        details[node_type] = invoke(BLUEPRINT_TOOLS, "get_node_type_pins", {"graph": graph, "type_id": node_type})
    contextual = {}
    for variable, scope in (("ActiveNPC", player), ("DialogueWidget", player), ("MessageText", widget), ("FrameBody", widget)):
        matches = invoke(BLUEPRINT_TOOLS, "find_node_types", {
            "graph": scope, "type_id_filter": "Get" + variable, "context_pins": []})
        node = invoke(BLUEPRINT_TOOLS, "create_node", {
            "graph": scope, "type_id": matches[0], "pos": {"x": -800, "y": -800}})
        info = invoke(BLUEPRINT_TOOLS, "get_node_infos", {"nodes": [node]})[0]
        pins = [pin["pin_id"] for pin in info["output_pins"] if pin["name"] != "then"]
        terms = {"ActiveNPC": ["FacePlayer", "Messages", "ConversationActive", "SetMouthMoving", "SetConversationActive"],
                 "DialogueWidget": ["ShowMessage", "RevealAll", "ApplyVariant", "IsRevealing", "SetSpeaker"],
                 "MessageText": ["SetText", "TextStyle", "WrapTextAt"], "FrameBody": ["SetBrush"]}[variable]
        contextual[variable] = {}
        for term in terms:
            contextual[variable][term] = invoke(BLUEPRINT_TOOLS, "find_node_types", {
                "graph": scope, "type_id_filter": term, "context_pins": pins})
    return {"pins": details, "contextual": contextual}
