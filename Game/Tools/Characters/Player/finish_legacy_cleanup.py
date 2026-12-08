"""Finish the verified legacy-art allowlist while Unreal Editor is closed."""
import hashlib
import json
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[4]
REPORT = ROOT / 'production/evidence/player-replacement-20261011'


def run():
    probe = subprocess.check_output(['powershell', '-NoProfile', '-Command',
        '(Get-Process UnrealEditor -ErrorAction SilentlyContinue | Measure-Object).Count'], text=True)
    assert probe.strip() == '0', 'Close the saved editor before removing cached legacy files.'
    preflight = json.loads((REPORT / 'legacy-removal-preflight.json').read_text())
    assert not preflight['blocked']
    recovery = json.loads((REPORT / 'recovery.json').read_text())
    backup = Path(recovery['backup'])
    scope = (ROOT / 'Game/Content/Art/trainer').resolve()
    paths = [ROOT / 'Game/Content' / (p.split('.')[0].removeprefix('/Game/') + '.uasset')
             for p in preflight['allowlist']]
    pngs = sorted(scope.rglob('*.png'))
    remaining = [p for p in paths if p.exists()]
    for path in [*remaining, *pngs]:
        assert path.resolve().is_relative_to(scope), path
        relative = path.relative_to(ROOT)
        expected = recovery['hashes'][str(relative)]
        assert hashlib.sha256(path.read_bytes()).hexdigest() == expected, relative
        assert hashlib.sha256((backup / relative).read_bytes()).hexdigest() == expected, relative
    for path in [*remaining, *pngs]:
        path.unlink()
    assert not any(p.exists() for p in paths)
    (REPORT / 'legacy-removal.json').write_text(json.dumps({
        'assets': preflight['allowlist'], 'pngs': [str(p.relative_to(ROOT)) for p in pngs],
        'editor_deleted_assets': len(paths) - len(remaining),
        'cached_textures_removed_with_editor_closed': len(remaining),
        'battle_placeholders': 'Preserved as requested'}, indent=2))
    print(f'Removed remaining {len(remaining)} legacy packages and {len(pngs)} PNGs.')


if __name__ == '__main__':
    run()
