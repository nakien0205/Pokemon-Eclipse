"""Keep six live-search panels readable at 1080p in the saved slot Designer."""

import unreal


path = "/Game/UI/Debug/WBP_BattleDebugPokemonSlot"
asset = unreal.EditorAssetLibrary.load_asset(path)
if asset is None:
    raise RuntimeError(f"Missing Widget Blueprint: {path}")
result = unreal.BattleDebugMenuDesignerBuilder.fit_live_search_layout(asset)
if isinstance(result, tuple):
    okay, error = result
elif isinstance(result, str):
    okay, error = not result, result
else:
    okay, error = bool(result), ""
if not okay:
    raise RuntimeError(f"Could not fit live search layout: {error}")
unreal.BlueprintEditorLibrary.compile_blueprint(asset)
if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
    raise RuntimeError(f"Could not save Widget Blueprint: {path}")
unreal.log(f"Saved fitted live search layout: {path}")
