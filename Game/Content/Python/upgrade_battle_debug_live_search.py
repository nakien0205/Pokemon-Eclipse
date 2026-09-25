"""Save editable result rows and a live, scrollable search list in each slot."""

import unreal


def require(result, action):
    if isinstance(result, tuple):
        okay, error = result
    elif isinstance(result, str):
        okay, error = not result, result
    else:
        okay, error = bool(result), ""
    if not okay:
        raise RuntimeError(f"{action}: {error}")


row_path = "/Game/UI/Debug/WBP_BattleDebugSearchOption"
slot_path = "/Game/UI/Debug/WBP_BattleDebugPokemonSlot"
if unreal.EditorAssetLibrary.does_asset_exist(row_path):
    row = unreal.EditorAssetLibrary.load_asset(row_path)
else:
    factory = unreal.WidgetBlueprintFactory()
    factory.set_editor_property("parent_class", unreal.BattleDebugSearchOptionWidget)
    row = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        "WBP_BattleDebugSearchOption", "/Game/UI/Debug", unreal.WidgetBlueprint, factory
    )
    if row is None:
        raise RuntimeError("Could not create the editable search option Widget Blueprint")
    require(unreal.BattleDebugMenuDesignerBuilder.build_search_option(row), "Build option row")
    require(unreal.BattleDebugMenuDesignerBuilder.repair_designer_guids(row),
            "Repair option row Designer")
    unreal.BlueprintEditorLibrary.compile_blueprint(row)
    if not unreal.EditorAssetLibrary.save_loaded_asset(row, only_if_is_dirty=False):
        raise RuntimeError("Could not save search option row")

slot = unreal.EditorAssetLibrary.load_asset(slot_path)
if slot is None:
    raise RuntimeError(f"Missing saved slot Widget Blueprint: {slot_path}")
row_class = unreal.EditorAssetLibrary.load_blueprint_class(row_path)
require(unreal.BattleDebugMenuDesignerBuilder.upgrade_live_search(slot, row_class),
        "Upgrade slot search")
require(unreal.BattleDebugMenuDesignerBuilder.repair_designer_guids(slot),
        "Repair slot Designer")
unreal.BlueprintEditorLibrary.compile_blueprint(slot)
if not unreal.EditorAssetLibrary.save_loaded_asset(slot, only_if_is_dirty=False):
    raise RuntimeError("Could not save slot Widget Blueprint")
unreal.log(f"Saved live search row and slot: {row_path}, {slot_path}")
