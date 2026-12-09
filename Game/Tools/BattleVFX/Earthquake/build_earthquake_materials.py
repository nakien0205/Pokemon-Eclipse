"""Import Earthquake's textures and build its materials (Unreal editor Python).

Every material reuses the project's toon move-VFX layout from M_FlameCloud:
the texture's R channel picks the outline/body/core colour, and G against
particle alpha drives the masked fade-away. Only the textures and palettes
differ, and all stay owner-editable (texture on the SubUV node, colours and
Brightness as parameters).

    M_Earthquake           T_Earthquake_Sheet, rock palette: rock chunks,
                           spikes, debris
    MI_EarthquakeDust      tan dust: puffs and clouds
    MI_EarthquakeImpact    bright ochre: shock ring and ground burst (the
                           impact is the brightest moment)
    MI_EarthquakeBackdrop  black: the backdrop card behind the user
    M_EarthquakeGround     T_Earthquake_Ground: the cracked-earth layer
    M_EarthquakeCrack      T_Earthquake_Crack: the crack racing to the target

Rerunning reimports the textures and resets these palettes; the assets keep
their identity, so Niagara systems stay bound.

Run headless with the editor closed (after generate_earthquake_textures.py):
    UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script=<this file>
"""
from pathlib import Path

import unreal

FOLDER = "/Game/VFX/Moves/Earthquake"
SOURCE_FOLDER = (Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
                 / "SourceAssets/Presentation/Battle/MoveVFX/Earthquake")
LAYOUT_SOURCE = "/Game/VFX/Moves/Flamethrower/M_FlameCloud"
TEXTURE_SETTINGS_SOURCE = "/Game/VFX/Moves/Flamethrower/T_FlameCloud_Sheet"
TEXTURE_PROPERTIES = ("filter", "srgb", "compression_settings", "mip_gen_settings", "lod_group",
                      "never_stream", "address_x", "address_y")

# Ground type palettes (linear colour): (outline, body, core), brightness.
MATERIALS = {
    "M_Earthquake": ("T_Earthquake_Sheet",
                     ((0.03, 0.015, 0.006), (0.23, 0.12, 0.05), (0.55, 0.36, 0.15)), 1.0),
    "M_EarthquakeGround": ("T_Earthquake_Ground",
                           ((0.02, 0.01, 0.005), (0.2, 0.11, 0.05), (0.36, 0.22, 0.1)), 1.0),
    "M_EarthquakeCrack": ("T_Earthquake_Crack",
                          ((0.008, 0.004, 0.002), (0.16, 0.08, 0.03), (0.6, 0.4, 0.16)), 1.0),
}
# Palette instances of M_Earthquake: (outline, body, core), brightness.
INSTANCES = {
    "MI_EarthquakeDust": (((0.12, 0.07, 0.035), (0.5, 0.36, 0.2), (0.8, 0.65, 0.42)), 1.0),
    "MI_EarthquakeImpact": (((0.25, 0.12, 0.03), (0.95, 0.62, 0.2), (1.0, 0.92, 0.6)), 1.5),
    "MI_EarthquakeBackdrop": (((0.0, 0.0, 0.0), (0.0, 0.0, 0.0), (0.0, 0.0, 0.0)), 1.0),
}
COLOR_PARAMETERS = ("OutlineColor", "BodyColor", "CoreColor")


def import_texture(name: str) -> unreal.Texture2D:
    task = unreal.AssetImportTask()
    task.filename = str(SOURCE_FOLDER / f"{name}.png")
    task.destination_path = FOLDER
    task.destination_name = name
    task.automated = True
    task.replace_existing = True
    task.save = False
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = unreal.load_asset(f"{FOLDER}/{name}")
    if not texture:
        raise RuntimeError(f"Import failed: {task.filename}")
    reference = unreal.load_asset(TEXTURE_SETTINGS_SOURCE)
    for prop in TEXTURE_PROPERTIES:
        texture.set_editor_property(prop, reference.get_editor_property(prop))
    return texture


def build_material(name, texture, palette, brightness) -> unreal.Material:
    """A copy of the toon layout with its own texture and palette; updated in place."""
    from editor_toolset.toolsets.material import MaterialTools  # editor-only module

    path = f"{FOLDER}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        material = unreal.load_asset(path)
    else:
        material = unreal.EditorAssetLibrary.duplicate_asset(LAYOUT_SOURCE, path)
    colors = dict(zip(COLOR_PARAMETERS, palette))
    for expression in MaterialTools.get_expressions(material):
        if isinstance(expression, unreal.MaterialExpressionParticleSubUV):
            expression.set_editor_property("texture", texture)
        elif isinstance(expression, unreal.MaterialExpressionVectorParameter):
            parameter = str(expression.get_editor_property("parameter_name"))
            if parameter in colors:
                expression.set_editor_property("default_value", unreal.LinearColor(*colors[parameter], 1.0))
        elif isinstance(expression, unreal.MaterialExpressionScalarParameter):
            if str(expression.get_editor_property("parameter_name")) == "Brightness":
                expression.set_editor_property("default_value", brightness)
    MaterialTools.recompile(material)
    return material


def build_instance(name, palette, brightness, parent) -> unreal.MaterialInstanceConstant:
    """A palette instance of M_Earthquake; updated in place when it exists."""
    path = f"{FOLDER}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        instance = unreal.load_asset(path)
    else:
        instance = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            name, FOLDER, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    library = unreal.MaterialEditingLibrary
    library.set_material_instance_parent(instance, parent)
    for parameter, rgb in zip(COLOR_PARAMETERS, palette):
        library.set_material_instance_vector_parameter_value(instance, parameter, unreal.LinearColor(*rgb, 1.0))
    library.set_material_instance_scalar_parameter_value(instance, "Brightness", brightness)
    library.update_material_instance(instance)
    return instance


def main() -> None:
    saved = []
    materials = {}
    for name, (texture_name, palette, brightness) in MATERIALS.items():
        texture = import_texture(texture_name)
        materials[name] = build_material(name, texture, palette, brightness)
        saved += [texture, materials[name]]
    for name, (palette, brightness) in INSTANCES.items():
        saved.append(build_instance(name, palette, brightness, materials["M_Earthquake"]))
    for asset in saved:
        assert unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False), asset.get_name()
    unreal.log_warning(f"Earthquake materials built: {', '.join(a.get_name() for a in saved)}")


main()
