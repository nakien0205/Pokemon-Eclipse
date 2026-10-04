"""Save only the ten packages changed by the rejected-textbox correction."""
import json
from pathlib import Path
from editor_toolset.toolsets.asset import AssetTools


def run():
    root = "/Game/UI/Overworld/Dialogue"
    paths = [root + "/WBP_NPCDialogue", root + "/Materials/M_TextboxRegion",
             "/Game/Blueprints/Overworld/NPCs/BP_Worker_NPC", "/Game/Maps/Overworld/StartTown"]
    paths.extend(root + f"/Materials/MI_Textbox_{index}_{kind}"
                 for index in (1, 2, 3) for kind in ("Body", "Tail"))
    assert AssetTools.save_assets(paths), "Scoped save failed"
    dirty = [path for path in paths if AssetTools.is_dirty(path)]
    assert not dirty, dirty
    report = Path(__file__).resolve().parents[4] / "production/evidence/worker-dialogue-20261003/textbox-repair-saved.json"
    report.write_text(json.dumps({"success": True, "packages": paths, "dirty": dirty,
        "save_all_used": False, "PIE": "not run"}, indent=2))


run()
