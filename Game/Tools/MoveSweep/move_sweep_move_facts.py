"""Derives the interaction-relevant facts of one authored move row."""

from __future__ import annotations

from dataclasses import dataclass
from fractions import Fraction

_TARGET = {"ResolvedTarget", "AllResolvedTargets"}
_FIXED_DAMAGE = {"FixedDamageAmount", "UserLevelDamage", "TargetCurrentHPFractionDamage", "OneHitKnockOut"}
_MAJOR_STATUS = {"Condition.Burn", "Condition.Paralysis", "Condition.Sleep", "Condition.Freeze",
                 "Condition.Poison", "Condition.Toxic"}


@dataclass(frozen=True)
class TargetEffect:
    """An effect the move applies to its target: a condition or a stat-stage change."""

    kind: str
    condition: str
    stat: str
    magnitude: int
    chance: Fraction


@dataclass(frozen=True)
class MoveFacts:
    id: str
    type: str
    category: str
    power: int
    accuracy: int
    always_hits: bool
    target_class: str
    flags: frozenset[str]
    effect_kinds: frozenset[str]
    target_effects: tuple[TargetEffect, ...]
    fixed_damage: bool
    one_hit_knockout: bool
    power_rule: str
    priority: int

    @property
    def damaging(self) -> bool:
        return self.category != "Status" and "Damage" in self.effect_kinds

    @property
    def formula_damage(self) -> bool:
        """Damage from the standard formula (so a damage calculator can predict it)."""
        return self.damaging and not self.fixed_damage and "MultiHit" not in self.effect_kinds

    @property
    def targets_opponent(self) -> bool:
        return self.target_class not in {"Self", "Field", "UserSide", "SelectedAlly"}

    @property
    def spread(self) -> bool:
        return self.target_class in {"FixedSpreadSet", "FixedOpponentSpreadSet"}

    @property
    def hits_ally(self) -> bool:
        return self.target_class == "FixedSpreadSet"

    @property
    def contact(self) -> bool:
        return "MakesContact" in self.flags

    @property
    def accuracy_checked(self) -> bool:
        return not self.always_hits and 0 < self.accuracy < 100

    @property
    def secondary(self) -> tuple[TargetEffect, ...]:
        """Chance-based target effects (the part Shield Dust and Serene Grace act on)."""
        return tuple(e for e in self.target_effects if e.chance < 1)

    def applies_condition(self, *conditions: str) -> bool:
        return any(e.kind == "ApplyCondition" and e.condition in conditions for e in self.target_effects)

    @property
    def applies_major_status(self) -> bool:
        return self.applies_condition(*_MAJOR_STATUS)

    def lowers_target_stat(self, stat: str | None = None) -> bool:
        return any(e.kind == "ModifyStatStage" and e.magnitude < 0 and (stat is None or e.stat == stat)
                   for e in self.target_effects)

    def has_effect(self, kind: str) -> bool:
        return kind in self.effect_kinds


def move_facts(row: dict) -> MoveFacts:
    target_effects = tuple(
        TargetEffect(e["Kind"], e["ConditionId"], e["Stat"], e["MagnitudeNumerator"],
                     Fraction(e["ChanceNumerator"], e["ChanceDenominator"]))
        for e in row["Effects"]
        if e["Target"] in _TARGET and e["Kind"] in {"ApplyCondition", "ModifyStatStage"})
    return MoveFacts(
        id=row["Name"], type=row["Type"], category=row["Category"], power=row["Power"],
        accuracy=row["Accuracy"], always_hits=row["bAlwaysHits"], target_class=row["TargetClass"],
        flags=frozenset(row["Flags"]),
        effect_kinds=frozenset(e["Kind"] for e in row["Effects"]),
        target_effects=target_effects,
        fixed_damage=any(set(e["Flags"]) & _FIXED_DAMAGE for e in row["Effects"]),
        power_rule=row.get("PowerRule", "None"),
        priority=row["Priority"],
        one_hit_knockout=any("OneHitKnockOut" in e["Flags"] for e in row["Effects"]),
    )
