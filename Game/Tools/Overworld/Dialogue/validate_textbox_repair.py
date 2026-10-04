"""Check the original-tail mapping and editable speaker anchor without PIE."""
import json
from pathlib import Path
import unreal
from editor_toolset.toolsets.blueprint import BlueprintTools
from editor_toolset.toolsets.object import ObjectTools


ROOT = "/Game/UI/Overworld/Dialogue"
SPEECH = ROOT + "/WBP_NPCDialogue"
WORKER = "/Game/Blueprints/Overworld/NPCs/BP_Worker_NPC"
REGIONS = [(724, 715, 828, 696), (696, 724, 849, 667), (726, 747, 854, 697)]
SCALE = 450 / 1499
REPORT = Path(unreal.Paths.project_dir()) / "../production/evidence/worker-dialogue-20261003/textbox-repair-validation.json"


def graph_text(name):
    return BlueprintTools.read_graph_dsl(BlueprintTools.get_graph(unreal.load_asset(SPEECH), name)).lower()


def close(actual, expected):
    assert abs(actual - expected) < 0.0001, (actual, expected)


def run():
    checks = []
    try:
        for path in (SPEECH, WORKER):
            BlueprintTools.compile_blueprint(unreal.load_asset(path), warnings_as_errors=True)
        checks.append("Both changed Blueprints compile with warnings treated as errors")
        cdo = BlueprintTools.get_default_object(unreal.load_asset(SPEECH))
        values = json.loads(ObjectTools.get_properties(cdo, [
            "tailSizes", "tailOffsets", "tailTipOffsets", "tailOverlaps", "frameBrushes", "tailBrushes"]))
        assert all(len(value) == 3 for value in values.values())
        edit = unreal.MaterialEditingLibrary
        for index, (baseline, left, right, top) in enumerate(REGIONS, 1):
            size = values["tailSizes"][index - 1]
            close(size["x"], (right - left) * SCALE)
            close(size["y"], (808 - top) * SCALE)
            close(values["tailOverlaps"][index - 1], (baseline - top) * SCALE)
            close(values["tailOffsets"][index - 1]["x"], ((left + right) / 2 - 836.5) * SCALE)
            close(values["frameBrushes"][index - 1]["imageSize"]["y"], (baseline - 162) * SCALE)
            body = unreal.load_asset(ROOT + f"/Materials/MI_Textbox_{index}_Body")
            tail = unreal.load_asset(ROOT + f"/Materials/MI_Textbox_{index}_Tail")
            uv = edit.get_material_instance_vector_parameter_value(tail, "UVOffset")
            extent = edit.get_material_instance_vector_parameter_value(tail, "UVScale")
            close(uv.r, left / 1672)
            close(uv.g, top / 941)
            close(extent.r, (right - left) / 1672)
            close(extent.g, (808 - top) / 941)
            close(edit.get_material_instance_scalar_parameter_value(body, "RepairBodyTailRoot"), 1)
            close(edit.get_material_instance_scalar_parameter_value(tail, "RepairBodyTailRoot"), 0)
        checks.append("All three full original neck/tails use the same uniform scale as their frame borders")
        checks.append("Only the body repairs its stretching tail opening; the tail samples unchanged source pixels")
        actors = [actor for actor in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
                  if actor.get_actor_label() == "Worker_NPC"]
        assert len(actors) == 1
        actor = actors[0]
        anchors = actor.get_components_by_tag(unreal.SceneComponent, "TextboxAnchor")
        assert len(anchors) == 1
        anchor = anchors[0]
        close(anchor.get_editor_property("relative_location").z, 100)
        close(anchor.get_world_location().z, 425.75)
        location = actor.get_actor_location()
        close(location.x, 150)
        close(location.y, -1400)
        close(location.z, 348)
        close(actor.get_actor_scale3d().x, 0.7775)
        checks.append("Worker has one tagged TextboxAnchor at local Z 100; the owner's actor transform is preserved")
        assert "getcomponentsbytag" in graph_text("ResolveSpeakerAnchor")
        assert "getworldlocation" in graph_text("GetSpeakerLocation")
        assert "getspeakerworldoffset" in graph_text("GetSpeakerLocation")
        follow = graph_text("FollowSpeaker")
        assert "getspeakerlocation" in follow and "gettailtipoffsets" in follow
        assert "getworldscale" not in follow and "getworldrotation" not in follow
        events = graph_text("EventGraph")
        assert "resolvespeakeranchor" in events
        assert "setwidthoverride" not in events and "setheightoverride" not in events
        layout = graph_text("UpdateTailLayout")
        assert all(term in layout for term in ("gettailsizes", "gettailoffsets", "gettailoverlaps", "setpadding"))
        checks.append("Placement follows the anchor and original tail tip; text reveal still does not resize the box")
        REPORT.write_text(json.dumps({"success": True, "checks": checks,
            "scope": "Saved editor assets and Graph structure; owner PIE pending"}, indent=2))
    except Exception as error:
        import traceback
        REPORT.write_text(json.dumps({"success": False, "checks": checks,
            "error": str(error), "traceback": traceback.format_exc()}, indent=2))
        raise


run()
