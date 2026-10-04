"""Read only the node IDs/pins needed by the NPC conversation assets."""


def run():
    graphs = {
        "npc": ref("/Game/Blueprints/Overworld/Dialogue/BP_NPCDialogueComponent.BP_NPCDialogueComponent:EventGraph"),
        "player": ref("/Game/Blueprints/Overworld/Dialogue/BP_PlayerConversationComponent.BP_PlayerConversationComponent:EventGraph"),
        "widget": ref("/Game/UI/Overworld/Dialogue/WBP_NPCDialogue.WBP_NPCDialogue:EventGraph"),
    }
    filters = {
        "npc": ["GetOwner", "GetComponentByClass", "CastToPaperFlipbookComponent", "SetFlipbook",
                "GetRelativeScale3D", "SetRelativeScale3D", "GetFacingIndex", "Array", "SetMouthMoving", "EventBeginPlay"],
        "player": ["GetAllActorsOfClass", "CastToBP_Trainer", "CastToBP_NPCDialogueComponent", "GetActorLocation",
                   "DotProduct", "Distance", "Normalize", "GetController", "IgnoreMoveInput", "StopMovementImmediately",
                   "CreateWidget", "FacePlayer", "ShowMessage", "EnhancedInputAction", "GetActiveNPC"],
        "widget": ["SetText", "SetBrush", "ForceLayoutPrepass", "GetDesiredSize", "WidthOverride", "HeightOverride",
                   "SetDesiredSizeInViewport", "SetAlignmentInViewport", "SetPositionInViewport",
                   "ProjectWorldLocationToWidgetPosition", "GetOwningPlayer", "Left", "RightChop", "Replace", "Append",
                   "ToText", "SetTextStyleSet", "WrapTextAt", "Floor", "EventTick"],
    }
    found = {}
    for scope, graph in graphs.items():
        found[scope] = {}
        for term in filters[scope]:
            found[scope][term] = invoke(BLUEPRINT_TOOLS, "find_node_types", {
                "graph": graph, "type_id_filter": term, "context_pins": []})
    return found

