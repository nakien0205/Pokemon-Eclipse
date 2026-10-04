"""Read existing trainer input event node signatures without changing them."""


def run():
    graph = ref("/Game/Art/trainer/idle/BP_Trainer.BP_Trainer:EventGraph")
    nodes = invoke(BLUEPRINT_TOOLS, "find_nodes", {"graph": graph, "title": ""})
    infos = invoke(BLUEPRINT_TOOLS, "get_node_infos", {"nodes": nodes})
    return {"nodes": [item for item in infos if "EnhancedInput" in item["type_id"] or "GroundMovement" in item["type_id"]]}
