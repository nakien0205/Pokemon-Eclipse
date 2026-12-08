"""Delete only backed-up obsolete overworld art with no surviving referencers."""
import hashlib
import json
from pathlib import Path
import unreal

ROOT = Path(unreal.Paths.project_dir()).parent.resolve()
REPORT = ROOT / 'production/evidence/player-replacement-20261011'


def run():
    before = json.loads((REPORT / 'before.json').read_text())
    recovery = json.loads((REPORT / 'recovery.json').read_text())
    backup = Path(recovery['backup'])
    classes = {'Texture2D', 'PaperSprite', 'PaperFlipbook'}
    old = [a['path'] for a in before['assets'] if a['class'] in classes
           and 'emerald' not in a['path'].lower()]
    packages = {p.split('.')[0] for p in old}
    blocked = {}
    for path in old:
        refs = set(unreal.EditorAssetLibrary.find_package_referencers_for_asset(path, True))
        outside = refs - packages
        if outside:
            blocked[path] = sorted(outside)
        relative = Path('Game/Content') / (path.split('.')[0].removeprefix('/Game/') + '.uasset')
        expected = recovery['hashes'][str(relative)]
        assert hashlib.sha256((backup / relative).read_bytes()).hexdigest() == expected, relative
    (REPORT / 'legacy-removal-preflight.json').write_text(json.dumps({'allowlist': old, 'blocked': blocked}, indent=2))
    assert not blocked, 'Surviving referencers; see legacy-removal-preflight.json'
    assets = [unreal.load_asset(path) for path in old]
    assert all(a is not None for a in assets)
    assert unreal.EditorAssetLibrary.delete_loaded_assets(assets), 'Unreal did not delete all legacy art'
    assert not any(unreal.EditorAssetLibrary.does_asset_exist(p) for p in old)
    old_pngs = sorted((ROOT / 'Game/Content/Art/trainer').rglob('*.png'))
    deleted_pngs = []
    for path in old_pngs:
        assert path.resolve().is_relative_to((ROOT / 'Game/Content/Art/trainer').resolve())
        relative = path.relative_to(ROOT)
        assert hashlib.sha256(path.read_bytes()).hexdigest() == recovery['hashes'][str(relative)]
        assert (backup / relative).is_file(), relative
        path.unlink()
        deleted_pngs.append(str(relative))
    (REPORT / 'legacy-removal.json').write_text(json.dumps({'assets': old, 'pngs': deleted_pngs,
                                                         'battle_placeholders': 'Preserved as requested'}, indent=2))
    unreal.log(f'Removed {len(old)} obsolete player art assets and {len(deleted_pngs)} PNGs.')


run()
