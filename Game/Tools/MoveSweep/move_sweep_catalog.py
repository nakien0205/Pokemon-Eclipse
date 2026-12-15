"""Loads the battle catalog and the engine's implemented ability/item rules for the move sweep."""

from __future__ import annotations

import json
import re
from dataclasses import dataclass
from fractions import Fraction
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]
SOURCE = REPO / "Game" / "SourceData" / "Battle" / "Initial"
ENGINE_SOURCE = REPO / "Game" / "Source" / "PokemonSolarus" / "Private" / "Battle"

_ENGINE_ID = re.compile(r'TEXT\("((?:Ability|Item)\.[A-Za-z]+)"\)')


@dataclass(frozen=True)
class Catalog:
    """Read-only view of the authored battle data the planner chooses from."""

    moves: dict[str, dict]
    species: dict[str, dict]
    abilities: frozenset[str]
    items: dict[str, dict]
    type_chart: dict[tuple[str, str], Fraction]
    engine_rules: frozenset[str]

    def effectiveness(self, move_type: str, species_id: str) -> Fraction:
        """Type multiplier of move_type against the species' one or two types."""
        row = self.species[species_id]
        result = Fraction(1)
        for defending in (row["PrimaryType"], row.get("SecondaryType")):
            if defending and defending != "None":
                result *= self.type_chart.get((move_type, defending), Fraction(1))
        return result

    def types(self, species_id: str) -> tuple[str, ...]:
        row = self.species[species_id]
        return tuple(t for t in (row["PrimaryType"], row.get("SecondaryType")) if t and t != "None")

    def has_engine_rule(self, definition_id: str) -> bool:
        """True when engine C++ names this ability or item, so it has behavior beyond its name."""
        return definition_id in self.engine_rules


def _rows(path: Path) -> list[dict]:
    return json.loads(path.read_text(encoding="utf-8"))


def _type_chart(rows: list[dict]) -> dict[tuple[str, str], Fraction]:
    return {(row["Name"], entry["DefendingType"]): Fraction(entry["Numerator"], entry["Denominator"])
            for row in rows for entry in row["Entries"]}


def _engine_rules() -> frozenset[str]:
    found: set[str] = set()
    for path in ENGINE_SOURCE.glob("*.cpp"):
        found.update(_ENGINE_ID.findall(path.read_text(encoding="utf-8", errors="replace")))
    return frozenset(found)


def load_catalog(source: Path = SOURCE, moves_override: list[dict] | None = None) -> Catalog:
    """Loads the catalog; moves_override replaces moves.json (used for changed-move detection)."""
    moves = moves_override if moves_override is not None else _rows(source / "moves.json")
    return Catalog(
        moves={row["Name"]: row for row in moves},
        species={row["Name"]: row for row in _rows(source / "species_forms.json")},
        abilities=frozenset(row["Name"] for row in _rows(source / "abilities.json")),
        items={row["Name"]: row for row in _rows(source / "items.json") if row["Kind"] == "Held"},
        type_chart=_type_chart(_rows(source / "type_chart.json")),
        engine_rules=_engine_rules(),
    )
