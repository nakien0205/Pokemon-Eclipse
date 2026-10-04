"""Add the speech widget's editable tail geometry and speaker anchor reference."""


def run():
    blueprint = ref("/Game/UI/Overworld/Dialogue/WBP_NPCDialogue.WBP_NPCDialogue")
    for name in ("TailSizes", "TailOffsets", "TailTipOffsets"):
        add_value(blueprint, name, "Vector2D", "Tail Geometry", True, True)
    add_value(blueprint, "TailOverlaps", "float", "Tail Geometry", True, True)
    add_reference(blueprint, "SpeakerAnchor", "/Script/Engine.SceneComponent", "Placement")
    create_function(blueprint, "ResolveSpeakerAnchor")
    create_function(blueprint, "GetSpeakerLocation", (("Location", "Vector", False),))
    create_function(blueprint, "UpdateTailLayout")
    graph = ref("/Game/UI/Overworld/Dialogue/WBP_NPCDialogue.WBP_NPCDialogue:UpdateTailLayout")
    return {term: invoke(BLUEPRINT_TOOLS, "find_node_types", {"graph": graph, "type_id_filter": term, "context_pins": []})
            for term in ("SlotasVerticalBoxSlot", "VerticalBoxSlot|SetPadding", "GetWorldLocation", "GetComponentsByTag",
                         "SetRenderTranslation", "MakeMargin")}
