"""Import the Ice Beam sheet and build M_IceBeam (Unreal editor Python).

M_IceBeam reuses the project's toon move-VFX material layout from M_FlameCloud:
the sheet's R channel picks the outline/body/core colour, G against particle
alpha drives the masked fade-away. Only the sheet and the palette differ, and
both stay owner-editable (texture on the SubUV node, colours as parameters).

Run headless with the editor closed:
    UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script=<this file>
"""
from pathlib import Path

import unreal

FOLDER = "/Game/VFX/Moves/IceBeam"
TEXTURE_NAME = "T_IceBeam_Sheet"
MATERIAL_PATH = f"{FOLDER}/M_IceBeam"
LAYOUT_SOURCE = "/Game/VFX/Moves/Flamethrower/M_FlameCloud"
SOURCE_PNG = (Path(unreal.Paths.project_dir()) / "SourceAssets/Presentation/Battle/MoveVFX/IceBeam"
              / f"{TEXTURE_NAME}.png")
TEXTURE_SETTINGS_SOURCE = "/Game/VFX/Moves/Flamethrower/T_FlameCloud_Sheet"
TEXTURE_PROPERTIES = ("filter", "srgb", "compression_settings", "mip_gen_settings", "lod_group",
                      "never_stream", "address_x", "address_y")

PALETTE = {
    "OutlineColor": unreal.LinearColor(0.015, 0.06, 0.32, 1.0),
    "BodyColor": unreal.LinearColor(0.16, 0.62, 1.0, 1.0),
    "CoreColor": unreal.LinearColor(0.86, 0.97, 1.0, 1.0),
}
BRIGHTNESS = 1.4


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


def main() -> None:
    texture = import_texture()
    material = build_material(texture)
    for asset in (texture, material):
        unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False)
    unreal.log(f"IceBeam material built: {material.get_path_name()}")


main()
