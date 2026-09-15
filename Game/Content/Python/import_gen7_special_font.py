"""Import the locally converted owner-supplied numeral font for Step 8 UI."""

from pathlib import Path

import unreal


def import_special_font():
    destination = "/Game/Art/Fonts"
    source = Path(unreal.Paths.convert_relative_path_to_full(
        unreal.Paths.project_content_dir())) / "Art/Fonts/Gen7Special.ttf"
    if not source.is_file():
        raise RuntimeError("Run Game/Tools/UI/build_gen7_special_font.py first.")
    if unreal.EditorAssetLibrary.does_asset_exist(destination + "/Gen7Special"):
        unreal.log("[Step8Font] Existing Gen7Special font retained.")
        return
    factory = unreal.FontFileImportFactory()
    factory.set_editor_property("batch_create_font_asset",
                                unreal.BatchCreateFontAsset.CREATE_IF_NO_FONT_EXISTS)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(source))
    task.set_editor_property("destination_path", destination)
    task.set_editor_property("destination_name", "Gen7Special")
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", False)
    task.set_editor_property("save", True)
    task.set_editor_property("factory", factory)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    unreal.log("[Step8Font] Imported: " + str(task.get_editor_property("imported_object_paths")))


if __name__ == "__main__":
    import_special_font()
