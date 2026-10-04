"""Import the approved worker neutral poses and idle clips in Unreal Editor.

Run with Unreal's Python console. Source pixels are imported without editing;
the manifest's per-pose frame holds define each flipbook's timing.
"""
import hashlib
import json
from pathlib import Path

import unreal


SOURCE = Path("C:/Users/phong/Downloads/Solaris/characters/office_workder")
DESTINATION = "/Game/Art/Characters/OfficeWorker"
REPORT = Path(unreal.Paths.project_dir()) / "../production/evidence/worker-idle-20261003/import.json"


def create_asset(name, folder, asset_class, factory):
    path = f"{folder}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        raise RuntimeError(f"Refusing to overwrite existing asset: {path}")
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        name, folder, asset_class, factory
    )
    if asset is None:
        raise RuntimeError(f"Asset creation failed: {path}")
    return asset


def import_texture(source, name):
    folder = DESTINATION + "/Textures"
    path = f"{folder}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        raise RuntimeError(f"Refusing to overwrite existing texture: {path}")
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(source))
    task.set_editor_property("destination_path", folder)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", False)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = unreal.load_asset(path)
    if texture is None:
        raise RuntimeError(f"Texture import failed: {path}")
    texture.set_editor_property("filter", unreal.TextureFilter.TF_NEAREST)
    texture.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_PIXELS2D)
    return texture


def create_sprite(texture, name, frame_index):
    sprite = create_asset(name, DESTINATION + "/Sprites", unreal.PaperSprite, unreal.PaperSpriteFactory())
    sprite.set_editor_property("source_texture", texture)
    sprite.set_editor_property("source_uv", unreal.Vector2D(frame_index * 64, 0))
    sprite.set_editor_property("source_dimension", unreal.Vector2D(64, 64))
    sprite.set_editor_property("pixels_per_unreal_unit", 1.0)
    sprite.set_editor_property("pivot_mode", unreal.SpritePivotMode.BOTTOM_CENTER)
    sprite.set_editor_property("sprite_collision_domain", unreal.SpriteCollisionMode.NONE)
    sprite.set_editor_property("default_material", unreal.load_asset("/Paper2D/TranslucentUnlitSpriteMaterial"))
    return sprite


def create_flipbook(name, sprites, holds, fps):
    flipbook = create_asset(name, DESTINATION + "/Flipbooks", unreal.PaperFlipbook, unreal.PaperFlipbookFactory())
    keys = []
    for sprite, hold in zip(sprites, holds, strict=True):
        key = unreal.PaperFlipbookKeyFrame()
        key.set_editor_property("sprite", sprite)
        key.set_editor_property("frame_run", hold)
        keys.append(key)
    flipbook.set_editor_property("key_frames", keys)
    flipbook.set_editor_property("frames_per_second", fps)
    flipbook.set_editor_property("default_material", unreal.load_asset("/Paper2D/TranslucentUnlitSpriteMaterial"))
    return flipbook


def run():
    manifest = json.loads((SOURCE / "animations/animation-manifest.json").read_text())
    assert manifest["version"] == 2 and manifest["frame_size"] == [64, 64]
    for anchor in manifest["anchors"].values():
        assert hashlib.sha256((SOURCE / anchor["file"]).read_bytes()).hexdigest() == anchor["sha256"]
    clips = [c for c in manifest["clips"] if c["action"] in ("SleepyClose", "Yawn")]
    assert len(clips) == 6
    imported = []
    flipbooks = []
    for view, anchor in manifest["anchors"].items():
        prefix = f"OfficeWorker_{view}_Neutral"
        texture = import_texture(SOURCE / anchor["file"], "T_" + prefix)
        sprite = create_sprite(texture, "S_" + prefix, 0)
        flipbook = create_flipbook("FB_" + prefix, [sprite], [1], 10.0)
        imported.extend([texture, sprite, flipbook])
        flipbooks.append({"view": view, "action": "Neutral", "path": flipbook.get_path_name(), "duration": 0.1})
    for clip in clips:
        prefix = f"OfficeWorker_{clip['view']}_{clip['action']}"
        texture = import_texture(SOURCE / clip["sheet"], "T_" + prefix)
        sprites = [create_sprite(texture, f"S_{prefix}_{i:02d}", i) for i in range(6)]
        flipbook = create_flipbook("FB_" + prefix, sprites, clip["frame_run"], clip["fps"])
        assert abs(flipbook.get_total_duration() - clip["duration_ms"] / 1000.0) < 0.00001
        imported.extend([texture, *sprites, flipbook])
        flipbooks.append({"view": clip["view"], "action": clip["action"], "path": flipbook.get_path_name(), "holds": clip["frame_run"], "duration": flipbook.get_total_duration()})
    for asset in imported:
        if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
            raise RuntimeError(f"Saving failed: {asset.get_path_name()}")
    REPORT.parent.mkdir(parents=True, exist_ok=True)
    REPORT.write_text(json.dumps({"assets": [a.get_path_name() for a in imported], "flipbooks": flipbooks}, indent=2))
    unreal.log(f"Worker idle import saved {len(imported)} assets; report: {REPORT}")


if __name__ == "__main__":
    run()
