"""Undo the player art bindings while preserving current unsaved map edits."""
import json
from pathlib import Path
import re
import shutil
import unreal
from editor_toolset.toolsets.blueprint import BlueprintTools
from editor_toolset.toolsets.object import ObjectTools

ROOT = Path(unreal.Paths.project_dir()).parent.resolve()
REPORT = ROOT / 'production/evidence/player-replacement-20261011'


def properties(obj, values):
    ObjectTools.list_properties(obj)
    ObjectTools.set_properties(obj, json.dumps(values))


def actors_snapshot(actors):
    return {a.get_path_name(): [a.get_actor_label(), a.get_class().get_path_name(),
        re.sub(r'0x[0-9A-Fa-f]+', 'ADDRESS', str(a.get_actor_transform()))] for a in actors}


def run():
    assert not (REPORT / 'undo-bindings.json').exists(), 'Undo already applied.'
    level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    assert world.get_path_name() == '/Game/Maps/Overworld/StartTown.StartTown'
    editor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    before = actors_snapshot(editor.get_all_level_actors())
    player = next(a for a in editor.get_all_level_actors() if a.get_actor_label() == 'StartTownPlayer')
    bp = unreal.load_asset('/Game/Art/trainer/idle/BP_Trainer')
    # Save scoped current work first so the additional recovery copy includes
    # the owner's unsaved map edits, rather than an older disk version.
    assert level.save_current_level()
    assert unreal.EditorAssetLibrary.save_loaded_asset(bp, only_if_is_dirty=True)
    recovery = Path('C:/Users/phong/AppData/Local/Temp/Solarus-player-before-undo-20261011')
    recovery.mkdir(exist_ok=True)
    for relative in ('Game/Content/Maps/Overworld/StartTown.umap',
                     'Game/Content/Art/trainer/idle/BP_Trainer.uasset'):
        target = recovery / relative
        if not target.exists():
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(ROOT / relative, target)
    unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous(['/Game/Art/trainer'], True)
    values = {}
    for action in ('Idle', 'Walk', 'Run'):
        for slot, view in [('Down', 'front'), ('Up', 'back'), ('Side', 'side')]:
            folder = 'idle' if action == 'Idle' else view
            name = view + '_' + action.lower()
            path = f'/Game/Art/trainer/{folder}/{name}.{name}'
            assert unreal.load_asset(path) is not None, path
            values[action + slot + 'Flipbook'] = {'refPath': path}
    values.update({'WalkStrideDistance': 16, 'RunStrideDistance': 16})
    sprite_values = {'sourceFlipbook': values['IdleDownFlipbook'],
                     'relativeLocation': {'x': 0, 'y': 0, 'z': -130},
                     'relativeRotation': {'pitch': 0, 'yaw': 90, 'roll': 0},
                     'relativeScale3D': {'x': 0.16, 'y': 0.16, 'z': 0.16}}
    properties(bp, values)
    properties(unreal.get_default_object(bp.generated_class()).get_editor_property('sprite'), sprite_values)
    BlueprintTools.compile_blueprint(bp, warnings_as_errors=True)
    properties(player, values)
    properties(player.get_editor_property('sprite'), sprite_values)
    assert unreal.EditorAssetLibrary.save_loaded_asset(bp, only_if_is_dirty=False)
    assert level.save_current_level()
    assert actors_snapshot(editor.get_all_level_actors()) == before, 'Actor identities/transforms changed'
    imported = json.loads((REPORT / 'import.json').read_text())
    new_packages = {p.split('.')[0] for p in imported['assets']}
    blocked = {}
    for path in imported['assets']:
        refs = set(unreal.EditorAssetLibrary.find_package_referencers_for_asset(path, False))
        external = refs - new_packages
        if external:
            blocked[path] = sorted(external)
    dirty = [p.get_name() for p in unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages()]
    dirty += [p.get_name() for p in unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages()]
    (REPORT / 'undo-bindings.json').write_text(json.dumps({'values': values, 'sprite_values': sprite_values,
        'actors_before_undo': before, 'preserved_actor_count': len(before),
        'new_art_external_referencers': blocked, 'dirty_packages': dirty,
        'pre_undo_backup': str(recovery)}, indent=2))
    assert not blocked, blocked
    assert not dirty, dirty
    editor.set_selected_level_actors([player])
    unreal.log('Previous player restored; owner map changes preserved; all packages saved.')


run()
