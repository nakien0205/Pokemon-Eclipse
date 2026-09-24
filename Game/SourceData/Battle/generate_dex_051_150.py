"""Rebuild the bounded USUM National Dex 051-150 source addition.

The editable Initial JSON remains the runtime source of truth. This script is a
one-time, repeatable extraction aid; it never changes the retained 54 rows.
"""

from __future__ import annotations

import csv
import copy
import hashlib
import io
import json
import re
import urllib.request
from collections import defaultdict
from pathlib import Path


COMMIT = "575291cdb197a7e3a320297be276c9de4ef8401a"
CSV_SHA256 = {
    "pokemon": "16c81c33188b0eac403aa2f759fcbe9e42c611f722d263f5b5a6a5bff9f8ce6b",
    "pokemon_species": "e66e2eeb25fd3836b0ebab6bf87bbf01960aa3c0555e2bac495fa8393c5e0c45",
    "pokemon_species_names": "820cde17074cdb1c2b0595c997fb8f998e773bd5da3bb525dec85703c86c5fd9",
    "pokemon_stats": "fa2c44263a3706468682fefc3e0b3c4f5487fe9febed7d4ebcd6939c34b16aa8",
    "pokemon_stats_past": "0a074d9581369c1df13d8d4f4015fd7215b896c5dfb58107f3b529f7156950d2",
    "pokemon_types": "f1fc4bfd657a034ea3bf6972423b10276424aa068577b304a78a08996425ba05",
    "pokemon_types_past": "02553c38e3871f99c7ed809b944066fea3f42ef6bccd4daba19274aca01fbff0",
    "types": "37f039c8d722f47d51ba1c5c5ecf9b7007235b1a9a1af2827645c777b70307c8",
    "pokemon_abilities": "4a79ee53d386a8ad3a89657483ddfd31594e05a5d52400fe131e5e4dfd7ec04a",
    "pokemon_abilities_past": "cc77c6d85f8323f5f52047d45671140309d19ec0eb0e5e610b68971dc9c64e02",
    "abilities": "74c3588ad48e08e54ff01f432899a4028c3e91508bbd53201df85e1f6b9e9ef3",
    "pokemon_moves": "22a807cef26891eeac0d0c900bd363e66baf421f7ee795bc7bc3e718f23b939e",
    "moves": "8aafd37bf78f19471495c05b201545180f50f0a08a2a2a844d69f9837dd39ac9",
}
SOURCE_DIR = Path(__file__).resolve().parent / "Initial"
PROVENANCE = Path(__file__).resolve().parent / "dex_051_150_provenance.json"
FAMILIES = ("species_forms", "abilities", "display_names", "move_learnsets")


def _rows(name: str) -> list[dict[str, str]]:
    url = (
        f"https://raw.githubusercontent.com/PokeAPI/pokeapi/{COMMIT}/"
        f"data/v2/csv/{name}.csv"
    )
    request = urllib.request.Request(url, headers={"User-Agent": "PokemonSolarus-DexPart1/1"})
    with urllib.request.urlopen(request, timeout=60) as response:
        raw = response.read()
    actual = hashlib.sha256(raw).hexdigest()
    if actual != CSV_SHA256[name]:
        raise ValueError(f"Pinned {name}.csv SHA-256 changed: {actual}")
    return list(csv.DictReader(io.StringIO(raw.decode("utf-8-sig"))))


def _pascal(identifier: str) -> str:
    return "".join(part.capitalize() for part in identifier.split("-"))


def _key(identifier: str) -> str:
    return re.sub(r"[^a-z0-9]", "", identifier.lower())


def _known_ids(rows: list[dict], prefix: str) -> dict[str, str]:
    result: dict[str, str] = {}
    for row in rows:
        value = row["Name"]
        if not value.startswith(prefix):
            continue
        key = _key(value[len(prefix):])
        if key in result and result[key] != value:
            raise ValueError(f"Ambiguous existing {prefix} spelling: {key}")
        result[key] = value
    return result


def _id(identifier: str, prefix: str, known: dict[str, str]) -> str:
    return known.get(_key(identifier), prefix + _pascal(identifier))


def _index(rows: list[dict[str, str]], field: str) -> dict[int, dict[str, str]]:
    result = {int(row[field]): row for row in rows}
    if len(result) != len(rows):
        raise ValueError(f"Duplicate {field} in pinned CSV")
    return result


def build_documents() -> tuple[dict[str, list[dict]], dict]:
    source = {family: json.loads((SOURCE_DIR / f"{family}.json").read_text(encoding="utf-8")) for family in FAMILIES}
    starting_counts = {family: len(source[family]) for family in FAMILIES}
    baseline_counts = {"species_forms": 54, "abilities": 30, "display_names": 54, "move_learnsets": 54}
    completed_counts = {"species_forms": 153, "abilities": 79, "display_names": 153, "move_learnsets": 153}
    completed_source = copy.deepcopy(source) if starting_counts == completed_counts else None
    if starting_counts not in (baseline_counts, completed_counts):
        raise ValueError("Part 1 requires the retained baseline or its exact completed bundle")
    if completed_source is not None:
        source = {family: rows[:baseline_counts[family]] for family, rows in source.items()}
    pokemon = _index(_rows("pokemon"), "id")
    species = _index(_rows("pokemon_species"), "id")
    species_names = {
        int(row["pokemon_species_id"]): row["name"]
        for row in _rows("pokemon_species_names") if row["local_language_id"] == "9"
    }
    stats = defaultdict(dict)
    for row in _rows("pokemon_stats"):
        stats[int(row["pokemon_id"])][int(row["stat_id"])] = int(row["base_stat"])
    types = defaultdict(dict)
    for row in _rows("pokemon_types"):
        types[int(row["pokemon_id"])][int(row["slot"])] = int(row["type_id"])
    if any(51 <= int(row["pokemon_id"]) <= 150 and int(row["generation_id"]) >= 7
           for name in ("pokemon_stats_past", "pokemon_types_past") for row in _rows(name)):
        raise ValueError("Gen 7 base stats/types differ from current CSV; extraction needs revision")
    type_names = {int(row["id"]): _pascal(row["identifier"]) for row in _rows("types")}
    ability_names = {int(row["id"]): row["identifier"] for row in _rows("abilities")}
    regular = defaultdict(dict)
    for row in _rows("pokemon_abilities"):
        if row["is_hidden"] == "0":
            regular[int(row["pokemon_id"])][int(row["slot"])] = int(row["ability_id"])
    past = defaultdict(list)
    for row in _rows("pokemon_abilities_past"):
        number = int(row["pokemon_id"])
        if 51 <= number <= 150 and row["is_hidden"] == "0" and int(row["generation_id"]) >= 7:
            past[(number, int(row["slot"]))].append(row)
    move_names = {int(row["id"]): row["identifier"] for row in _rows("moves")}
    acquisition = defaultdict(list)
    for source_order, row in enumerate(_rows("pokemon_moves")):
        number = int(row["pokemon_id"])
        if 51 <= number <= 150 and row["version_group_id"] == "18" and row["pokemon_move_method_id"] == "1":
            acquisition[number].append((int(row["level"]), int(row["order"] or 0), source_order, move_names[int(row["move_id"]) ]))

    known_species = _known_ids(source["species_forms"], "Species.")
    known_abilities = _known_ids(source["abilities"], "Ability.")
    known_moves: dict[str, str] = {}
    for learnset in source["move_learnsets"]:
        for family in ("LevelUpMoves", "EvolutionMoves"):
            for entry in learnset[family]:
                value = entry["MoveId"]
                key = _key(value[5:])
                if key in known_moves and known_moves[key] != value:
                    raise ValueError(f"Ambiguous Move ID spelling: {key}")
                known_moves[key] = value
    existing_by_species = {row["Name"]: row for row in source["species_forms"]}
    existing_learnsets = {row["SpeciesFormId"]: row for row in source["move_learnsets"]}
    existing_displays = {row["Name"]: row for row in source["display_names"]}
    if len(existing_by_species) != 54 or len(existing_learnsets) != 54 or len(existing_displays) != 54:
        raise ValueError("Retained source contains duplicate species/display/learnset IDs")

    added_abilities: dict[str, dict] = {}
    for number in range(51, 151):
        record = pokemon[number]
        if record["is_default"] != "1" or int(record["species_id"]) != number:
            raise ValueError(f"#{number} is not the default base form")
        identifier = record["identifier"]
        species_id = _id(identifier, "Species.", known_species)
        regular_ids = []
        for slot, current_ability in sorted(regular[number].items()):
            old = sorted(past[(number, slot)], key=lambda row: int(row["generation_id"]))
            ability_number = int(old[0]["ability_id"]) if old and old[0]["ability_id"] else (None if old else current_ability)
            if ability_number is not None:
                ability_id = _id(ability_names[ability_number], "Ability.", known_abilities)
                regular_ids.append(ability_id)
                if ability_id not in {row["Name"] for row in source["abilities"]}:
                    added_abilities[ability_id] = {"Name": ability_id}
        if not 1 <= len(regular_ids) <= 2 or len(set(regular_ids)) != len(regular_ids):
            raise ValueError(f"#{number} has invalid USUM regular abilities")
        kind = types[number]
        if set(kind) not in ({1}, {1, 2}) or set(stats[number]) != set(range(1, 7)):
            raise ValueError(f"#{number} is missing base types or stats")
        species_row = {
            "Name": species_id,
            "PrimaryType": type_names[kind[1]],
            "SecondaryType": type_names[kind[2]] if 2 in kind else "None",
            "BaseHP": stats[number][1],
            "BaseAttack": stats[number][2],
            "BaseDefense": stats[number][3],
            "BaseSpecialAttack": stats[number][4],
            "BaseSpecialDefense": stats[number][5],
            "BaseSpeed": stats[number][6],
            "CatchRate": int(species[number]["capture_rate"]),
            "AbilityIds": regular_ids,
        }
        display_row = {"Name": species_id, "DisplayName": species_names[number]}
        facts = acquisition[number]
        level_facts = sorted((fact for fact in facts if fact[0] > 0), key=lambda fact: (fact[0], fact[1], fact[2]))
        evo_facts = sorted((fact for fact in facts if fact[0] == 0), key=lambda fact: (fact[1], fact[2]))
        if not level_facts or any(level > 100 for level, *_ in level_facts):
            raise ValueError(f"#{number} has no valid USUM level-up facts")
        learnset_row = {
            "Name": f"Learnset.{species_id[8:]}.USUM",
            "SpeciesFormId": species_id,
            "RulesetId": "Ruleset.USUM",
            "LevelUpMoves": [
                {"Level": level, "Order": order, "MoveId": _id(move, "Move.", known_moves)}
                for order, (level, _, _, move) in enumerate(level_facts)
            ],
            "EvolutionMoves": [
                {"Order": order, "MoveId": _id(move, "Move.", known_moves)}
                for order, (_, _, _, move) in enumerate(evo_facts)
            ],
        }
        if species_id in existing_by_species:
            if (species_row != existing_by_species[species_id]
                    or display_row != existing_displays[species_id]
                    or learnset_row != existing_learnsets[species_id]):
                raise ValueError(f"Existing {species_id} conflicts with pinned USUM source")
            continue
        source["species_forms"].append(species_row)
        source["display_names"].append(display_row)
        source["move_learnsets"].append(learnset_row)

    source["abilities"].extend(added_abilities[key] for key in sorted(added_abilities))
    counts = {family: len(rows) for family, rows in source.items()}
    facts = {
        family: sum(len(row[family]) for row in source["move_learnsets"])
        for family in ("LevelUpMoves", "EvolutionMoves")
    }
    if counts != {"species_forms": 153, "abilities": 79, "display_names": 153, "move_learnsets": 153}:
        raise ValueError(f"Unexpected generated catalog counts: {counts}")
    if facts != {"LevelUpMoves": 2380, "EvolutionMoves": 40}:
        raise ValueError(f"Unexpected generated acquisition counts: {facts}")
    if completed_source is not None and source != completed_source:
        raise ValueError("Previously generated Part 1 rows differ from the pinned source")
    range_ids = {f"Species.{_pascal(pokemon[n]['identifier'])}" for n in range(51, 151)}
    actual_ids = {row["Name"] for row in source["species_forms"]}
    if len(range_ids) != 100 or not range_ids.issubset(actual_ids) or len(actual_ids) != 153:
        raise ValueError("The generated source does not cover exactly #51-150")
    provenance = {
        "source_repository": "https://github.com/PokeAPI/pokeapi",
        "source_commit": COMMIT,
        "version_group_id": 18,
        "move_method_id": 1,
        "evolution_level": 0,
        "national_dex_first": 51,
        "national_dex_last": 150,
        "national_dex_species_ids": [
            f"Species.{_pascal(pokemon[number]['identifier'])}"
            for number in range(51, 151)
        ],
        "regular_abilities_only": True,
        "csv_sha256": CSV_SHA256,
        "counts": counts,
        "acquisition_counts": facts,
    }
    return source, provenance


def main() -> None:
    documents, provenance = build_documents()
    rendered = {
        family: (json.dumps(documents[family], indent=2, ensure_ascii=False) + "\n").encode("utf-8")
        for family in FAMILIES
    }
    provenance["source_sha256"] = {
        family: hashlib.sha256(raw).hexdigest().upper() for family, raw in rendered.items()
    }
    # All source and overlap checks have completed before the first write.
    original = {family: (SOURCE_DIR / f"{family}.json").read_bytes() for family in FAMILIES}
    try:
        for family, raw in rendered.items():
            (SOURCE_DIR / f"{family}.json").write_bytes(raw)
        PROVENANCE.write_text(json.dumps(provenance, indent=2) + "\n", encoding="utf-8")
    except OSError:
        for family, raw in original.items():
            (SOURCE_DIR / f"{family}.json").write_bytes(raw)
        raise
    print(json.dumps({"counts": provenance["counts"], "acquisition_counts": provenance["acquisition_counts"],
                      "source_sha256": provenance["source_sha256"]}, indent=2))


if __name__ == "__main__":
    main()
