# Sprite pipeline tools

Shared tooling for every hand-pixel character. Rules and method:
`docs/asset-pipeline/sprite-creation.md` and `sprite-animation.md`.

| File | Responsibility |
|---|---|
| `sprite_model.py` | The character definition contract and its loader |
| `sprite_checks.py` | The rules a character must pass |
| `sprite_render.py` | Exact export: frames, sheet, manifest, previews |
| `build_character.py` | Command line: check, then export if there are no errors |
| `measure_reference.py` | Recover the native pixel grid of an enlarged reference screenshot |
| `import_character.py` | Command line: import or verify a built character in the running editor |
| `import_character_art.py` | Editor-side script that builds or verifies the sprites and flipbooks |
| `reimport_sheet_texture.py` | Editor Python, run from the editor console: re-read an imported sheet after a redraw |
| `tests/test_sprite_checks.py` | One passing case and one failing case per rule |

Needs Pillow; `measure_reference.py` also needs NumPy.

```powershell
python Game/Tools/Characters/SpritePipeline/build_character.py <definition.py>
python Game/Tools/Characters/SpritePipeline/build_character.py <definition.py> --check-only
python Game/Tools/Characters/SpritePipeline/measure_reference.py <screenshot.png> --out <native.png>
python Game/Tools/Characters/SpritePipeline/import_character.py <out/NAME_sheet.json> [--verify-only]
python -m unittest discover -s Game/Tools/Characters/SpritePipeline/tests
```

A character is one definition file under `Game/Tools/Characters/<Character>/`.
The worked example is `Player/handpixel/author_mc_sprites.py`.

The import commands need Unreal Editor open outside PIE with its MCP server
running, and reuse `Game/Tools/Environment/StartTown/editor_rpc.py`.

Status 2026-11-15: `--verify-only` and `reimport_sheet_texture.py` have been
run against the live editor on the MC. A full write run of
`import_character.py` on a new character has not been done yet. Binding
flipbooks on the Blueprint is still a manual editor step.
