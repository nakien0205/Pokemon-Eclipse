"""Create the shared NPC dialogue state/animation authoring surface, once."""


def run():
    blueprint = create_component("BP_NPCDialogueComponent")
    add_value(blueprint, "Messages", "string", "Dialogue", True, True)
    add_value(blueprint, "FacingIndex", "int", "Facing", True)
    add_value(blueprint, "ConversationActive", "bool", "Conversation State")
    add_value(blueprint, "MouthMoving", "bool", "Conversation State")
    add_value(blueprint, "AuthoredSpriteScale", "Vector", "Animation State")
    for name in ("NeutralFlipbooks", "TalkFlipbooks"):
        add_reference(blueprint, name, "/Script/Paper2D.PaperFlipbook", "Facing Animation", True, True)
    add_reference(blueprint, "DialogueSprite", "/Script/Paper2D.PaperFlipbookComponent", "Animation State")
    functions = {}
    for name, params in [
        ("InitializeDialogueSprite", ()),
        ("SetConversationActive", (("Active", "bool", True),)),
        ("SetMouthMoving", (("Moving", "bool", True),)),
        ("FacePlayer", (("PlayerFacingIndex", "int", True),)),
        ("ApplyDialoguePose", ()),
    ]:
        functions[name] = create_function(blueprint, name, params)
    set_defaults(blueprint, {"FacingIndex": 0, "ConversationActive": False, "MouthMoving": False})
    return {"blueprint": blueprint, "functions": functions}

