"""Check old player bindings and preservation of the owner's current map edits."""
import json
from pathlib import Path
import re
import unreal
from editor_toolset.toolsets.asset import AssetTools
from editor_toolset.toolsets.object import ObjectTools

REPORT = Path(unreal.Paths.project_dir()).parent / 'production/evidence/player-replacement-20261011'


def properties(obj, names):
    ObjectTools.list_properties(obj)
    return json.loads(ObjectTools.get_properties(obj, names))


def run():
    undo = json.loads((REPORT / 'undo-bindings.json').read_text())
    bp = unreal.load_asset('/Game/Art/trainer/idle/BP_Trainer')
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
    player = next(a for a in actors if a.get_actor_label() == 'StartTownPlayer')
    expected = {k: v for k, v in undo['values'].items() if k != 'AuthoredSpriteScale'}
    for obj in (bp, player):
        assert properties(obj, list(expected)) == expected
    for obj in (unreal.get_default_object(bp.generated_class()), player):
        assert properties(obj.get_editor_property('sprite'), list(undo['sprite_values'])) == undo['sprite_values']
    current = {a.get_path_name(): [a.get_actor_label(), a.get_class().get_path_name(),
        re.sub(r'0x[0-9A-Fa-f]+', 'ADDRESS', str(a.get_actor_transform()))] for a in actors}
    assert current == undo['actors_before_undo'], 'Current actor transforms/identities changed'
    imported = json.loads((REPORT / 'import.json').read_text())
    packages = {p.split('.')[0] for p in imported['assets']}
    blocked = {}
    for path in imported['assets']:
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            refs = set(unreal.EditorAssetLibrary.find_package_referencers_for_asset(path, True))
            external = refs - packages
            if external:
                blocked[path] = sorted(external)
    dirty = [p.get_name() for p in unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages()]
    dirty += [p.get_name() for p in unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages()]
    result = {'status': 'PASS' if not blocked and not dirty else 'BLOCKED',
              'old_bindings_restored': True, 'owner_map_actor_count_preserved': len(current),
              'new_art_external_referencers': blocked, 'dirty_packages': dirty,
              'remaining_new_assets': [p for p in imported['assets'] if unreal.EditorAssetLibrary.does_asset_exist(p)],
              'PIE': 'NOT RUN'}
    (REPORT / 'undo-validation.json').write_text(json.dumps(result, indent=2))
    assert not blocked and not dirty, result
    unreal.log('Restored player validation PASS; current map changes preserved.')


run()
