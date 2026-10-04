"""Read the actual node kind for NPC state-transition calls."""


def run():
    result = {}
    for name in ("StartConversation", "EndConversation"):
        graph = ref("/Game/Blueprints/Overworld/Dialogue/BP_PlayerConversationComponent.BP_PlayerConversationComponent:" + name)
        nodes = invoke(BLUEPRINT_TOOLS, "find_nodes", {"graph": graph, "title": ""})
        infos = invoke(BLUEPRINT_TOOLS, "get_node_infos", {"nodes": nodes})
        result[name] = [n for n in infos if "SetConversationActive" in n["type_id"]]
    return result
