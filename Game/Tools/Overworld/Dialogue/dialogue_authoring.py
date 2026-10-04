"""Shared serial MCP authoring helpers for the bounded NPC dialogue assets.

Loaded by editor_rpc.py --library; does not author assets on import.
"""
import json


BLUEPRINT_TOOLS = "editor_toolset.toolsets.blueprint.BlueprintTools"
OBJECT_TOOLS = "editor_toolset.toolsets.object.ObjectTools"
ASSET_TOOLS = "editor_toolset.toolsets.asset.AssetTools"


def invoke(toolset, method, arguments):
    result = execute_tool(toolset + "." + method, json.dumps(arguments))
    if not isinstance(result, dict) or "returnValue" not in result:
        raise RuntimeError(f"{method}: {result}")
    return result["returnValue"]


def ref(path):
    return {"refPath": path}


def create_component(name):
    folder = "/Game/Blueprints/Overworld/Dialogue"
    path = folder + "/" + name
    if invoke(ASSET_TOOLS, "exists", {"path": path}):
        raise RuntimeError("Refusing to overwrite " + path)
    return invoke(BLUEPRINT_TOOLS, "create", {
        "folder_path": folder, "asset_name": name,
        "asset_type": ref("/Script/Engine.ActorComponent")})


def add_value(blueprint, name, type_name, category, editable=False, array=False):
    if name in invoke(BLUEPRINT_TOOLS, "list_variables", {"blueprint": blueprint}):
        return
    arguments = {"blueprint": blueprint, "name": name, "type_name": type_name}
    if array:
        arguments["container_type"] = "ARRAY"
    invoke(BLUEPRINT_TOOLS, "add_variable", arguments)
    invoke(BLUEPRINT_TOOLS, "set_variable_category", {
        "blueprint": blueprint, "variable_name": name, "category": category})
    invoke(BLUEPRINT_TOOLS, "set_variable_instance_editable", {
        "blueprint": blueprint, "variable_name": name, "instance_editable": editable})


def add_reference(blueprint, name, class_path, category, editable=False, array=False):
    if name in invoke(BLUEPRINT_TOOLS, "list_variables", {"blueprint": blueprint}):
        return
    arguments = {"blueprint": blueprint, "name": name, "object_class": ref(class_path)}
    if array:
        arguments["container_type"] = "ARRAY"
    invoke(BLUEPRINT_TOOLS, "add_object_variable", arguments)
    invoke(BLUEPRINT_TOOLS, "set_variable_category", {
        "blueprint": blueprint, "variable_name": name, "category": category})
    invoke(BLUEPRINT_TOOLS, "set_variable_instance_editable", {
        "blueprint": blueprint, "variable_name": name, "instance_editable": editable})


def create_function(blueprint, name, parameters=()):
    for graph in invoke(BLUEPRINT_TOOLS, "list_graphs", {"blueprint": blueprint}):
        if graph["refPath"].endswith(":" + name):
            return graph
    graph = invoke(BLUEPRINT_TOOLS, "add_function_graph", {
        "blueprint": blueprint, "graph_name": name})
    for param_name, param_type, input_param in parameters:
        invoke(BLUEPRINT_TOOLS, "add_function_param", {
            "graph": graph, "param_name": param_name,
            "param_type": param_type, "input_param": input_param})
    return graph


def add_struct(blueprint, name, struct_path, category, editable=False, array=False):
    if name in invoke(BLUEPRINT_TOOLS, "list_variables", {"blueprint": blueprint}):
        return
    arguments = {"blueprint": blueprint, "name": name, "struct_type": ref(struct_path)}
    if array:
        arguments["container_type"] = "ARRAY"
    invoke(BLUEPRINT_TOOLS, "add_struct_variable", arguments)
    invoke(BLUEPRINT_TOOLS, "set_variable_category", {
        "blueprint": blueprint, "variable_name": name, "category": category})
    invoke(BLUEPRINT_TOOLS, "set_variable_instance_editable", {
        "blueprint": blueprint, "variable_name": name, "instance_editable": editable})


def set_defaults(blueprint, values):
    invoke(BLUEPRINT_TOOLS, "compile_blueprint", {
        "blueprint": blueprint, "warnings_as_errors": True})
    invoke(OBJECT_TOOLS, "list_properties", {"instance": blueprint})
    invoke(OBJECT_TOOLS, "set_properties", {"instance": blueprint, "values": json.dumps(values)})
