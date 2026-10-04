"""Save only dialogue assets, authorized actors and the current StartTown map."""
import json
from pathlib import Path
import unreal
from editor_toolset.toolsets.asset import AssetTools


def run():
    paths = {
        "/Game/Blueprints/Overworld/NPCs/BP_Worker_NPC",
        "/Game/Blueprints/Overworld/NPCs/BP_WorkerDialogueComponent",
        "/Game/Art/trainer/idle/BP_Trainer",
        "/Game/UI/Overworld/Debug/WBP_TextboxDebugMenu",
        "/Game/UI/Overworld/Debug/M_TextboxPreviewBlur",
        "/Game/UI/Overworld/Debug/MI_TextboxPreviewBlur_Left",
        "/Game/UI/Overworld/Debug/MI_TextboxPreviewBlur_Right",
        "/Game/Maps/Overworld/StartTown",
    }
    for folder in ("/Game/Blueprints/Overworld/Dialogue", "/Game/UI/Overworld/Dialogue",
                   "/Game/Input/Overworld/Dialogue"):
        paths.update(path.split(".", 1)[0] for path in unreal.EditorAssetLibrary.list_assets(folder, recursive=True))
    paths.update(path.split(".", 1)[0] for path in unreal.EditorAssetLibrary.list_assets(
        "/Game/Art/Characters/OfficeWorker", recursive=True) if "_Talk" in path)
    assert paths
    assert AssetTools.save_assets(sorted(paths)), "Scoped save failed"
    dirty = [path for path in sorted(paths) if AssetTools.is_dirty(path)]
    assert not dirty, dirty
    report = Path(unreal.Paths.project_dir()) / "../production/evidence/worker-dialogue-20261003/saved-packages.json"
    report.write_text(json.dumps({"success": True, "packages": sorted(paths), "dirty": dirty,
        "save_all_used": False, "PIE": "not run"}, indent=2))


run()
