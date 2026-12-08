"""Import the approved native player poses and locomotion sheets as Paper2D art."""
import hashlib
import json
from pathlib import Path
import unreal

SOURCE = Path('C:/Users/phong/Downloads/Solaris/characters/player')
DEST = '/Game/Art/Characters/Player'
REPORT = Path(unreal.Paths.project_dir()).parent / 'production/evidence/player-replacement-20261011/import.json'
# Keep the old front silhouette's world height at the authored component scale.
PIXELS_PER_UNIT = 56.0 / 1143.0


def create(name, folder, cls, factory):
    assert not unreal.EditorAssetLibrary.does_asset_exist(folder + '/' + name), name
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, cls, factory)
    assert asset is not None, name
    return asset


def import_texture(source, name):
    task = unreal.AssetImportTask()
    task.set_editor_property('filename', str(source))
    task.set_editor_property('destination_path', DEST + '/Textures')
    task.set_editor_property('destination_name', name)
    task.set_editor_property('automated', True)
    task.set_editor_property('save', False)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = unreal.load_asset(DEST + '/Textures/' + name)
    assert texture is not None, name
    texture.set_editor_property('filter', unreal.TextureFilter.TF_NEAREST)
    texture.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    texture.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_PIXELS2D)
    return texture


def sprite(texture, prefix, frame, material):
    asset = create(f'S_{prefix}_{frame:02d}', DEST + '/Sprites', unreal.PaperSprite, unreal.PaperSpriteFactory())
    asset.set_editor_property('source_texture', texture)
    asset.set_editor_property('source_uv', unreal.Vector2D(frame * 64, 0))
    asset.set_editor_property('source_dimension', unreal.Vector2D(64, 64))
    asset.set_editor_property('pixels_per_unreal_unit', PIXELS_PER_UNIT)
    asset.set_editor_property('pivot_mode', unreal.SpritePivotMode.CUSTOM)
    asset.set_editor_property('custom_pivot_point', unreal.Vector2D(32, 60))
    asset.set_editor_property('sprite_collision_domain', unreal.SpriteCollisionMode.NONE)
    asset.set_editor_property('default_material', material)
    return asset


def run():
    assert not REPORT.exists(), 'Import already completed; inspect its report before resuming.'
    manifest = json.loads((SOURCE / 'animations/locomotion-v1/animation-manifest.json').read_text())
    specs = []
    for view in ('Front', 'Back', 'Left'):
        version = 'v3' if view == 'Front' else 'v1'
        pose = SOURCE / f'Player_{view}_64x64_{version}.png'
        assert hashlib.sha256(pose.read_bytes()).hexdigest() == manifest[view + '_anchor']['sha256']
        specs.append((view, 'Idle', pose, 1, 1.0, 1.0))
        for action in ('Walk', 'Run'):
            clip = manifest[view + '_' + action]
            sheet = SOURCE / f'animations/locomotion-v1/sheets/Player_{view}_{action}_64x64.png'
            specs.append((view, action, sheet, clip['frame_count'], 1000 / clip['frame_ms'], clip['cycle_ms'] / 1000))
    for view, action, source, count, fps, duration in specs:
        assert source.is_file(), source
        prefix = f'Player_{view}_{action}'
        paths = [f'{DEST}/Textures/T_{prefix}', f'{DEST}/Flipbooks/FB_{prefix}']
        paths += [f'{DEST}/Sprites/S_{prefix}_{i:02d}' for i in range(count)]
        assert not any(unreal.EditorAssetLibrary.does_asset_exist(p) for p in paths), prefix
    assets, clips, hashes = [], [], {}
    material = unreal.load_asset('/Paper2D/TranslucentUnlitSpriteMaterial')
    for view, action, source, count, fps, duration in specs:
        prefix = f'Player_{view}_{action}'
        texture = import_texture(source, 'T_' + prefix)
        sprites = [sprite(texture, prefix, i, material) for i in range(count)]
        flipbook = create('FB_' + prefix, DEST + '/Flipbooks', unreal.PaperFlipbook, unreal.PaperFlipbookFactory())
        keys = []
        for item in sprites:
            key = unreal.PaperFlipbookKeyFrame()
            key.set_editor_property('sprite', item)
            key.set_editor_property('frame_run', 1)
            keys.append(key)
        flipbook.set_editor_property('key_frames', keys)
        flipbook.set_editor_property('frames_per_second', fps)
        flipbook.set_editor_property('default_material', material)
        assert abs(flipbook.get_total_duration() - duration) < 0.00001
        assets.extend([texture, *sprites, flipbook])
        clips.append({'view': view, 'action': action, 'path': flipbook.get_path_name(),
                      'frames': count, 'fps': fps, 'duration': duration})
        hashes[str(source)] = hashlib.sha256(source.read_bytes()).hexdigest()
    for asset in assets:
        assert unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False), asset.get_path_name()
    REPORT.write_text(json.dumps({'assets': [a.get_path_name() for a in assets], 'clips': clips,
                                 'source_hashes': hashes, 'pixels_per_unit': PIXELS_PER_UNIT}, indent=2))
    unreal.log(f'Player art: saved {len(assets)} assets.')


run()
