"""Import only the approved worker Talk clips, preserving the accepted idle assets.

Run in Unreal Editor's Python console. Shared factories are the existing worker
sprite import helpers; their module import performs no authoring.
"""
import hashlib
import importlib.util
import json
from pathlib import Path

import unreal


TOOL_DIR = Path(unreal.Paths.project_dir()) / "Tools/Characters/OfficeWorker"
SOURCE = Path("C:/Users/phong/Downloads/Solaris/characters/office_workder")
REPORT = Path(unreal.Paths.project_dir()) / "../production/evidence/worker-dialogue-20261003/talk-import.json"


def run():
    module_spec = importlib.util.spec_from_file_location(
        "worker_sprite_import", TOOL_DIR / "import_idle_assets.py"
    )
    factories = importlib.util.module_from_spec(module_spec)
    module_spec.loader.exec_module(factories)
    manifest = json.loads((SOURCE / "animations/animation-manifest.json").read_text())
    assert manifest["version"] == 2 and manifest["frame_size"] == [64, 64]
    for anchor in manifest["anchors"].values():
        assert hashlib.sha256((SOURCE / anchor["file"]).read_bytes()).hexdigest() == anchor["sha256"]
    clips = [clip for clip in manifest["clips"] if clip["action"] == "Talk"]
    assert {clip["view"] for clip in clips} == {"Front", "Back", "Left"}
    expected_paths = []
    for clip in clips:
        prefix = f"OfficeWorker_{clip['view']}_Talk"
        expected_paths.extend([
            f"{factories.DESTINATION}/Textures/T_{prefix}",
            f"{factories.DESTINATION}/Flipbooks/FB_{prefix}",
            *[f"{factories.DESTINATION}/Sprites/S_{prefix}_{index:02d}" for index in range(6)],
        ])
    existing = [path for path in expected_paths if unreal.EditorAssetLibrary.does_asset_exist(path)]
    if existing:
        raise RuntimeError(f"Refusing to overwrite Talk assets: {existing}")
    imported = []
    details = []
    for clip in clips:
        prefix = f"OfficeWorker_{clip['view']}_Talk"
        texture = factories.import_texture(SOURCE / clip["sheet"], "T_" + prefix)
        sprites = [factories.create_sprite(texture, f"S_{prefix}_{index:02d}", index) for index in range(6)]
        flipbook = factories.create_flipbook("FB_" + prefix, sprites, clip["frame_run"], clip["fps"])
        assert abs(flipbook.get_total_duration() - clip["duration_ms"] / 1000.0) < 0.00001
        imported.extend([texture, *sprites, flipbook])
        details.append({"view": clip["view"], "flipbook": flipbook.get_path_name(),
                        "holds": clip["frame_run"], "fps": clip["fps"],
                        "duration_seconds": flipbook.get_total_duration()})
    for asset in imported:
        if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
            raise RuntimeError(f"Saving failed: {asset.get_path_name()}")
    REPORT.parent.mkdir(parents=True, exist_ok=True)
    REPORT.write_text(json.dumps({"assets": [asset.get_path_name() for asset in imported],
                                  "clips": details}, indent=2))
    unreal.log(f"Worker Talk import saved {len(imported)} assets without changing idle assets.")


run()
