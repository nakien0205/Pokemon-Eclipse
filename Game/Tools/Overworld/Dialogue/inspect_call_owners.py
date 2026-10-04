"""Read ambiguous member-call ownership and menu delegate signatures."""


def run():
    scopes = {
        "trainer": "/Game/Art/trainer/idle/BP_Trainer.BP_Trainer:HandleNPCInteractInput",
        "menu_bindings": "/Game/Blueprints/Overworld/Dialogue/BP_TextboxDebugComponent.BP_TextboxDebugComponent:OpenMenu",
    }
    result = {}
    for label, path in scopes.items():
        nodes = invoke(BLUEPRINT_TOOLS, "find_nodes", {"graph": ref(path), "title": ""})
        infos = invoke(BLUEPRINT_TOOLS, "get_node_infos", {"nodes": nodes})
        result[label] = [{"info": item, "properties": invoke(OBJECT_TOOLS, "list_properties", {"instance": item["node"]})}
                         for item in infos if "ApplyPreview" in item["type_id"] or "CreateEvent" in item["type_id"]]
    return result
