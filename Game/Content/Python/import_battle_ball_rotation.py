"""Import the approved transparent ball atlas as an editable Paper 2D flipbook.

Run in Unreal Editor or UnrealEditor-Cmd after preparing the source atlas.
Only this feature's new assets and the independent ball Blueprint are saved.
"""

import os
from pathlib import Path

import unreal


ROOT = "/Game/Presentation/Battle/PokemonTransition/Ball"
FRAMES = f"{ROOT}/Frames"
SOURCE = "SourceAssets/Presentation/Battle/PokemonTransition/Ball/PokeBallRotationAtlas.png"
TEXTURE_NAME = "T_PokeBallRotation"
FLIPBOOK_NAME = "FB_PokeBallRotation"
CELL_SIZE = 288
PIXELS_PER_UNIT = 12.0
MATERIAL_PATH = "/Paper2D/MaskedUnlitSpriteMaterial.MaskedUnlitSpriteMaterial"
BALL_BLUEPRINTS = (
    "/Game/Presentation/Battle/PokemonTransition/BP_BattlePokemonBall",
)


def ensure_new(path: str) -> None:
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        raise RuntimeError(f"Refusing to replace existing asset: {path}")


def save(asset: object) -> None:
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError(f"Could not save {asset.get_path_name()}")


def bind_blueprints(flipbook: unreal.PaperFlipbook) -> None:
    flipbook_path = f"{ROOT}/{FLIPBOOK_NAME}"
    for blueprint_path in BALL_BLUEPRINTS:
        blueprint = unreal.EditorAssetLibrary.load_asset(blueprint_path)
        if not isinstance(blueprint, unreal.Blueprint):
            raise RuntimeError(f"Ball Blueprint could not load: {blueprint_path}")
        generated_class = unreal.EditorAssetLibrary.load_blueprint_class(blueprint_path)
        if generated_class is None:
            raise RuntimeError(f"Ball Blueprint class could not load: {blueprint_path}")
        defaults = unreal.get_default_object(generated_class)
        defaults.set_editor_property("ball_flight_flipbook", flipbook)
        ball_component = defaults.get_editor_property("ball_flight")
        if not isinstance(ball_component, unreal.PaperFlipbookComponent):
            raise RuntimeError(f"Ball Blueprint has no ball component: {blueprint_path}")
        ball_component.set_flipbook(flipbook)
        unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
        save(blueprint)
        unreal.log(f"[BattleBall] Assigned {flipbook_path} to {blueprint_path}")


def main() -> None:
    flipbook_path = f"{ROOT}/{FLIPBOOK_NAME}"
    if os.environ.get("SOLARUS_BALL_BIND_ONLY") == "1":
        flipbook = unreal.EditorAssetLibrary.load_asset(flipbook_path)
        if not isinstance(flipbook, unreal.PaperFlipbook):
            raise RuntimeError(f"Missing imported flipbook: {flipbook_path}")
        bind_blueprints(flipbook)
        return
    source = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())) / SOURCE
    if not source.is_file():
        raise RuntimeError(f"Missing prepared atlas: {source}")
    texture_path = f"{ROOT}/{TEXTURE_NAME}"
    ensure_new(texture_path)
    ensure_new(flipbook_path)
    for index in range(12):
        ensure_new(f"{FRAMES}/PS_PokeBallRotation_{index:02d}")

    material = unreal.load_asset(MATERIAL_PATH)
    if not isinstance(material, unreal.MaterialInterface):
        raise RuntimeError(f"Missing Paper 2D material: {MATERIAL_PATH}")
    unreal.EditorAssetLibrary.make_directory(ROOT)
    unreal.EditorAssetLibrary.make_directory(FRAMES)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(source))
    task.set_editor_property("destination_path", ROOT)
    task.set_editor_property("destination_name", TEXTURE_NAME)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", False)
    task.set_editor_property("save", False)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = unreal.EditorAssetLibrary.load_asset(texture_path)
    if not isinstance(texture, unreal.Texture2D):
        raise RuntimeError(f"Texture import failed: {texture_path}")
    texture.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    texture.set_editor_property("filter", unreal.TextureFilter.TF_NEAREST)
    texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_PIXELS2D)
    save(texture)

    tools = unreal.AssetToolsHelpers.get_asset_tools()
    sprites = []
    for index in range(12):
        sprite = tools.create_asset(
            f"PS_PokeBallRotation_{index:02d}",
            FRAMES,
            unreal.PaperSprite,
            unreal.PaperSpriteFactory(),
        )
        if not isinstance(sprite, unreal.PaperSprite):
            raise RuntimeError(f"Sprite creation failed at {index}")
        sprite.set_editor_property("source_texture", texture)
        sprite.set_editor_property(
            "source_uv",
            unreal.Vector2D(float(index % 4 * CELL_SIZE), float(index // 4 * CELL_SIZE)),
        )
        sprite.set_editor_property("source_dimension", unreal.Vector2D(CELL_SIZE, CELL_SIZE))
        sprite.set_editor_property("source_texture_dimension", unreal.Vector2D(1152.0, 864.0))
        sprite.set_editor_property("pixels_per_unreal_unit", PIXELS_PER_UNIT)
        sprite.set_editor_property("pivot_mode", unreal.SpritePivotMode.CENTER_CENTER)
        sprite.set_editor_property("sprite_collision_domain", unreal.SpriteCollisionMode.NONE)
        sprite.set_editor_property("default_material", material)
        save(sprite)
        sprites.append(sprite)

    flipbook = tools.create_asset(
        FLIPBOOK_NAME, ROOT, unreal.PaperFlipbook, unreal.PaperFlipbookFactory()
    )
    if not isinstance(flipbook, unreal.PaperFlipbook):
        raise RuntimeError("Flipbook creation failed")
    key_frames = []
    for sprite in sprites:
        key = unreal.PaperFlipbookKeyFrame()
        key.set_editor_property("sprite", sprite)
        key.set_editor_property("frame_run", 1)
        key_frames.append(key)
    flipbook.set_editor_property("frames_per_second", 12.0)
    flipbook.set_editor_property("key_frames", key_frames)
    flipbook.set_editor_property("default_material", material)
    flipbook.set_editor_property("collision_source", unreal.FlipbookCollisionMode.NO_COLLISION)
    save(flipbook)

    bind_blueprints(flipbook)
    unreal.log(f"[BattleBall] Imported 12 frames and saved {flipbook_path}")


if __name__ == "__main__":
    main()
