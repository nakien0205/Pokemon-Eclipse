"""Add a separately selectable placement anchor to the worker; no UI scaling inheritance."""
import json
from pathlib import Path
import unreal
from editor_toolset.toolsets.actor import ActorTools
from editor_toolset.toolsets.blueprint import BlueprintTools


def run():
    path = "/Game/Blueprints/Overworld/NPCs/BP_Worker_NPC"
    blueprint = unreal.load_asset(path)
    anchor = unreal.find_object(None, path + ".BP_Worker_NPC_C:TextboxAnchor_GEN_VARIABLE")
    if anchor is None:
        anchor = ActorTools.add_component(blueprint, unreal.SceneComponent.static_class(), "TextboxAnchor")
    anchor.set_editor_property("component_tags", [unreal.Name("TextboxAnchor")])
    anchor.set_relative_location(unreal.Vector(0, 0, 100), False, False)
    BlueprintTools.compile_blueprint(blueprint, warnings_as_errors=True)
    actors = [actor for actor in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
              if actor.get_actor_label() == "Worker_NPC"]
    assert len(actors) == 1
    actor = actors[0]
    components = actor.get_components_by_tag(unreal.SceneComponent, "TextboxAnchor")
    assert len(components) == 1
    components[0].set_relative_location(unreal.Vector(0, 0, 100), False, False)
    assert unreal.EditorAssetLibrary.save_loaded_asset(blueprint, only_if_is_dirty=False)
    report = Path(unreal.Paths.project_dir()) / "../production/evidence/worker-dialogue-20261003/textbox-anchor.json"
    report.write_text(json.dumps({"actor": actor.get_path_name(), "anchor": components[0].get_path_name(),
        "relative_location": str(components[0].get_editor_property("relative_location")), "world_location": str(components[0].get_world_location()),
        "actor_transform_preserved": str(actor.get_actor_transform()), "tag": "TextboxAnchor"}, indent=2))


run()
