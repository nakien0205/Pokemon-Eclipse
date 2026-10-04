"""Declare the carousel's Blueprint state, functions, and event dispatchers.

The Graph bodies are authored separately. This script touches only the new
WBP_TextboxDebugMenu and is safe to resume after partial creation.
"""

import json


BLUEPRINT = {"refPath": "/Game/UI/Overworld/Debug/WBP_TextboxDebugMenu.WBP_TextboxDebugMenu"}
TOOLSET = "editor_toolset.toolsets.blueprint.BlueprintTools."


def call(method, arguments):
    result = execute_tool(TOOLSET + method, json.dumps(arguments))
    if not isinstance(result, dict) or "returnValue" not in result:
        raise RuntimeError(f"BlueprintTools.{method} failed: {result}")
    return result["returnValue"]


def named(items):
    names = set()
    for item in items:
        if isinstance(item, str):
            names.add(item)
        elif isinstance(item, dict):
            name = ""
            for key in ("name", "Name", "variableName"):
                if key in item:
                    name = item[key]
                    break
            if name:
                names.add(name)
            elif item.get("refPath"):
                names.add(item["refPath"].rsplit(".", 1)[-1])
    return names


def add_variable(name, kind, category, editable=False):
    existing = named(call("list_variables", {"blueprint": BLUEPRINT}))
    if name not in existing:
        if kind == "texture_array":
            call("add_object_variable", {
                "blueprint": BLUEPRINT, "name": name,
                "object_class": {"refPath": "/Script/Engine.Texture2D"},
                "container_type": "ARRAY",
            })
        else:
            call("add_variable", {"blueprint": BLUEPRINT, "name": name,
                                  "type_name": kind})
    call("set_variable_category", {"blueprint": BLUEPRINT,
                                  "variable_name": name, "category": category})
    call("set_variable_instance_editable", {
        "blueprint": BLUEPRINT, "variable_name": name,
        "instance_editable": editable,
    })


def function(name):
    existing = named(call("list_functions", {"blueprint": BLUEPRINT}))
    if name not in existing:
        return call("add_function_graph", {"blueprint": BLUEPRINT,
                                           "graph_name": name})
    return call("get_graph", {"blueprint": BLUEPRINT,
                              "graph_name": name})


def run():
    add_variable("TextboxTextures", "texture_array", "Carousel Input", True)
    add_variable("AppliedVariantIndex", "int", "Carousel Input", True)
    add_variable("PreviewIndex", "int", "Carousel State", False)
    functions = {}
    for name in ("ConfigureCarousel", "RefreshPreviews", "SelectPrevious",
                 "SelectNext", "ApplyPreview", "RequestClose"):
        functions[name] = function(name)
    call("add_object_function_param", {
        "graph": functions["ConfigureCarousel"], "param_name": "Textures",
        "object_class": {"refPath": "/Script/Engine.Texture2D"},
        "input_param": True, "container_type": "ARRAY",
    })
    call("add_function_param", {
        "graph": functions["ConfigureCarousel"],
        "param_name": "AppliedIndex", "param_type": "int", "input_param": True,
    })
    dispatchers = named(call("list_event_dispatchers", {"blueprint": BLUEPRINT}))
    if "OnVariantApplied" not in dispatchers:
        applied = call("add_event_dispatcher", {
            "blueprint": BLUEPRINT, "name": "OnVariantApplied",
        })
        call("add_function_param", {"graph": applied, "param_name": "VariantIndex",
                                    "param_type": "int", "input_param": True})
    if "OnCloseRequested" not in dispatchers:
        call("add_event_dispatcher", {
            "blueprint": BLUEPRINT, "name": "OnCloseRequested",
        })
    call("compile_blueprint", {"blueprint": BLUEPRINT,
                               "warnings_as_errors": True})
    return {"functions": functions,
            "variables": call("list_variables", {"blueprint": BLUEPRINT}),
            "dispatchers": call("list_event_dispatchers", {"blueprint": BLUEPRINT})}
