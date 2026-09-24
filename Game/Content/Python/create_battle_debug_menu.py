"""Author the next-battle debug WBP in Designer; never replace an edited asset."""

import os

import unreal


ASSET_PATH = "/Game/UI/Debug/WBP_BattleDebugMenu"


def require_editor_result(result, action):
    if isinstance(result, tuple):
        valid, error = result
    elif isinstance(result, str):
        valid, error = not result, result
    else:
        valid, error = bool(result), ""
    if not valid:
        raise RuntimeError(f"{action}: {error}")


def create():
    if unreal.EditorAssetLibrary.does_asset_exist(ASSET_PATH):
        raise RuntimeError(f"Refusing to overwrite existing Designer asset: {ASSET_PATH}")
    factory = unreal.WidgetBlueprintFactory()
    factory.set_editor_property("parent_class", unreal.BattleDebugMenuWidget)
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        "WBP_BattleDebugMenu", "/Game/UI/Debug", unreal.WidgetBlueprint, factory
    )
    if asset is None:
        raise RuntimeError("The Widget Blueprint factory did not create an asset")
    require_editor_result(unreal.BattleDebugMenuDesignerBuilder.build(asset),
                          "Could not author Designer controls")
    require_editor_result(unreal.BattleDebugMenuDesignerBuilder.refine_plain_layout(asset),
                          "Could not author plain readable layout")
    unreal.BlueprintEditorLibrary.compile_blueprint(asset)
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError("The authored Widget Blueprint did not save")
    unreal.log(f"Created and saved editable Widget Blueprint: {ASSET_PATH}")


mode = os.environ.get("SOLARUS_DEBUG_WIDGET_MODE", "create")
if mode in ("verify", "refine", "start_battle_white_dropdowns"):
    asset = unreal.EditorAssetLibrary.load_asset(ASSET_PATH)
    if asset is None:
        raise RuntimeError(f"Missing saved Widget Blueprint: {ASSET_PATH}")
    if mode == "start_battle_white_dropdowns":
        require_editor_result(
            unreal.BattleDebugMenuDesignerBuilder.add_start_battle_and_white_dropdowns(asset),
            "Could not add Start Battle and white dropdowns to the saved asset",
        )
        unreal.BlueprintEditorLibrary.compile_blueprint(asset)
        if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
            raise RuntimeError("The updated Widget Blueprint did not save")
        unreal.log(f"Saved Start Battle and white dropdowns: {ASSET_PATH}")
    require_editor_result(unreal.BattleDebugMenuDesignerBuilder.verify(asset),
                          "Saved Designer controls failed validation")
    if mode == "refine":
        require_editor_result(unreal.BattleDebugMenuDesignerBuilder.refine_plain_layout(asset),
                              "Could not refine known generated controls")
        unreal.BlueprintEditorLibrary.compile_blueprint(asset)
        if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
            raise RuntimeError("The refined Widget Blueprint did not save")
    unreal.log(f"Reloaded Widget Blueprint: {asset.get_path_name()}")
elif mode == "create":
    create()
else:
    raise RuntimeError(f"Unsupported widget mode: {mode}")
