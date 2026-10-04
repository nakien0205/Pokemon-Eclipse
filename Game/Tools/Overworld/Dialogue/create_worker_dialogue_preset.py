"""Author worker-specific dialogue defaults in a child of the shared component."""
import json
from pathlib import Path
import unreal
from editor_toolset.toolsets.blueprint import BlueprintTools
from editor_toolset.toolsets.actor import ActorTools
from editor_toolset.toolsets.object import ObjectTools


BASE = "/Game/Blueprints/Overworld/Dialogue/BP_NPCDialogueComponent.BP_NPCDialogueComponent_C"
PRESET = "/Game/Blueprints/Overworld/NPCs/BP_WorkerDialogueComponent"
WORKER = "/Game/Blueprints/Overworld/NPCs/BP_Worker_NPC"


def run():
    blueprint = unreal.load_asset(PRESET)
    if blueprint is None:
        blueprint = BlueprintTools.create("/Game/Blueprints/Overworld/NPCs", "BP_WorkerDialogueComponent",
                                          unreal.load_class(None, BASE))
    BlueprintTools.compile_blueprint(blueprint, warnings_as_errors=True)
    defaults = BlueprintTools.get_default_object(blueprint)
    ObjectTools.set_properties(defaults, json.dumps({"messages": [
        "I was up late finishing some work. Now I can barely keep my eyes open.",
        "I thought a walk around StartTown would help, but this sunshine just makes me want to take another nap."], "facingIndex": 0}))
    for name, action in (("NeutralFlipbooks", "Neutral"), ("TalkFlipbooks", "Talk")):
        defaults.set_editor_property(name, [unreal.load_asset(
            f"/Game/Art/Characters/OfficeWorker/Flipbooks/FB_OfficeWorker_{view}_{action}")
            for view in ("Front", "Back", "Left", "Left")])
    BlueprintTools.compile_blueprint(blueprint, warnings_as_errors=True)
    values = json.loads(ObjectTools.get_properties(BlueprintTools.get_default_object(blueprint),
        ["messages", "neutralFlipbooks", "talkFlipbooks"]))
    assert len(values["neutralFlipbooks"]) == len(values["talkFlipbooks"]) == 4, values
    assert unreal.EditorAssetLibrary.save_loaded_asset(blueprint, only_if_is_dirty=False)
    worker = unreal.load_asset(WORKER)
    current = unreal.find_object(None, WORKER + ".BP_Worker_NPC_C:NPCDialogue_GEN_VARIABLE")
    preset_class = blueprint.generated_class()
    if current is not None and current.get_class() != preset_class:
        try:
            ActorTools.remove_component(current)
        except RuntimeError as error:
            if "failed to compile" not in str(error):
                raise
    current = unreal.find_object(None, WORKER + ".BP_Worker_NPC_C:NPCDialogue_GEN_VARIABLE")
    if current is None or current.get_class() != preset_class:
        ActorTools.add_component(worker, preset_class, "NPCDialogue")
    BlueprintTools.compile_blueprint(worker, warnings_as_errors=True)
    assert unreal.EditorAssetLibrary.save_loaded_asset(worker, only_if_is_dirty=False)
    report = Path(unreal.Paths.project_dir()) / "../production/evidence/worker-dialogue-20261003/worker-preset.json"
    report.write_text(json.dumps({"child_component": PRESET, "shared_parent": BASE, "defaults": values}, indent=2))


run()
