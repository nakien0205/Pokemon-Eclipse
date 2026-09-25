"""Build the six-panel debug menu in editable Widget Blueprints, once."""

import unreal


MENU_PATH = "/Game/UI/Debug/WBP_BattleDebugMenu"
SLOT_PATH = "/Game/UI/Debug/WBP_BattleDebugPokemonSlot"
OPTION_PATH = "/Game/UI/Debug/WBP_BattleDebugSearchOption"


def require(result, action):
    if isinstance(result, tuple):
        okay, error = result
    elif isinstance(result, str):
        okay, error = not result, result
    else:
        okay, error = bool(result), ""
    if not okay:
        raise RuntimeError(f"{action}: {error}")


menu = unreal.EditorAssetLibrary.load_asset(MENU_PATH)
if menu is None:
    raise RuntimeError(f"Missing original menu: {MENU_PATH}")
if unreal.EditorAssetLibrary.does_asset_exist(SLOT_PATH):
    raise RuntimeError(f"Slot asset already exists; refusing to overwrite: {SLOT_PATH}")

if unreal.EditorAssetLibrary.does_asset_exist(OPTION_PATH):
    option = unreal.EditorAssetLibrary.load_asset(OPTION_PATH)
else:
    option_factory = unreal.WidgetBlueprintFactory()
    option_factory.set_editor_property("parent_class", unreal.BattleDebugSearchOptionWidget)
    option = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        "WBP_BattleDebugSearchOption", "/Game/UI/Debug", unreal.WidgetBlueprint,
        option_factory,
    )
    if option is None:
        raise RuntimeError("Could not create the search result Widget Blueprint")
    require(unreal.BattleDebugMenuDesignerBuilder.build_search_option(option),
            "Build result row Designer")
    require(unreal.BattleDebugMenuDesignerBuilder.repair_designer_guids(option),
            "Repair result row Designer")
    unreal.BlueprintEditorLibrary.compile_blueprint(option)
    if not unreal.EditorAssetLibrary.save_loaded_asset(option, only_if_is_dirty=False):
        raise RuntimeError("Could not save the search result Widget Blueprint")

factory = unreal.WidgetBlueprintFactory()
factory.set_editor_property("parent_class", unreal.BattleDebugPokemonSlotWidget)
slot = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
    "WBP_BattleDebugPokemonSlot", "/Game/UI/Debug", unreal.WidgetBlueprint, factory
)
if slot is None:
    raise RuntimeError("Could not create the editable slot Widget Blueprint")
require(unreal.BattleDebugMenuDesignerBuilder.build_slot(slot), "Build slot Designer")
require(unreal.BattleDebugMenuDesignerBuilder.refine_redesign(slot), "Space slot Designer")
require(unreal.BattleDebugMenuDesignerBuilder.refine_slot_controls(slot), "Combine slot controls")
require(unreal.BattleDebugMenuDesignerBuilder.upgrade_live_search(
    slot, unreal.EditorAssetLibrary.load_blueprint_class(OPTION_PATH)),
    "Add live search results")
require(unreal.BattleDebugMenuDesignerBuilder.repair_designer_guids(slot),
        "Repair slot Designer")
unreal.BlueprintEditorLibrary.compile_blueprint(slot)
if not unreal.EditorAssetLibrary.save_loaded_asset(slot, only_if_is_dirty=False):
    raise RuntimeError("Could not save the slot Widget Blueprint")

require(
    unreal.BattleDebugMenuDesignerBuilder.redesign(
        menu, unreal.EditorAssetLibrary.load_blueprint_class(SLOT_PATH)
    ),
    "Redesign menu Designer",
)
require(unreal.BattleDebugMenuDesignerBuilder.refine_redesign(menu), "Space menu Designer")
unreal.BlueprintEditorLibrary.compile_blueprint(menu)
if not unreal.EditorAssetLibrary.save_loaded_asset(menu, only_if_is_dirty=False):
    raise RuntimeError("Could not save the menu Widget Blueprint")
unreal.log(f"Saved {SLOT_PATH} and {MENU_PATH}")
