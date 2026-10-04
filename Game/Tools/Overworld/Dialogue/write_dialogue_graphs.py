"""Populate only the specified task-owned Graphs using supplied DSL data.

editor_rpc.py --data expects {"blueprint": "...", "graphs": {name: DSL}}.
Return compiler success and the saved Graph DSL for focused structural checks.
"""


def run():
    blueprint = ref(DATA["blueprint"])
    written = {}
    for name, code in DATA["graphs"].items():
        graph = invoke(BLUEPRINT_TOOLS, "get_graph", {"blueprint": blueprint, "graph_name": name})
        invoke(BLUEPRINT_TOOLS, "write_graph_dsl", {"graph": graph, "code": code})
        written[name] = invoke(BLUEPRINT_TOOLS, "read_graph_dsl", {"graph": graph})
    invoke(BLUEPRINT_TOOLS, "compile_blueprint", {"blueprint": blueprint, "warnings_as_errors": True})
    return {"blueprint": blueprint, "graphs": written}

