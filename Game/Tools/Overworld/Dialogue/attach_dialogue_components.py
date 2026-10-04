"""Attach independent conversation/debug components to authorized actors."""


def run():
    assets = {
        "/Game/Blueprints/Overworld/NPCs/BP_Worker_NPC.BP_Worker_NPC": ["NPCDialogue"],
        "/Game/Art/trainer/idle/BP_Trainer.BP_Trainer": ["PlayerConversation", "TextboxDebug"],
    }
    classes = {"NPCDialogue": "BP_NPCDialogueComponent", "PlayerConversation": "BP_PlayerConversationComponent",
               "TextboxDebug": "BP_TextboxDebugComponent"}
    attached = {}
    for path, names in assets.items():
        blueprint = ref(path)
        variables = invoke(BLUEPRINT_TOOLS, "list_variables", {"blueprint": blueprint})
        attached[path] = {}
        for name in names:
            if name not in variables:
                attached[path][name] = invoke("editor_toolset.toolsets.actor.ActorTools", "add_component", {
                    "owner": blueprint, "component_type": ref("/Game/Blueprints/Overworld/Dialogue/" + classes[name] + "." + classes[name] + "_C"),
                    "name": name})
        invoke(BLUEPRINT_TOOLS, "compile_blueprint", {"blueprint": blueprint, "warnings_as_errors": True})
    return attached
