"""Import existing default GIFs and register National Dex 51-150 field views.

Run in UnrealEditor-Cmd with -run=pythonscript. Set DEX_SPRITE_MODE=probe
to validate source/asset inventory without writing; set it to import to add
missing assets and update only DA_BattleFieldSprites.
"""

from __future__ import annotations

import json
import os
import re
import sys
from pathlib import Path

import unreal


PROJECT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())).resolve()
SOURCE = PROJECT / "Content/Art/GIF/generation-v/default"
PROVENANCE = PROJECT / "SourceData/Battle/dex_051_150_provenance.json"
CATALOG_PATH = "/Game/Art/Pokemon/DA_BattleFieldSprites"
MODE = os.environ.get("DEX_SPRITE_MODE", "probe")
sys.path.insert(0, str(PROJECT / "Content/Python"))
from pokemon_sprite_importer import import_pokemon_gif  # noqa: E402


def _key(value: str) -> str:
    return re.sub(r"[^a-z0-9]", "", value.casefold())


def _flipbook_path(species: str, view: str) -> str:
    return f"/Game/Art/Pokemon/{species}/{view}/FB_{species}_{view}_Idle"


def _inventory() -> list[tuple[str, Path, Path, bool]]:
    source = json.loads(PROVENANCE.read_text(encoding="utf-8"))
    species_ids = source["national_dex_species_ids"]
    if len(species_ids) != 100 or len(set(species_ids)) != 100:
        raise RuntimeError("Expected exactly 100 distinct National Dex 51-150 IDs")
    gifs: dict[tuple[str, str], Path] = {}
    for path in SOURCE.glob("*.gif"):
        match = re.fullmatch(r"(.+)_(front|back)\.gif", path.name, re.I)
        if match:
            key = (_key(match[1]), match[2].casefold())
            if key in gifs:
                raise RuntimeError(f"Ambiguous GIF source for {key}")
            gifs[key] = path
    result = []
    for species_id in species_ids:
        species = species_id.removeprefix("Species.")
        source_key = _key(species)
        front_gif = gifs.get((source_key, "front"))
        back_gif = gifs.get((source_key, "back"))
        front_exists = unreal.EditorAssetLibrary.does_asset_exist(_flipbook_path(species, "Front"))
        back_exists = unreal.EditorAssetLibrary.does_asset_exist(_flipbook_path(species, "Back"))
        if front_exists != back_exists:
            raise RuntimeError(f"Partial cooked sprite pair for {species}")
        if not front_exists and (front_gif is None or back_gif is None):
            raise RuntimeError(f"Missing local default GIF pair for uncooked {species}")
        result.append((species_id, front_gif, back_gif, front_exists))
    return result


def run() -> None:
    if MODE not in {"probe", "import"}:
        raise RuntimeError("DEX_SPRITE_MODE must be probe or import")
    entries = _inventory()
    catalog = unreal.EditorAssetLibrary.load_asset(CATALOG_PATH)
    if not isinstance(catalog, unreal.BattlePokemonFieldSpriteCatalog):
        raise RuntimeError(f"Missing typed sprite catalog: {CATALOG_PATH}")
    original = dict(catalog.get_editor_property("default_sprites"))
    unreal.log(f"Dex sprite preflight: {len(entries)} species, "
               f"{sum(existing for _, _, _, existing in entries)} cooked pairs, "
               f"{len(original)} existing mappings")
    if MODE == "probe":
        for species_id, _, _, cooked in entries:
            if not cooked:
                raise RuntimeError(f"Uncooked sprite pair remains: {species_id}")
            views = original.get(unreal.Name(species_id))
            if views is None:
                raise RuntimeError(f"Saved catalog omits {species_id}")
            for view in ("front", "back"):
                asset = views.get_editor_property(view)
                if not isinstance(asset, unreal.PaperFlipbook) or asset.get_num_frames() <= 1:
                    raise RuntimeError(f"Saved {species_id} {view} flipbook is invalid")
        unreal.log("Dex sprite saved catalog verification passed: 100 mapped animated pairs")
        return

    views = dict(original)
    imported = []
    for species_id, front_gif, back_gif, cooked in entries:
        species = species_id.removeprefix("Species.")
        if not cooked:
            for gif in (front_gif, back_gif):
                import_pokemon_gif(str(gif), replace_existing=False)
            imported.append(species_id)
        front = unreal.EditorAssetLibrary.load_asset(_flipbook_path(species, "Front"))
        back = unreal.EditorAssetLibrary.load_asset(_flipbook_path(species, "Back"))
        if not isinstance(front, unreal.PaperFlipbook) or not isinstance(back, unreal.PaperFlipbook):
            raise RuntimeError(f"Invalid imported flipbook pair for {species_id}")
        key = unreal.Name(species_id)
        existing = views.get(key)
        if existing is not None:
            if existing.get_editor_property("front") != front or existing.get_editor_property("back") != back:
                raise RuntimeError(f"Authored mapping conflicts with source assets: {species_id}")
        else:
            views[key] = unreal.BattlePokemonFieldSpriteViews(front=front, back=back)
    catalog.set_editor_property("default_sprites", views)
    if not unreal.EditorAssetLibrary.save_loaded_asset(catalog, only_if_is_dirty=False):
        raise RuntimeError("Could not save DA_BattleFieldSprites")
    result = {"species": len(entries), "imported_pairs": len(imported),
              "retained_pairs": len(entries) - len(imported),
              "catalog_mappings": len(views), "imported_species": imported}
    report_path = PROJECT / "Saved/AutomationReports/DexPart1/sprite-import-result.json"
    report_path.parent.mkdir(parents=True, exist_ok=True)
    report_path.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    unreal.log("Dex sprite import complete: " + json.dumps(result))


run()
