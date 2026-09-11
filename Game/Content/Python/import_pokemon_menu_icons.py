"""Import icon textures for the species authored in the current battle catalog.

Run inside Unreal Editor with:
    py "C:/.../Game/Content/Python/import_pokemon_menu_icons.py"

The game code resolves ``Species.Name`` as ``/Game/Art/PokemonIcon/name``.
This tool imports only catalogued species, leaves existing textures untouched,
and never changes the source PNG files.
"""

from __future__ import annotations

import json
import re
from pathlib import Path

import unreal


DESTINATION = "/Game/Art/PokemonIcon"
SPECIES_PREFIX = "Species."


def icon_name(species_form_id: str) -> str:
    """Convert an authored PascalCase species id to its kebab-case PNG stem."""
    definition_name = species_form_id.removeprefix(SPECIES_PREFIX)
    return re.sub(r"(?<!^)(?=[A-Z](?:[a-z]|$))", "-", definition_name).lower()


def source_species_ids(project_dir: Path) -> list[str]:
    source_path = project_dir / "SourceData/Battle/Initial/species_forms.json"
    entries = json.loads(source_path.read_text(encoding="utf-8"))
    return [entry["Name"] for entry in entries]


def import_menu_icons() -> list[str]:
    project_dir = Path(unreal.Paths.convert_relative_path_to_full(
        unreal.Paths.project_dir())).resolve()
    source_dir = project_dir / "Content/Art/Pokemon Icon"
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    imported: list[str] = []
    missing: list[str] = []

    for species_form_id in source_species_ids(project_dir):
        name = icon_name(species_form_id)
        source_png = source_dir / f"{name}.png"
        asset_path = f"{DESTINATION}/{name}"
        if not source_png.is_file():
            missing.append(f"{species_form_id}: {source_png.name}")
            continue
        if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
            continue
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", str(source_png))
        task.set_editor_property("destination_path", DESTINATION)
        task.set_editor_property("destination_name", name)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", False)
        task.set_editor_property("save", True)
        asset_tools.import_asset_tasks([task])
        if not unreal.EditorAssetLibrary.does_asset_exist(asset_path):
            missing.append(f"{species_form_id}: import did not create {asset_path}")
        else:
            imported.append(asset_path)

    if missing:
        raise RuntimeError("Pokemon menu icon import failed:\n" + "\n".join(missing))
    unreal.log(f"[PokemonMenuIcons] Imported {len(imported)} icon texture(s).")
    return imported


if __name__ == "__main__":
    import_menu_icons()
