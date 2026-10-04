"""Declare only the remaining settled runtime Graph inputs/state."""


def run():
    player = ref("/Game/Blueprints/Overworld/Dialogue/BP_PlayerConversationComponent.BP_PlayerConversationComponent")
    add_value(player, "FacingVector", "Vector", "Selection State")
    add_reference(player, "TextboxDebug", "/Game/Blueprints/Overworld/Dialogue/BP_TextboxDebugComponent.BP_TextboxDebugComponent_C", "Conversation State")
    for name in ("ReadPlayerFacing", "UpdateMovementGate", "FinishConversation", "ReleaseConversationInput"):
        create_function(player, name)
    create_function(player, "ApplyTextboxVariant", (("Index", "int", True),))
    worker = ref("/Game/Blueprints/Overworld/NPCs/BP_Worker_NPC.BP_Worker_NPC")
    add_value(worker, "ConversationWasActive", "bool", "Idle State")
    for name in ("SleepyCloseByFacing", "YawnByFacing"):
        add_reference(worker, name, "/Script/Paper2D.PaperFlipbook", "Idle Animation", True, True)
    create_function(worker, "SelectFacingIdle")
    create_function(worker, "UpdateConversationIdle")
    debug = ref("/Game/Blueprints/Overworld/Dialogue/BP_TextboxDebugComponent.BP_TextboxDebugComponent")
    add_reference(debug, "PlayerConversation", "/Game/Blueprints/Overworld/Dialogue/BP_PlayerConversationComponent.BP_PlayerConversationComponent_C", "Menu State")
    for name in ("SelectPrevious", "SelectNext", "ApplyPreview", "InitializeDebugController"):
        create_function(debug, name)
    for blueprint in (player, worker, debug):
        invoke(BLUEPRINT_TOOLS, "compile_blueprint", {"blueprint": blueprint, "warnings_as_errors": True})
    return {"extended": [player, worker, debug]}
