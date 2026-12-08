"""Editor Python: re-read an already imported character sheet from disk.

Run inside Unreal Editor, outside PIE, from the console command box:
    py "<this file>" "<out/NAME_sheet.json>" "<result.json>"

The MCP texture tool can import a new sheet but refuses to replace one that
exists, so a redraw needs this. It replaces the pixels of
Textures/T_<NAME>_Overworld from <NAME>_sheet.png beside the manifest, restores
the pixel-art texture settings, saves, exports the texture next to the result
file for comparison, and writes what happened to <result.json>.
Sprites and flipbooks are untouched; they keep pointing at the same texture.
"""
import json
from pathlib import Path
import sys

import unreal


def reimport(manifest_path, result_path):
    manifest_path, result_path = Path(manifest_path), Path(result_path)
    result = {"ok": False}
    try:
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        name = manifest["name"]
        folder = manifest["unreal"]["root"] + "/Textures"
        asset_name = f"T_{name}_Overworld"
        sheet = manifest_path.with_name(f"{name}_sheet.png")
        assert sheet.is_file(), f"missing {sheet}"
        assert unreal.EditorAssetLibrary.does_asset_exist(f"{folder}/{asset_name}"), "texture is not imported yet"

        task = unreal.AssetImportTask()
        task.set_editor_property("filename", str(sheet))
        task.set_editor_property("destination_path", folder)
        task.set_editor_property("destination_name", asset_name)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("automated", True)
        task.set_editor_property("save", False)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

        texture = unreal.load_asset(f"{folder}/{asset_name}")
        texture.set_editor_property("filter", unreal.TextureFilter.TF_NEAREST)
        texture.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        texture.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_PIXELS2D)
        texture.set_editor_property("never_stream", True)
        saved = unreal.EditorAssetLibrary.save_loaded_asset(texture, only_if_is_dirty=False)

        exported = result_path.with_name(f"{asset_name}_export.png")
        export = unreal.AssetExportTask()
        export.set_editor_property("object", texture)
        export.set_editor_property("filename", str(exported))
        export.set_editor_property("automated", True)
        export.set_editor_property("prompt", False)
        export.set_editor_property("replace_identical", True)
        export_ok = unreal.Exporter.run_asset_export_task(export)

        result = {"ok": bool(saved), "texture": texture.get_path_name(),
                  "size": [texture.blueprint_get_size_x(), texture.blueprint_get_size_y()],
                  "saved": bool(saved), "exported": str(exported) if export_ok else None}
    except Exception as error:  # report every failure through the result file
        result = {"ok": False, "error": repr(error)}
    result_path.write_text(json.dumps(result, indent=2), encoding="utf-8")
    unreal.log(f"reimport_sheet_texture: {result}")


reimport(sys.argv[1], sys.argv[2])
