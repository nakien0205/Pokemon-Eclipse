"""Assign facing idle clips and inspect the worker's inherited dialogue preset."""
import json
from pathlib import Path
import unreal
from editor_toolset.toolsets.blueprint import BlueprintTools
from editor_toolset.toolsets.object import ObjectTools


WORKER = "/Game/Blueprints/Overworld/NPCs/BP_Worker_NPC"
ROOT = "/Game/Art/Characters/OfficeWorker/Flipbooks/"


def clips(action):
    return [{"refPath": ROOT + f"FB_OfficeWorker_{view}_{action}.FB_OfficeWorker_{view}_{action}"}
            for view in ("Front", "Back", "Left", "Left")]


def set_values(obj, values):
    schema = json.loads(ObjectTools.list_properties(obj))
    values = {(key if key in schema else key[0].lower() + key[1:]): value for key, value in values.items()}
    if not set(values).issubset(schema):
        raise RuntimeError(f"Unexpected properties on {obj}: {set(values) - set(schema)}")
    references = {name: value for name, value in values.items()
                  if isinstance(value, list) and value and isinstance(value[0], dict) and "refPath" in value[0]}
    ordinary = {name: value for name, value in values.items() if name not in references}
    if ordinary:
        ObjectTools.set_properties(obj, json.dumps(ordinary))
    for name, value in references.items():
        assets = [unreal.load_object(None, entry["refPath"]) for entry in value]
        if any(asset is None for asset in assets):
            raise RuntimeError("Missing animation reference in " + name)
        obj.set_editor_property(name, assets)


def run():
    blueprint = unreal.load_asset(WORKER)
    BlueprintTools.compile_blueprint(blueprint, warnings_as_errors=True)
    template = unreal.find_object(None, WORKER + ".BP_Worker_NPC_C:NPCDialogue_GEN_VARIABLE")
    if template is None:
        raise RuntimeError("Worker dialogue component template is missing")
    defaults = {"SleepyCloseByFacing": clips("SleepyClose"), "YawnByFacing": clips("Yawn"), "ConversationWasActive": False}
    set_values(BlueprintTools.get_default_object(blueprint), defaults)
    BlueprintTools.compile_blueprint(blueprint, warnings_as_errors=True)
    actors = [actor for actor in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
              if actor.get_actor_label() == "Worker_NPC"]
    if len(actors) != 1:
        raise RuntimeError("Expected exactly one already placed Worker_NPC")
    actor = actors[0]
    component = actor.get_component_by_class(unreal.load_class(None,
        "/Game/Blueprints/Overworld/Dialogue/BP_NPCDialogueComponent.BP_NPCDialogueComponent_C"))
    if component is None:
        raise RuntimeError("Placed worker did not inherit its dialogue component")
    set_values(actor, {name: value for name, value in defaults.items() if name != "ConversationWasActive"})
    # Actor property edits reconstruct its components. Resolve it again and
    # verify the child component's Class Defaults survive that reconstruction.
    component = actor.get_component_by_class(unreal.load_class(None,
        "/Game/Blueprints/Overworld/Dialogue/BP_NPCDialogueComponent.BP_NPCDialogueComponent_C"))
    observed = json.loads(ObjectTools.get_properties(component, ["messages", "neutralFlipbooks", "talkFlipbooks"]))
    assert len(observed["neutralFlipbooks"]) == len(observed["talkFlipbooks"]) == 4, observed
    if not unreal.EditorAssetLibrary.save_loaded_asset(blueprint, only_if_is_dirty=False):
        raise RuntimeError("Saving worker Blueprint failed")
    report = Path(unreal.Paths.project_dir()) / "../production/evidence/worker-dialogue-20261003/worker-defaults.json"
    report.write_text(json.dumps({"actor": actor.get_path_name(), "dialogue": observed, "idle": defaults,
        "transform_preserved": str(actor.get_actor_transform())}, indent=2))


run()
