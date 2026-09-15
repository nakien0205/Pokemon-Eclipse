"""Import only the Medicine icon assets authored for the current Battle Bag.

Set ``SOLARUS_POKESPRITE_ITEMS_OUTLINE`` to the local ``items-outline``
directory before running this script in Unreal Editor or UnrealEditor-Cmd.
Only the three currently supported Medicine items are imported.
"""

from __future__ import annotations

import os
from pathlib import Path

import unreal


SOURCE_ROOT_ENV = "SOLARUS_POKESPRITE_ITEMS_OUTLINE"
DESTINATION = "/Game/UI/Bag/ItemIcons/Medicine"
AUTHORED_ICONS = {
    "T_HyperPotion": Path("medicine/hyper-potion.png"),
    "T_FullHeal": Path("medicine/full-heal.png"),
    "T_Revive": Path("medicine/revive.png"),
}


def apply_pixel_ui_settings(texture: unreal.Texture2D) -> None:
    """Apply the existing project convention for unfiltered pixel icons."""
    texture.modify()
    texture.set_editor_property(
        "lod_group", unreal.TextureGroup.TEXTUREGROUP_PIXELS2D
    )
    texture.set_editor_property(
        "compression_settings",
        unreal.TextureCompressionSettings.TC_EDITOR_ICON,
    )
    texture.set_editor_property(
        "mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS
    )
    texture.set_editor_property("filter", unreal.TextureFilter.TF_NEAREST)
    try:
        texture.post_edit_change()
    except AttributeError:
        pass
    if not unreal.EditorAssetLibrary.save_loaded_asset(
        texture, only_if_is_dirty=False
    ):
        raise RuntimeError(f"Could not save texture {texture.get_path_name()}")


def import_authored_icons() -> list[str]:
    source_root_value = os.environ.get(SOURCE_ROOT_ENV, "").strip()
    if not source_root_value:
        raise RuntimeError(
            f"Set {SOURCE_ROOT_ENV} to the local items-outline directory."
        )
    source_root = Path(source_root_value).resolve()
    if not source_root.is_dir():
        raise RuntimeError(f"Item icon source directory does not exist: {source_root}")

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    imported_or_updated: list[str] = []
    for asset_name, relative_source in AUTHORED_ICONS.items():
        source_file = source_root / relative_source
        if not source_file.is_file():
            raise RuntimeError(f"Authored item icon is missing: {source_file}")

        asset_path = f"{DESTINATION}/{asset_name}"
        if not unreal.EditorAssetLibrary.does_asset_exist(asset_path):
            task = unreal.AssetImportTask()
            task.set_editor_property("filename", str(source_file))
            task.set_editor_property("destination_path", DESTINATION)
            task.set_editor_property("destination_name", asset_name)
            task.set_editor_property("automated", True)
            task.set_editor_property("replace_existing", False)
            task.set_editor_property("save", True)
            asset_tools.import_asset_tasks([task])

        texture = unreal.EditorAssetLibrary.load_asset(asset_path)
        if not isinstance(texture, unreal.Texture2D):
            raise RuntimeError(f"Import did not produce a Texture2D: {asset_path}")
        apply_pixel_ui_settings(texture)
        imported_or_updated.append(asset_path)

    unreal.log(
        "[BattleBagMedicineIcons] Prepared "
        f"{len(imported_or_updated)} authored Medicine icon(s)."
    )
    return imported_or_updated


if __name__ == "__main__":
    import_authored_icons()
