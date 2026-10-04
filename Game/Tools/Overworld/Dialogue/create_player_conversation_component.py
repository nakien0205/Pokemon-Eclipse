"""Create player conversation sequencing/input state, once."""


def run():
    blueprint = create_component("BP_PlayerConversationComponent")
    for name, kind, category, editable in [
        ("InteractionRange", "float", "Interaction", True),
        ("FacingDotThreshold", "float", "Interaction", True),
        ("HoldInitialDelaySeconds", "float", "Advance Input", True),
        ("HoldRepeatSeconds", "float", "Advance Input", True),
        ("MessageIndex", "int", "Conversation State", False),
        ("ConversationActive", "bool", "Conversation State", False),
        ("MovementLockApplied", "bool", "Conversation State", False),
        ("AdvanceHeld", "bool", "Advance Input State", False),
        ("HeldElapsedSeconds", "float", "Advance Input State", False),
        ("NextRepeatSeconds", "float", "Advance Input State", False),
        ("NearestTargetDistance", "float", "Selection State", False),
        ("PlayerFacingIndex", "int", "Selection State", False),
    ]:
        add_value(blueprint, name, kind, category, editable)
    for name, cls in [
        ("ActiveNPC", "/Game/Blueprints/Overworld/Dialogue/BP_NPCDialogueComponent.BP_NPCDialogueComponent_C"),
        ("CandidateNPC", "/Game/Blueprints/Overworld/Dialogue/BP_NPCDialogueComponent.BP_NPCDialogueComponent_C"),
        ("DialogueWidget", "/Game/UI/Overworld/Dialogue/WBP_NPCDialogue.WBP_NPCDialogue_C"),
        ("ConversationController", "/Script/Engine.PlayerController"),
    ]:
        add_reference(blueprint, name, cls, "Conversation State")
    functions = {}
    for name in ("Interact", "FindFacingNPC", "StartConversation", "ShowCurrentMessage",
                 "AdvanceMessage", "AdvancePressed", "AdvanceReleased", "EndConversation",
                 "UpdateConversation", "InitializeConversationInput"):
        params = (("DeltaSeconds", "float", True),) if name == "UpdateConversation" else ()
        functions[name] = create_function(blueprint, name, params)
    set_defaults(blueprint, {"InteractionRange": 240.0, "FacingDotThreshold": 0.5,
        "HoldInitialDelaySeconds": 0.4, "HoldRepeatSeconds": 0.15,
        "ConversationActive": False, "MovementLockApplied": False, "AdvanceHeld": False})
    return {"blueprint": blueprint, "functions": functions}

