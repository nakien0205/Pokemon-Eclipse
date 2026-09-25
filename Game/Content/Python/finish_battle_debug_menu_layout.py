"""Fit the saved sprite label and keep Start Battle visible at 1080p."""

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


slot = unreal.EditorAssetLibrary.load_asset("/Game/UI/Debug/WBP_BattleDebugPokemonSlot")
menu = unreal.EditorAssetLibrary.load_asset("/Game/UI/Debug/WBP_BattleDebugMenu")
if slot is None or menu is None:
    raise RuntimeError("The saved debug Widget Blueprints are missing")
require(unreal.BattleDebugMenuDesignerBuilder.fit_empty_sprite_label(slot), "Fit sprite label")
require(unreal.BattleDebugMenuDesignerBuilder.improve_combined_search_contrast(slot), "Improve search contrast")
require(unreal.BattleDebugMenuDesignerBuilder.show_start_battle_in_action_row(menu), "Show Start Battle")
for asset in (slot, menu):
    unreal.BlueprintEditorLibrary.compile_blueprint(asset)
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError(f"Could not save {asset.get_path_name()}")
unreal.log("Saved readable sprite frame and visible Start Battle action")
