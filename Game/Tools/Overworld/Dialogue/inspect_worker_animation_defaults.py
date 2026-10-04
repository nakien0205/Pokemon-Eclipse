"""Read actor/template animation overrides after Blueprint compilation."""


def run():
    prefix = "/Game/Blueprints/Overworld/NPCs/BP_Worker_NPC.BP_Worker_NPC_C:NPCDialogue_GEN_VARIABLE"
    worker = "/Game/Maps/Overworld/StartTown.StartTown:PersistentLevel.Worker_NPC_1"
    return {"template": invoke(OBJECT_TOOLS, "get_properties", {
        "instance": ref(prefix), "properties": ["messages", "neutralFlipbooks", "talkFlipbooks"]})}
