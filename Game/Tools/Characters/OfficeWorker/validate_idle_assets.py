"""Verify saved worker idle authoring in the editor world, without PIE."""
import hashlib
import json
from pathlib import Path

import unreal


SOURCE = Path("C:/Users/phong/Downloads/Solaris/characters/office_workder")
ROOT = "/Game/Art/Characters/OfficeWorker"
REPORT = Path(unreal.Paths.project_dir()) / "../production/evidence/worker-idle-20261003/validation.json"


def flipbook(view, action):
    name = f"FB_OfficeWorker_{view}_{action}"
    asset = unreal.load_asset(ROOT + "/Flipbooks/" + name)
    assert isinstance(asset, unreal.PaperFlipbook), name
    return asset


def run():
    manifest = json.loads((SOURCE / "animations/animation-manifest.json").read_text())
    for anchor in manifest["anchors"].values():
        assert hashlib.sha256((SOURCE / anchor["file"]).read_bytes()).hexdigest() == anchor["sha256"]
    clips = []
    for clip in manifest["clips"]:
        if clip["action"] not in ("SleepyClose", "Yawn"):
            continue
        asset = flipbook(clip["view"], clip["action"])
        keys = list(asset.get_editor_property("key_frames"))
        holds = [key.get_editor_property("frame_run") for key in keys]
        assert holds == clip["frame_run"]
        assert asset.get_editor_property("frames_per_second") == clip["fps"]
        assert abs(asset.get_total_duration() - clip["duration_ms"] / 1000.0) < 0.00001
        for index, key in enumerate(keys):
            sprite = key.get_editor_property("sprite")
            uv = sprite.get_editor_property("source_uv")
            size = sprite.get_editor_property("source_dimension")
            assert (uv.x, uv.y) == (index * 64, 0)
            assert (size.x, size.y) == (64, 64)
            assert sprite.get_editor_property("pivot_mode") == unreal.SpritePivotMode.BOTTOM_CENTER
            texture = sprite.get_editor_property("source_texture")
            assert texture.get_editor_property("filter") == unreal.TextureFilter.TF_NEAREST
            assert texture.get_editor_property("mip_gen_settings") == unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS
        clips.append({"view": clip["view"], "action": clip["action"], "holds": holds, "seconds": asset.get_total_duration()})
    assert len(clips) == 6
    for view in manifest["anchors"]:
        keys = list(flipbook(view, "Neutral").get_editor_property("key_frames"))
        assert len(keys) == 1 and keys[0].get_editor_property("frame_run") == 1
    actors = [a for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors() if a.get_actor_label() == "Worker_NPC"]
    assert len(actors) == 1
    actor = actors[0]
    assert actor.get_class().get_path_name() == "/Game/Blueprints/Overworld/NPCs/BP_Worker_NPC.BP_Worker_NPC_C"
    position = actor.get_actor_location()
    assert abs(position.x - 150) < 0.01 and abs(position.y + 1400) < 0.01 and abs(position.z - 378) < 0.01
    assert abs(actor.get_actor_rotation().yaw) < 0.01
    components = list(actor.get_components_by_class(unreal.PaperFlipbookComponent))
    assert len(components) == 1 and components[0].get_name() == "WorkerSprite"
    sprite = components[0]
    location = sprite.get_editor_property("relative_location")
    rotation = sprite.get_editor_property("relative_rotation")
    scale = sprite.get_editor_property("relative_scale3d")
    assert (location.x, location.y, location.z) == (0, 0, -104)
    assert abs(rotation.yaw - 90) < 0.01
    assert all(abs(value - 3.2) < 0.01 for value in (scale.x, scale.y, scale.z))
    assert sprite.get_editor_property("visible") and not sprite.get_editor_property("hidden_in_game")
    assert sprite.get_editor_property("source_flipbook") == flipbook("Front", "Neutral")
    assert not sprite.is_playing()
    assert actor.get_editor_property("IdlePauseSeconds") == 3.0
    assert actor.get_editor_property("EyeClosingsBetweenYawns") == 3
    for variable, action in [("NeutralFlipbook", "Neutral"), ("SleepyCloseFlipbook", "SleepyClose"), ("YawnFlipbook", "Yawn")]:
        assert actor.get_editor_property(variable) == flipbook("Front", action)
    REPORT.write_text(json.dumps({"passed": True, "scope": "Saved editor assets and placed actor; no PIE or runtime scheduling test", "source_anchors_unchanged": True, "clips": clips, "actor": actor.get_path_name(), "position": {"x": position.x, "y": position.y, "z": position.z}, "sprite_scale": 3.2, "idle_pause_seconds": 3.0, "eye_closings_between_yawns": 3}, indent=2))
    unreal.log("Worker idle authoring validation passed; owner PIE remains pending.")


run()
