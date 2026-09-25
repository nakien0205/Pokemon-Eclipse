"""Reload the redesigned debug menu, repair Designer metadata, and compile it."""

import unreal


for path in (
    "/Game/UI/Debug/WBP_BattleDebugPokemonSlot",
    "/Game/UI/Debug/WBP_BattleDebugMenu",
):
    asset = unreal.EditorAssetLibrary.load_asset(path)
    if asset is None:
        raise RuntimeError(f"Missing Widget Blueprint: {path}")
    result = unreal.BattleDebugMenuDesignerBuilder.repair_designer_guids(asset)
    if isinstance(result, tuple):
        okay, error = result
    elif isinstance(result, str):
        okay, error = not result, result
    else:
        okay, error = bool(result), ""
    if not okay:
        raise RuntimeError(f"Could not repair {path}: {error}")
    unreal.BlueprintEditorLibrary.compile_blueprint(asset)
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError(f"Could not save compiled Widget Blueprint: {path}")
    unreal.log(f"Compiled and saved {path}")
