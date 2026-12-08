"""Import current professor source pixels and manifest timing into Paper2D."""
import hashlib
import json
from itertools import groupby
from pathlib import Path

import unreal


SOURCE = Path('C:/Users/phong/Downloads/Solaris/characters/professor')
DESTINATION = '/Game/Art/Characters/Professor'
REPORT = Path(unreal.Paths.project_dir()) / '../production/evidence/professor-integration-20261004/import.json'


def create_asset(name, folder, asset_class, factory):
    path = folder + '/' + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        raise RuntimeError('Refusing to overwrite ' + path)
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, asset_class, factory)
    if asset is None:
        raise RuntimeError('Asset creation failed: ' + path)
    return asset


def import_texture(source, name):
    path = DESTINATION + '/Textures/' + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        raise RuntimeError('Refusing to overwrite ' + path)
    task = unreal.AssetImportTask()
    task.set_editor_property('filename', str(source))
    task.set_editor_property('destination_path', DESTINATION + '/Textures')
    task.set_editor_property('destination_name', name)
    task.set_editor_property('automated', True)
    task.set_editor_property('save', False)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = unreal.load_asset(path)
    if texture is None:
        raise RuntimeError('Texture import failed: ' + path)
    texture.set_editor_property('filter', unreal.TextureFilter.TF_NEAREST)
    texture.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    texture.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_PIXELS2D)
    return texture


def create_sprite(texture, name, frame):
    sprite = create_asset(name, DESTINATION + '/Sprites', unreal.PaperSprite, unreal.PaperSpriteFactory())
    sprite.set_editor_property('source_texture', texture)
    sprite.set_editor_property('source_uv', unreal.Vector2D(frame * 64, 0))
    sprite.set_editor_property('source_dimension', unreal.Vector2D(64, 64))
    sprite.set_editor_property('pixels_per_unreal_unit', 1.0)
    sprite.set_editor_property('pivot_mode', unreal.SpritePivotMode.BOTTOM_CENTER)
    sprite.set_editor_property('sprite_collision_domain', unreal.SpriteCollisionMode.NONE)
    sprite.set_editor_property('default_material', unreal.load_asset('/Paper2D/TranslucentUnlitSpriteMaterial'))
    return sprite


def create_flipbook(name, sprites, timeline, fps):
    flipbook = create_asset(name, DESTINATION + '/Flipbooks', unreal.PaperFlipbook, unreal.PaperFlipbookFactory())
    keys = []
    for index, ticks in groupby(timeline):
        key = unreal.PaperFlipbookKeyFrame()
        key.set_editor_property('sprite', sprites[index])
        key.set_editor_property('frame_run', sum(1 for _ in ticks))
        keys.append(key)
    flipbook.set_editor_property('key_frames', keys)
    flipbook.set_editor_property('frames_per_second', fps)
    flipbook.set_editor_property('default_material', unreal.load_asset('/Paper2D/TranslucentUnlitSpriteMaterial'))
    return flipbook


def run():
    manifest = json.loads((SOURCE / 'animations/animation-manifest.json').read_text())
    assert manifest['version'] == 'v4' and manifest['canvas'] == [64, 64]
    assert len(manifest['clips']) == 9
    source_hashes = {}
    for view, expected in manifest['anchor_sha256'].items():
        path = SOURCE / f'Professor_{view}_64x64_v1.png'
        actual = hashlib.sha256(path.read_bytes()).hexdigest()
        assert actual == expected, (view, actual, expected)
        source_hashes[str(path)] = actual
    specs = [(view, 'Neutral', SOURCE / f'Professor_{view}_64x64_v1.png', 1, [0], 0.1)
             for view in ('Front', 'Back', 'Left')]
    for clip in manifest['clips']:
        view, action = clip['view'], clip['action']
        folder = SOURCE / clip['folder']
        specs.append((view, action, folder / f'Professor_{view}_{action}_Sheet_64x64.png',
                      clip['keyframes'], clip['timeline_keyframes'], clip['duration_seconds']))
        if clip['effect_folder']:
            specs.append((view, 'RainbowNotes', folder / clip['effect_folder'] /
                          f'Professor_{view}_RainbowNotes_Sheet_64x64.png', 100, list(range(100)), 10.0))
    # Preflight the complete destination before creating any asset.
    for view, action, sheet, count, timeline, duration in specs:
        assert sheet.is_file(), sheet
        assert len(timeline) / manifest['fps'] == duration
        source_hashes[str(sheet)] = hashlib.sha256(sheet.read_bytes()).hexdigest()
        prefix = f'Professor_{view}_{action}'
        paths = [f'{DESTINATION}/Textures/T_{prefix}', f'{DESTINATION}/Flipbooks/FB_{prefix}']
        paths += [f'{DESTINATION}/Sprites/S_{prefix}_{i:02d}' for i in range(count)]
        assert not any(unreal.EditorAssetLibrary.does_asset_exist(p) for p in paths), prefix
    assets, flipbooks = [], []
    for view, action, sheet, count, timeline, duration in specs:
        prefix = f'Professor_{view}_{action}'
        texture = import_texture(sheet, 'T_' + prefix)
        sprites = [create_sprite(texture, f'S_{prefix}_{i:02d}', i) for i in range(count)]
        flipbook = create_flipbook('FB_' + prefix, sprites, timeline, manifest['fps'])
        assert abs(flipbook.get_total_duration() - duration) < 0.00001
        assets.extend([texture, *sprites, flipbook])
        flipbooks.append({'view': view, 'action': action, 'path': flipbook.get_path_name(),
                         'timeline': timeline, 'duration': flipbook.get_total_duration()})
    for asset in assets:
        assert unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False), asset.get_path_name()
    REPORT.write_text(json.dumps({'version': manifest['version'], 'source_hashes': source_hashes,
                                 'assets': [a.get_path_name() for a in assets], 'flipbooks': flipbooks}, indent=2))
    unreal.log(f'Professor import saved {len(assets)} assets.')


run()
