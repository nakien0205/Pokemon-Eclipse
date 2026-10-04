"""Author editable rich-text tables for fixed-layout character reveal.

Run in the editor Python console. The hidden style has the same font metrics as
Default, so the complete message remains in layout while its suffix is hidden.
"""
import json
from pathlib import Path

import unreal


def run():
    folder = "/Game/UI/Overworld/Dialogue/Styles"
    paths = [folder + f"/DT_TextboxText_{index}" for index in (1, 2, 3)]
    if any(unreal.EditorAssetLibrary.does_asset_exist(path) for path in paths):
        raise RuntimeError("Refusing to overwrite existing text style tables")
    row_struct = unreal.load_object(None, "/Script/UMG.RichTextStyleRow")
    if row_struct is None:
        raise RuntimeError("RichTextStyleRow reflection is unavailable")
    factory = unreal.DataTableFactory()
    factory.set_editor_property("struct", row_struct)
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    saved = []
    for index, path in enumerate(paths, start=1):
        table = asset_tools.create_asset(path.rsplit("/", 1)[1], folder, unreal.DataTable, factory)
        table.set_editor_property("ignore_missing_fields", True)
        visible = {"R": 0.92, "G": 0.96, "B": 1.0, "A": 1.0} if index == 2 else {
            "R": 0.06, "G": 0.07, "B": 0.10, "A": 1.0}
        rows = []
        for name, alpha in (("Default", 1.0), ("Hidden", 0.0)):
            color = dict(visible, A=alpha)
            rows.append({"Name": name, "TextStyle": {
                "Font": {"FontObject": "/Engine/EngineFonts/DroidSansMono.DroidSansMono",
                         "TypefaceFontName": "Regular", "Size": 22},
                "ColorAndOpacity": {"SpecifiedColor": color, "ColorUseRule": "UseColor_Specified"},
                "ShadowOffset": {"X": 0.0, "Y": 0.0},
                "ShadowColorAndOpacity": {"R": 0.0, "G": 0.0, "B": 0.0, "A": 0.0},
            }})
        if not unreal.DataTableFunctionLibrary.fill_data_table_from_json_string(table, json.dumps(rows)):
            raise RuntimeError("Rich text table import failed: " + path)
        if not unreal.EditorAssetLibrary.save_loaded_asset(table, only_if_is_dirty=False):
            raise RuntimeError("Saving failed: " + path)
        saved.append(table.get_path_name())
    report = Path(unreal.Paths.project_dir()) / "../production/evidence/worker-dialogue-20261003/text-styles.json"
    report.parent.mkdir(parents=True, exist_ok=True)
    report.write_text(json.dumps({"tables": saved, "font": "DroidSansMono", "size": 22,
                                  "hidden_font_metrics_match_default": True}, indent=2))


run()
