"""Convert the owner's placed professor Character and preserve authored placement."""
import json
from pathlib import Path

import unreal


BLUEPRINT = '/Game/Blueprints/Overworld/NPCs/BP_Professor_NPC'
REPORT = Path(unreal.Paths.project_dir()) / '../production/evidence/professor-integration-20261004/placement.json'


def capsule_settings(actor):
    capsule = actor.get_component_by_class(unreal.CapsuleComponent)
    return {'half_height': capsule.get_unscaled_capsule_half_height(),
            'radius': capsule.get_unscaled_capsule_radius(),
            'profile': str(capsule.get_collision_profile_name()),
            'enabled': str(capsule.get_collision_enabled())}


def transform_values(transform):
    return {'location': [transform.translation.x, transform.translation.y, transform.translation.z],
            'rotation': [transform.rotation.x, transform.rotation.y, transform.rotation.z, transform.rotation.w],
            'scale': [transform.scale3d.x, transform.scale3d.y, transform.scale3d.z]}


def run():
    assert not REPORT.exists(), 'Placement already completed.'
    subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    assert world.get_name() == 'StartTown'
    originals = [a for a in subsystem.get_all_level_actors() if a.get_actor_label() == 'Proffesor']
    assert len(originals) == 1 and originals[0].get_class() == unreal.Character.static_class()
    original = originals[0]
    transform, label, tags, folder = original.get_actor_transform(), original.get_actor_label(), list(original.tags), original.get_folder_path()
    original_path = original.get_path_name()
    capsule_before = capsule_settings(original)
    other_actors = {a.get_path_name(): {'transform': transform_values(a.get_actor_transform()), 'class': a.get_class().get_path_name(),
                                      'label': a.get_actor_label()} for a in subsystem.get_all_level_actors() if a != original}
    bp = unreal.load_asset(BLUEPRINT)
    assert bp is not None
    converted = subsystem.convert_actors([original], bp.generated_class(), '/Game/Art/Characters/Professor')
    assert len(converted) == 1
    professor = converted[0]
    professor.set_actor_label(label)
    professor.set_actor_transform(transform, False, False)
    professor.set_editor_property('tags', tags)
    professor.set_folder_path(folder)
    assert capsule_settings(professor) == capsule_before, capsule_settings(professor)
    assert transform_values(professor.get_actor_transform()) == transform_values(transform)
    sprite = professor.get_component_by_class(unreal.PaperFlipbookComponent)
    assert sprite is not None and sprite.get_name() == 'ProfessorSprite'
    # Use component transform setters to materialize the authored Blueprint preview.
    template = unreal.find_object(None, BLUEPRINT + '.BP_Professor_NPC_C:ProfessorSprite_GEN_VARIABLE')
    sprite.set_relative_location(template.get_editor_property('relative_location'), False, True)
    sprite.set_relative_rotation(template.get_editor_property('relative_rotation'), False, True)
    sprite.set_relative_scale3d(template.get_editor_property('relative_scale3d'))
    current = {a.get_path_name(): a for a in subsystem.get_all_level_actors()}
    for path, before in other_actors.items():
        assert path in current, path
        actor = current[path]
        assert transform_values(actor.get_actor_transform()) == before['transform'], path
        assert actor.get_class().get_path_name() == before['class'] and actor.get_actor_label() == before['label'], path
    assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
    subsystem.set_selected_level_actors([professor])
    REPORT.write_text(json.dumps({'original_actor': original_path, 'actor': professor.get_path_name(),
        'label': label, 'transform': transform_values(transform), 'capsule': capsule_before,
        'other_actor_count_preserved': len(other_actors), 'other_actors': other_actors,
        'sprite': sprite.get_path_name(), 'blueprint': BLUEPRINT}, indent=2))


run()
