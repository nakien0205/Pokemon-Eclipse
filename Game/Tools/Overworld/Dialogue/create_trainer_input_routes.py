"""Declare the dialogue input forwarding functions; retain the existing Graph."""


def run():
    blueprint = ref("/Game/Art/trainer/idle/BP_Trainer.BP_Trainer")
    functions = {}
    for name in ("HandleNPCInteractInput", "HandleNPCAdvancePressed", "HandleNPCAdvanceReleased",
                 "HandleTextboxDebugToggle", "HandleTextboxDebugPrevious", "HandleTextboxDebugNext", "HandleTextboxDebugClose"):
        functions[name] = create_function(blueprint, name)
    invoke(BLUEPRINT_TOOLS, "compile_blueprint", {"blueprint": blueprint, "warnings_as_errors": True})
    graph = invoke(BLUEPRINT_TOOLS, "get_graph", {"blueprint": blueprint, "graph_name": "EventGraph"})
    return {"functions": functions, "input_nodes": invoke(BLUEPRINT_TOOLS, "find_node_types", {
        "graph": graph, "type_id_filter": "IA_NPC", "context_pins": []})}
