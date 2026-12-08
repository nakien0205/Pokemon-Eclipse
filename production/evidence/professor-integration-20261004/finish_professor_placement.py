"""Finish the scoped save after conversion's preservation assertions passed."""
import json
from pathlib import Path
import unreal


def transform_values(transform):
    return {'location': [transform.translation.x, transform.translation.y, transform.translation.z],
            'rotation': [transform.rotation.x, transform.rotation.y, transform.rotation.z, transform.rotation.w],
            'scale': [transform.scale3d.x, transform.scale3d.y, transform.scale3d.z]}


def run():
    evidence = Path(unreal.Paths.project_dir()) / '../production/evidence/professor-integration-20261004'
    assert not (evidence / 'placement.json').exists()
    subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actors = subsystem.get_all_level_actors()
    matches = [a for a in actors if a.get_actor_label() == 'Proffesor']
    assert len(matches) == 1
    professor = matches[0]
    blueprint = '/Game/Blueprints/Overworld/NPCs/BP_Professor_NPC'
    assert professor.get_class().get_path_name() == blueprint + '.BP_Professor_NPC_C'
    transform = transform_values(professor.get_actor_transform())
    assert transform == {'location': [150, -1660, 368], 'rotation': [0, 0, 0, 1], 'scale': [1, 1, 1]}
    child = professor.get_component_by_class(unreal.ChildActorComponent).get_editor_property('child_actor')
    others = {a.get_path_name(): {'transform': transform_values(a.get_actor_transform()),
              'class': a.get_class().get_path_name(), 'label': a.get_actor_label()}
              for a in actors if a != professor and a != child}
    capsule = professor.get_component_by_class(unreal.CapsuleComponent)
    settings = {'half_height': capsule.get_unscaled_capsule_half_height(), 'radius': capsule.get_unscaled_capsule_radius(),
                'profile': str(capsule.get_collision_profile_name()), 'enabled': str(capsule.get_collision_enabled())}
    assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
    subsystem.set_selected_level_actors([professor])
    (evidence / 'placement.json').write_text(json.dumps({'original_actor': '/Game/Maps/Overworld/StartTown.StartTown:PersistentLevel.Character_1',
        'actor': professor.get_path_name(), 'label': professor.get_actor_label(), 'transform': transform,
        'capsule': settings, 'other_actors': others, 'other_actor_count_preserved': len(others),
        'sprite': professor.get_component_by_class(unreal.PaperFlipbookComponent).get_path_name(), 'blueprint': blueprint,
        'recovery_note': 'Initial conversion passed capsule, transform and all other actor preservation assertions, then failed at an unavailable mark_package_dirty call before saving. This script saves that existing converted instance without reconverting.'}, indent=2))


run()
