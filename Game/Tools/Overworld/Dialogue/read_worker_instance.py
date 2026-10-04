"""Read the placed worker's component identity and animation defaults."""
import json
from pathlib import Path
import unreal
from editor_toolset.toolsets.object import ObjectTools


def run():
    actors = [actor for actor in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
              if actor.get_actor_label() == "Worker_NPC"]
    worker = actors[0]
    component = worker.get_component_by_class(unreal.load_class(None,
        "/Game/Blueprints/Overworld/Dialogue/BP_NPCDialogueComponent.BP_NPCDialogueComponent_C"))
    result = {"actor": worker.get_path_name(), "component": component.get_path_name(),
              "values": json.loads(ObjectTools.get_properties(component, ["messages", "neutralFlipbooks", "talkFlipbooks"]))}
    report = Path(unreal.Paths.project_dir()) / "../production/evidence/worker-dialogue-20261003/worker-instance-inspection.json"
    report.write_text(json.dumps(result, indent=2))


run()
