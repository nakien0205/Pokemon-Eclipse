"""Author editable body/tail UV materials without modifying source PNGs."""
import json
from pathlib import Path
import unreal


ROOT = "/Game/UI/Overworld/Dialogue/Materials"
MATERIAL_PATH = ROOT + "/M_TextboxRegion"
REGIONS = [(724, 715, 828, 696), (696, 724, 849, 667), (726, 747, 854, 697)]


def run():
    assets = unreal.AssetToolsHelpers.get_asset_tools()
    material = unreal.load_asset(MATERIAL_PATH) if unreal.EditorAssetLibrary.does_asset_exist(MATERIAL_PATH) else None
    if material is None:
        material = assets.create_asset("M_TextboxRegion", ROOT, unreal.Material, unreal.MaterialFactoryNew())
    else:
        unreal.MaterialEditingLibrary.delete_all_material_expressions(material)
    material.set_editor_property("material_domain", unreal.MaterialDomain.MD_UI)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    edit = unreal.MaterialEditingLibrary

    def expression(cls, x, y):
        return edit.create_material_expression(material, cls, x, y)

    texture = expression(unreal.MaterialExpressionTextureObjectParameter, -700, -300)
    texture.set_editor_property("parameter_name", "TextboxTexture")
    texture.set_editor_property("texture", unreal.load_asset("/Game/UI/Overworld/Dialogue/Textures/T_Textbox_1"))
    uv = expression(unreal.MaterialExpressionTextureCoordinate, -700, 0)
    offset = expression(unreal.MaterialExpressionVectorParameter, -700, 200)
    offset.set_editor_property("parameter_name", "UVOffset")
    offset.set_editor_property("default_value", unreal.LinearColor(87 / 1672, 162 / 941, 0, 0))
    scale = expression(unreal.MaterialExpressionVectorParameter, -700, 400)
    scale.set_editor_property("parameter_name", "UVScale")
    scale.set_editor_property("default_value", unreal.LinearColor(1499 / 1672, 562 / 941, 0, 0))
    scale_mask = expression(unreal.MaterialExpressionComponentMask, -500, 400)
    offset_mask = expression(unreal.MaterialExpressionComponentMask, -500, 200)
    for vector, mask in ((scale, scale_mask), (offset, offset_mask)):
        mask.set_editor_property("r", True)
        mask.set_editor_property("g", True)
        mask.set_editor_property("b", False)
        mask.set_editor_property("a", False)
        if not edit.connect_material_expressions(vector, "", mask, "None"):
            raise RuntimeError("UV mask connection failed")
    multiply = expression(unreal.MaterialExpressionMultiply, -400, 0)
    add = expression(unreal.MaterialExpressionAdd, -200, 0)
    sample = expression(unreal.MaterialExpressionTextureSample, 0, 0)
    for source, output, target, pin in [(uv, "", multiply, "A"), (scale_mask, "", multiply, "B"),
                                      (multiply, "", add, "A"), (offset_mask, "", add, "B"),
                                      (texture, "", sample, "Tex")]:
        if not edit.connect_material_expressions(source, output, target, pin):
            raise RuntimeError(f"Material connection failed: {output} -> {pin}")
    # Keep the body's bottom border continuous. Its original tail opening must
    # not stretch with the middle slice; the complete original neck/tail is
    # composited over it at the same uniform scale as the frame's border.
    bounds = expression(unreal.MaterialExpressionVectorParameter, -200, 450)
    bounds.set_editor_property("parameter_name", "TailRootBounds")
    repair = expression(unreal.MaterialExpressionScalarParameter, -200, 650)
    repair.set_editor_property("parameter_name", "RepairBodyTailRoot")
    clean_column = expression(unreal.MaterialExpressionScalarParameter, -200, 800)
    clean_column.set_editor_property("parameter_name", "CleanBorderColumnU")
    clean_column.set_editor_property("default_value", 650 / 1672)
    constants = []
    for value in (0, 1):
        node = expression(unreal.MaterialExpressionConstant, 0, 600 + value * 100)
        node.set_editor_property("r", value)
        constants.append(node)

    def mask(source, channel):
        node = expression(unreal.MaterialExpressionComponentMask, 0, 0)
        for letter in "rgba":
            node.set_editor_property(letter, letter == channel)
        assert edit.connect_material_expressions(source, "", node, "None")
        return node

    def compare(a, b, above):
        node = expression(unreal.MaterialExpressionIf, 0, 0)
        for source, target in ((a, "A"), (b, "B"),
                               (constants[int(above)], "A > B"),
                               (constants[1], "A == B"),
                               (constants[int(not above)], "A < B")):
            if not edit.connect_material_expressions(source, "", node, target):
                raise RuntimeError("Missing material If input: " + target)
        return node

    source_x, source_y = mask(add, "r"), mask(add, "g")
    tests = [compare(source_x, mask(bounds, "r"), True),
             compare(source_x, mask(bounds, "g"), False),
             compare(source_y, mask(bounds, "b"), True), repair]
    region_mask = tests[0]
    for term in tests[1:]:
        product = expression(unreal.MaterialExpressionMultiply, 0, 0)
        assert edit.connect_material_expressions(region_mask, "", product, "A")
        assert edit.connect_material_expressions(term, "", product, "B")
        region_mask = product
    repaired_x = expression(unreal.MaterialExpressionLinearInterpolate, 0, 0)
    for source, target in ((source_x, "A"), (clean_column, "B"), (region_mask, "Alpha")):
        assert edit.connect_material_expressions(source, "", repaired_x, target)
    repaired_uv = expression(unreal.MaterialExpressionAppendVector, 0, 0)
    assert edit.connect_material_expressions(repaired_x, "", repaired_uv, "A")
    assert edit.connect_material_expressions(source_y, "", repaired_uv, "B")
    assert edit.connect_material_expressions(repaired_uv, "", sample, "UVs")
    edit.connect_material_property(sample, "RGB", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    edit.connect_material_property(sample, "A", unreal.MaterialProperty.MP_OPACITY)
    edit.layout_material_expressions(material)
    edit.recompile_material(material)
    created = [material]
    regions = []
    for index, (baseline, tail_left, tail_right, root_top) in enumerate(REGIONS, 1):
        for kind, bounds in (("Body", (87, 162, 1586, baseline)),
                             ("Tail", (tail_left, root_top, tail_right, 808))):
            name = f"MI_Textbox_{index}_{kind}"
            instance = unreal.load_asset(ROOT + "/" + name)
            if instance is None:
                instance = assets.create_asset(name, ROOT, unreal.MaterialInstanceConstant,
                                               unreal.MaterialInstanceConstantFactoryNew())
            edit.set_material_instance_parent(instance, material)
            edit.set_material_instance_texture_parameter_value(instance, "TextboxTexture",
                unreal.load_asset(f"/Game/UI/Overworld/Dialogue/Textures/T_Textbox_{index}"))
            left, top, right, bottom = bounds
            edit.set_material_instance_vector_parameter_value(instance, "UVOffset",
                unreal.LinearColor(left / 1672, top / 941, 0, 0))
            edit.set_material_instance_vector_parameter_value(instance, "UVScale",
                unreal.LinearColor((right - left) / 1672, (bottom - top) / 941, 0, 0))
            edit.set_material_instance_vector_parameter_value(instance, "TailRootBounds",
                unreal.LinearColor(tail_left / 1672, tail_right / 1672, root_top / 941, 0))
            edit.set_material_instance_scalar_parameter_value(instance, "RepairBodyTailRoot", float(kind == "Body"))
            edit.update_material_instance(instance)
            created.append(instance)
            regions.append({"variant": index, "kind": kind, "bounds": bounds, "material": instance.get_path_name()})
    for asset in created:
        if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
            raise RuntimeError("Saving failed: " + asset.get_path_name())
    report = Path(unreal.Paths.project_dir()) / "../production/evidence/worker-dialogue-20261003/textbox-regions.json"
    report.write_text(json.dumps({"regions": regions, "source_images_unchanged": True}, indent=2))


run()
