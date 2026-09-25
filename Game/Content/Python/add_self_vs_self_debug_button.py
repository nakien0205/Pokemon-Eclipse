"""Add the owner-requested PvE and SvS launch controls to the saved debug menu."""

import unreal


menu = unreal.EditorAssetLibrary.load_asset("/Game/UI/Debug/WBP_BattleDebugMenu")
if menu is None:
    raise RuntimeError("WBP_BattleDebugMenu is missing")

result = unreal.BattleDebugMenuDesignerBuilder.add_self_vs_self_launch_button(menu)
if isinstance(result, tuple):
    succeeded, error = result
elif isinstance(result, str):
    succeeded, error = not result, result
else:
    succeeded, error = bool(result), ""
if not succeeded:
    raise RuntimeError(f"Could not add PvE and SvS buttons: {error}")

unreal.BlueprintEditorLibrary.compile_blueprint(menu)
if not unreal.EditorAssetLibrary.save_loaded_asset(menu, only_if_is_dirty=False):
    raise RuntimeError("Could not save WBP_BattleDebugMenu")
unreal.log("Saved the PvE and SvS debug launch buttons")
