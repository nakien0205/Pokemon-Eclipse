"""Author a separate C/X/F9/escape/arrow Enhanced Input context, once."""
import json
from pathlib import Path
import unreal


def create_data_asset(name, asset_class):
    path = "/Game/Input/Overworld/Dialogue/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.load_asset(path)
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", asset_class)
    return unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        name, "/Game/Input/Overworld/Dialogue", asset_class, factory)


def run():
    mapping = create_data_asset("IMC_OverworldDialogue", unreal.InputMappingContext)
    mapping.unmap_all()
    actions = {}
    for name, key in (("IA_NPCInteract", "C"), ("IA_NPCAdvance", "X"),
                      ("IA_TextboxDebug", "F9"), ("IA_TextboxPrevious", "Left"),
                      ("IA_TextboxNext", "Right"), ("IA_TextboxClose", "Escape")):
        action = create_data_asset(name, unreal.InputAction)
        action.set_editor_property("value_type", unreal.InputActionValueType.BOOLEAN)
        action.set_editor_property("consume_input", False)
        bound_key = unreal.Key()
        bound_key.set_editor_property("key_name", key)
        mapping.map_key(action, bound_key)
        actions[name] = action
    for asset in [*actions.values(), mapping]:
        if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
            raise RuntimeError("Saving failed: " + asset.get_path_name())
    report = Path(unreal.Paths.project_dir()) / "../production/evidence/worker-dialogue-20261003/input-assets.json"
    report.write_text(json.dumps({"mapping": mapping.get_path_name(),
        "actions": {name: asset.get_path_name() for name, asset in actions.items()}}, indent=2))


run()
