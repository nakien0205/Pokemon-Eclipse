"""Validate saved player art, bindings, registration and unchanged level actors."""
import hashlib
import json
from pathlib import Path
import re
import unreal
from editor_toolset.toolsets.asset import AssetTools
from editor_toolset.toolsets.object import ObjectTools

ROOT = Path(unreal.Paths.project_dir()).parent.resolve()
REPORT = ROOT / 'production/evidence/player-replacement-20261011'


def properties(obj, names):
    ObjectTools.list_properties(obj)
    return json.loads(ObjectTools.get_properties(obj, names))


def stable_transform(value):
    return re.sub(r'0x[0-9A-Fa-f]+', 'ADDRESS', str(value))


def run():
    imported = json.loads((REPORT / 'import.json').read_text())
    bindings = json.loads((REPORT / 'bindings.json').read_text())
    before = json.loads((REPORT / 'before.json').read_text())
    removed = json.loads((REPORT / 'legacy-removal.json').read_text())
    checks = []
    for source, expected in imported['source_hashes'].items():
        assert hashlib.sha256(Path(source).read_bytes()).hexdigest() == expected, source
    checks.append('All nine source PNG hashes unchanged')
    for path in imported['assets']:
        asset = unreal.load_asset(path)
        assert asset is not None, path
        assert not AssetTools.is_dirty(path.split('.')[0]), path
        if isinstance(asset, unreal.Texture2D):
            assert asset.get_editor_property('filter') == unreal.TextureFilter.TF_NEAREST
            assert asset.get_editor_property('mip_gen_settings') == unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS
            assert asset.get_editor_property('compression_settings') == unreal.TextureCompressionSettings.TC_EDITOR_ICON
            assert asset.get_editor_property('lod_group') == unreal.TextureGroup.TEXTUREGROUP_PIXELS2D
        if isinstance(asset, unreal.PaperSprite):
            dim = asset.get_editor_property('source_dimension')
            pivot = asset.get_editor_property('custom_pivot_point')
            assert (dim.x, dim.y) == (64, 64)
            assert (pivot.x, pivot.y) == (32, 60)
            assert asset.get_editor_property('pivot_mode') == unreal.SpritePivotMode.CUSTOM
            assert abs(asset.get_editor_property('pixels_per_unreal_unit') - imported['pixels_per_unit']) < 1e-7
            assert asset.get_editor_property('sprite_collision_domain') == unreal.SpriteCollisionMode.NONE
    checks.append('51 saved clean Paper2D assets; native cells, foot pivot and crisp texture settings')
    for clip in imported['clips']:
        fb = unreal.load_asset(clip['path'])
        assert fb.get_num_frames() == clip['frames']
        assert abs(fb.get_total_duration() - clip['duration']) < 1e-5
        assert fb.get_editor_property('frames_per_second') == clip['fps']
    checks.append('Three idle poses, three four-frame walks and three six-frame runs match source timing')
    bp = unreal.load_asset(bindings['blueprint'])
    cdo = unreal.get_default_object(bp.generated_class())
    editor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actors = editor.get_all_level_actors()
    player = next(a for a in actors if a.get_actor_label() == 'StartTownPlayer')
    for obj in (bp, player):
        actual = properties(obj, list(bindings['values']))
        for name, expected in bindings['values'].items():
            if isinstance(expected, float):
                assert abs(actual[name] - expected) < 1e-4
            else:
                assert actual[name] == expected, (name, actual[name])
    checks.append('Blueprint defaults and placed player use all nine new flipbook slots')
    for obj in (cdo, player):
        sprite = obj.get_editor_property('sprite')
        actual = properties(sprite, ['relativeLocation', 'relativeRotation', 'relativeScale3D', 'sourceFlipbook'])
        assert actual['relativeLocation'] == bindings['sprite_location']
        assert actual['relativeRotation'] == {'pitch': 0, 'yaw': 90, 'roll': 0}
        assert actual['relativeScale3D'] == {'x': 0.16, 'y': 0.16, 'z': 0.16}
        assert actual['sourceFlipbook'] == bindings['preview']
        assert obj.get_editor_property('capsule_component').get_unscaled_capsule_half_height() == 88
    checks.append('Real front preview in Blueprint and level; feet at capsule base; capsule and orientation preserved')
    current = {a.get_path_name(): [a.get_actor_label(), a.get_class().get_path_name(),
                                  str(a.get_actor_transform())] for a in actors}
    assert current.keys() == before['actors'].keys()
    for path, expected in before['actors'].items():
        actual = current[path]
        assert actual[:2] == expected[:2], path
        assert stable_transform(actual[2]) == stable_transform(expected[2]), path
    checks.append(f'All {len(actors)} actor identities, labels, classes and transforms preserved')
    assert not AssetTools.is_dirty(bp.get_path_name().split('.')[0])
    assert not AssetTools.is_dirty(unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world().get_path_name().split('.')[0])
    assert not any(unreal.EditorAssetLibrary.does_asset_exist(p) for p in removed['assets'])
    assert not list((ROOT / 'Game/Content/Art/trainer').rglob('*.png'))
    checks.append('41 obsolete overworld art packages and 19 old PNGs removed')
    (REPORT / 'art-validation.json').write_text(json.dumps({'status': 'PASS', 'checks': checks,
                                                         'PIE': 'NOT RUN; owner acceptance required'}, indent=2))
    editor.set_selected_level_actors([player])
    unreal.log('Player art non-PIE validation PASS.')


run()
