"""Import the Vine Whip sheet and build its materials (Unreal editor Python).

M_VineWhip reuses the project's toon move-VFX material layout from M_FlameCloud:
the sheet's R channel picks the outline/body/core colour, G against particle
alpha drives the masked fade-away. Only the sheet and the palettes differ, and
all stay owner-editable (texture on the SubUV node, colours as parameters).

    M_VineWhip        the vines (owner-picked dimmer forest green)
    MI_VineWhipEarth  the ground crack, holes, and dirt clods
    MI_VineWhipFlash  the impact splash, shards, and shock ring (kept bright:
                      the impact is the brightest moment)

Run headless with the editor closed:
    UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script=<this file>
or in the full editor (Tools > Execute Python Script).
"""
from pathlib import Path

import unreal

FOLDER = "/Game/VFX/Moves/VineWhip"
TEXTURE_NAME = "T_VineWhip_Sheet"
MATERIAL_PATH = f"{FOLDER}/M_VineWhip"
LAYOUT_SOURCE = "/Game/VFX/Moves/Flamethrower/M_FlameCloud"
SOURCE_PNG = (Path(unreal.Paths.project_dir()) / "SourceAssets/Presentation/Battle/MoveVFX/VineWhip"
              / f"{TEXTURE_NAME}.png")
TEXTURE_SETTINGS_SOURCE = "/Game/VFX/Moves/Flamethrower/T_FlameCloud_Sheet"
TEXTURE_PROPERTIES = ("filter", "srgb", "compression_settings", "mip_gen_settings", "lod_group",
                      "never_stream", "address_x", "address_y")

# Vine palette: the owner chose the dimmer forest green over the bright lime.
PALETTE = {
    "OutlineColor": unreal.LinearColor(0.004, 0.03, 0.006, 1.0),
    "BodyColor": unreal.LinearColor(0.04, 0.22, 0.02, 1.0),
    "CoreColor": unreal.LinearColor(0.24, 0.5, 0.07, 1.0),
}
BRIGHTNESS = 1.0

# Instance palettes: (outline, body, core), brightness.
INSTANCES = {
    "MI_VineWhipEarth": (((0.012, 0.006, 0.003), (0.16, 0.075, 0.03), (0.42, 0.25, 0.1)), 1.0),
    "MI_VineWhipFlash": (((0.02, 0.16, 0.01), (0.9, 1.0, 0.4), (1.0, 1.0, 0.92)), 1.6),
}


def import_texture() -> unreal.Texture2D:
    task = unreal.AssetImportTask()
    task.filename = str(SOURCE_PNG)
    task.destination_path = FOLDER
    task.destination_name = TEXTURE_NAME
    task.automated = True
    task.replace_existing = True
    task.save = False
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = unreal.load_asset(f"{FOLDER}/{TEXTURE_NAME}")
    if not texture:
        raise RuntimeError(f"Import failed: {SOURCE_PNG}")
    reference = unreal.load_asset(TEXTURE_SETTINGS_SOURCE)
    for prop in TEXTURE_PROPERTIES:
        texture.set_editor_property(prop, reference.get_editor_property(prop))
    return texture


def build_material(texture: unreal.Texture2D) -> unreal.Material:
    # Update in place when it exists: the Niagara systems reference it.
    if unreal.EditorAssetLibrary.does_asset_exist(MATERIAL_PATH):
        material = unreal.load_asset(MATERIAL_PATH)
    else:
        material = unreal.EditorAssetLibrary.duplicate_asset(LAYOUT_SOURCE, MATERIAL_PATH)
    library = unreal.MaterialEditingLibrary
    from editor_toolset.toolsets.material import MaterialTools  # editor-only module

    for expression in MaterialTools.get_expressions(material):
        if isinstance(expression, unreal.MaterialExpressionParticleSubUV):
            expression.set_editor_property("texture", texture)
        elif isinstance(expression, unreal.MaterialExpressionVectorParameter):
            name = str(expression.get_editor_property("parameter_name"))
            if name in PALETTE:
                expression.set_editor_property("default_value", PALETTE[name])
        elif isinstance(expression, unreal.MaterialExpressionScalarParameter):
            if str(expression.get_editor_property("parameter_name")) == "Brightness":
                expression.set_editor_property("default_value", BRIGHTNESS)
    library.recompile_material(material)
    return material


def build_instance(name, palette, brightness, parent):
    """A palette instance of M_VineWhip; updated in place when it exists."""
    path = f"{FOLDER}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        instance = unreal.load_asset(path)
    else:
        instance = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            name, FOLDER, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    library = unreal.MaterialEditingLibrary
    library.set_material_instance_parent(instance, parent)
    for parameter, rgb in zip(("OutlineColor", "BodyColor", "CoreColor"), palette):
        library.set_material_instance_vector_parameter_value(
            instance, parameter, unreal.LinearColor(*rgb, 1.0))
    library.set_material_instance_scalar_parameter_value(instance, "Brightness", brightness)
    library.update_material_instance(instance)
    return instance


def main() -> None:
    texture = import_texture()
    material = build_material(texture)
    instances = [build_instance(name, palette, brightness, material)
                 for name, (palette, brightness) in INSTANCES.items()]
    for asset in [texture, material] + instances:
        unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False)
    unreal.log_warning(f"VineWhip material built: {material.get_path_name()}")


main()
