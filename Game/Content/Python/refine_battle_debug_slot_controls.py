"""Merge each saved slot search field with its dropdown and add an empty sprite frame."""

import unreal


path = "/Game/UI/Debug/WBP_BattleDebugPokemonSlot"
asset = unreal.EditorAssetLibrary.load_asset(path)
if asset is None:
    raise RuntimeError(f"Missing Widget Blueprint: {path}")
result = unreal.BattleDebugMenuDesignerBuilder.refine_slot_controls(asset)
if isinstance(result, tuple):
    okay, error = result
elif isinstance(result, str):
    okay, error = not result, result
else:
    okay, error = bool(result), ""
if not okay:
    raise RuntimeError(f"Could not refine slot controls: {error}")
unreal.BlueprintEditorLibrary.compile_blueprint(asset)
if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
    raise RuntimeError("Could not save slot Widget Blueprint")
unreal.log(f"Saved combined search controls and sprite frame: {path}")
