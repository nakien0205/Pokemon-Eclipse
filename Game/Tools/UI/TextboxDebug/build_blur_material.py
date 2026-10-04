"""Author the two carousel side previews' editable UI blur material.

Run through editor_rpc.py --script after creating the empty material through
MaterialTools.create_material and importing the final T_Textbox_1 texture.
"""

import json


FOLDER = "/Game/UI/Overworld/Debug"
NAME = "M_TextboxPreviewBlur"
MATERIAL = {"refPath": FOLDER + "/" + NAME + "." + NAME}
TEXTURE = "/Game/UI/Overworld/Dialogue/Textures/T_Textbox_1.T_Textbox_1"


def call(name, arguments):
    result = execute_tool(name, json.dumps(arguments))
    if not isinstance(result, dict) or "returnValue" not in result:
        raise RuntimeError(f"{name} failed: {result}")
    return result["returnValue"]


def properties(instance, values):
    names = json.loads(call("editor_toolset.toolsets.object.ObjectTools.list_properties", {
        "instance": instance,
    }))
    missing = set(values) - {name for name in names}
    if missing:
        raise RuntimeError(f"Unknown material property {sorted(missing)} on {instance}")
    call("editor_toolset.toolsets.object.ObjectTools.set_properties", {
        "instance": instance, "values": json.dumps(values),
    })


def expression(material, kind, label, values=None):
    instance = call("editor_toolset.toolsets.material.MaterialTools.add_expression", {
        "material_or_function": material,
        "expression_class": {"refPath": "/Script/Engine.MaterialExpression" + kind},
    })
    properties(instance, {"desc": label, **(values or {})})
    return instance


def link(source, target, pin, output=""):
    call("editor_toolset.toolsets.material.MaterialTools.connect_expressions", {
        "from_expression": source, "from_output_name": output,
        "to_expression": target, "to_input_name": pin,
    })


def combine(material, kind, left, right, label):
    result = expression(material, kind, label)
    link(left, result, "A")
    link(right, result, "B")
    return result


def output(expression_ref, output_name, material_property):
    call("editor_toolset.toolsets.material.MaterialTools.connect_to_output", {
        "expression": expression_ref, "output_name": output_name,
        "material_property": material_property,
    })


def run():
    # The imported PNG is the authoring preview. Runtime changes the material
    # parameter, so every number of textbox variants uses this same material.
    material = MATERIAL
    # Rebuilding this task-owned, newly created material is safe after a
    # partial tool failure. Do not run this against any other material.
    for old in call("editor_toolset.toolsets.material.MaterialTools.get_expressions", {
        "material_or_function": material,
    }):
        call("editor_toolset.toolsets.material.MaterialTools.delete_expression", {
            "material_or_function": material, "expression": old,
        })
    properties(material, {
        "materialDomain": "MD_UI",
        "blendMode": "BLEND_Translucent",
        "twoSided": True,
    })
    texture = expression(material, "TextureObjectParameter", "Current side preview", {
        "parameterName": "PreviewTexture", "texture": {"refPath": TEXTURE},
        "group": "Preview",
    })
    uv = expression(material, "TextureCoordinate", "Image UV")
    radius = expression(material, "ScalarParameter", "Blur radius in UV units", {
        "parameterName": "BlurRadiusUV", "defaultValue": 0.008,
        "group": "Preview",
    })
    offsets = [(0, 0), (-1, 0), (1, 0), (0, -1), (0, 1),
               (-1, -1), (-1, 1), (1, -1), (1, 1)]
    samples = []
    for x, y in offsets:
        sample = expression(material, "TextureSample", f"Blur sample {x:+d},{y:+d}")
        link(texture, sample, "Tex")
        if x or y:
            offset = expression(material, "Constant2Vector", f"Sample offset {x:+d},{y:+d}", {
                "r": x, "g": y,
            })
            scaled = combine(material, "Multiply", offset, radius, "Editable blur radius")
            coordinate = combine(material, "Add", uv, scaled, "Offset UV")
            link(coordinate, sample, "UVs")
        else:
            link(uv, sample, "UVs")
        samples.append(sample)

    # Stock material nodes average the same nine samples for color and alpha.
    # This preserves each PNG's transparent exterior after the blur.
    for channel, material_property in (("RGB", "MP_EmissiveColor"),
                                       ("A", "MP_Opacity")):
        total = samples[0]
        total_output = channel
        for sample in samples[1:]:
            summation = expression(material, "Add", f"Sum {channel}")
            link(total, summation, "A", total_output)
            link(sample, summation, "B", channel)
            total, total_output = summation, ""
        divisor = expression(material, "Constant", "Nine samples", {"r": 1.0 / 9.0})
        average = combine(material, "Multiply", total, divisor, f"Average {channel}")
        output(average, "", material_property)

    call("editor_toolset.toolsets.material.MaterialTools.layout_expressions", {
        "material_or_function": material,
    })
    call("editor_toolset.toolsets.material.MaterialTools.recompile", {
        "material_or_function": material,
    })
    return {"material": material, "texture_parameter": "PreviewTexture",
            "radius_parameter": "BlurRadiusUV", "samples": len(samples)}
