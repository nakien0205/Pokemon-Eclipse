"""Read live runtime component/member and stock-node contracts before wiring."""


def run():
    scopes = {
        "player": "/Game/Blueprints/Overworld/Dialogue/BP_PlayerConversationComponent.BP_PlayerConversationComponent",
        "worker": "/Game/Blueprints/Overworld/NPCs/BP_Worker_NPC.BP_Worker_NPC",
        "trainer": "/Game/Art/trainer/idle/BP_Trainer.BP_Trainer",
        "debug": "/Game/Blueprints/Overworld/Dialogue/BP_TextboxDebugComponent.BP_TextboxDebugComponent",
        "widget": "/Game/UI/Overworld/Dialogue/WBP_NPCDialogue.WBP_NPCDialogue",
    }
    found = {}
    terms = {
        "player": ["VectorLength", "Modulo", "Enumto", "GetCharacterMovement", "GetDebug", "AddMappingContext", "GetSubsystem", "AddtoViewport", "RemovefromParent"],
        "worker": ["NPCDialogue", "ClearTimerbyFunctionName", "GetNeutralFlipbook", "GetSleepyCloseFlipbook"],
        "trainer": ["PlayerConversation", "TextboxDebug", "Enumto", "EnhancedInput", "IA_", "GetFacingDirection"],
        "debug": ["CreateEvent", "BindEvent", "OnVariant", "OnClose", "InputMode", "MouseCursor", "GetPlayerController"],
        "widget": ["EventConstruct", "EventTick", "String|Len", "GetSubstring", "SizeBox|Set", "SizeBox|Clear"],
    }
    for label, path in scopes.items():
        graph = invoke(BLUEPRINT_TOOLS, "get_graph", {"blueprint": ref(path), "graph_name": "EventGraph"})
        found[label] = {term: invoke(BLUEPRINT_TOOLS, "find_node_types", {
            "graph": graph, "type_id_filter": term, "context_pins": []}) for term in terms[label]}
        found[label]["EventGraph"] = invoke(BLUEPRINT_TOOLS, "read_graph_dsl", {"graph": graph})
    return found
