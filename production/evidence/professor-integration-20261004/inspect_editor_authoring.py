"""Read the editor APIs and the placed Character without starting gameplay."""
import inspect
import json
from pathlib import Path
import unreal
from editor_toolset.toolsets.blueprint import BlueprintTools


def run():
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
    professor = next(a for a in actors if a.get_actor_label() == 'Proffesor')
    worker = next(a for a in actors if a.get_actor_label() == 'Worker_NPC')
    result = {
        'create_blueprint_tool': BlueprintTools.create.__doc__,
        'blueprint_editor_methods': [n for n in dir(unreal.BlueprintEditorLibrary) if 'actor' in n or 'blueprint' in n],
        'editor_level_methods': [n for n in dir(unreal.EditorLevelLibrary) if 'blueprint' in n or 'convert' in n or 'replace' in n],
        'subobject_methods': [n for n in dir(unreal.SubobjectDataSubsystem) if 'blueprint' in n],
        'actor_subsystem_methods': [n for n in dir(unreal.EditorActorSubsystem) if 'convert' in n or 'replace' in n],
        'conversion_doc': unreal.EditorActorSubsystem.convert_actors.__doc__,
        'sprite_methods': {n: getattr(unreal.PaperFlipbookComponent, n).__doc__ for n in ['set_playback_position_in_frames', 'set_hidden_in_game']},
        'professor': {'path': professor.get_path_name(), 'label': professor.get_actor_label(),
            'transform': str(professor.get_actor_transform()), 'tags': [str(t) for t in professor.tags],
            'folder': str(professor.get_folder_path())},
        'worker_sprite': {'location': str(worker.get_component_by_class(unreal.PaperFlipbookComponent).get_editor_property('relative_location')),
            'rotation': str(worker.get_component_by_class(unreal.PaperFlipbookComponent).get_editor_property('relative_rotation')),
            'scale': str(worker.get_component_by_class(unreal.PaperFlipbookComponent).get_editor_property('relative_scale3d'))},
    }
    output = Path(unreal.Paths.project_dir()) / '../production/evidence/professor-integration-20261004/editor-authoring-apis.json'
    output.write_text(json.dumps(result, indent=2))


run()
