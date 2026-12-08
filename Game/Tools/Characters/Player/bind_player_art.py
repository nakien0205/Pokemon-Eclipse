"""Replace only the existing overworld player's editable art bindings."""
import json
from pathlib import Path
import unreal
from editor_toolset.toolsets.blueprint import BlueprintTools
from editor_toolset.toolsets.object import ObjectTools

REPORT = Path(unreal.Paths.project_dir()).parent / 'production/evidence/player-replacement-20261011/bindings.json'
BP = unreal.load_asset('/Game/Art/trainer/idle/BP_Trainer')
ART = '/Game/Art/Characters/Player/Flipbooks'


def properties(obj, values):
    ObjectTools.list_properties(obj)
    ObjectTools.set_properties(obj, json.dumps(values))


def run():
    assert not REPORT.exists(), 'Bindings already applied; inspect saved report before resuming.'
    editor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    player = next(a for a in editor.get_all_level_actors() if a.get_actor_label() == 'StartTownPlayer')
    values = {}
    for action in ('Idle', 'Walk', 'Run'):
        for slot, view in [('Down', 'Front'), ('Up', 'Back'), ('Side', 'Left')]:
            name = f'FB_Player_{view}_{action}'
            asset = unreal.load_asset(f'{ART}/{name}')
            assert asset is not None, name
            values[action + slot + 'Flipbook'] = {'refPath': asset.get_path_name()}
    # Existing Graph scales play rate by velocity * cycle / stride distance.
    # Match the approved preview timing at the existing authored walk/run speeds.
    values['WalkStrideDistance'] = 80.0 * 0.64
    values['RunStrideDistance'] = 160.0 * 0.48
    properties(BP, values)
    sprite = unreal.get_default_object(BP.generated_class()).get_editor_property('sprite')
    preview = values['IdleDownFlipbook']
    location = {'x': 0, 'y': 0, 'z': -88}
    properties(sprite, {'sourceFlipbook': preview, 'relativeLocation': location})
    BlueprintTools.compile_blueprint(BP, warnings_as_errors=True)
    properties(player, values)
    properties(player.get_editor_property('sprite'), {'sourceFlipbook': preview, 'relativeLocation': location})
    assert unreal.EditorAssetLibrary.save_loaded_asset(BP, only_if_is_dirty=False)
    assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
    REPORT.write_text(json.dumps({'blueprint': BP.get_path_name(), 'player': player.get_path_name(),
                                 'values': values, 'sprite_location': location,
                                 'preview': preview, 'preserved': 'movement Graphs, inputs, capsule, actor transform, camera'}, indent=2))
    editor.set_selected_level_actors([player])
    unreal.log('Saved new player art bindings and StartTown preview.')


run()
