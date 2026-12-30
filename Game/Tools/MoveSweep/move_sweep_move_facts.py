"""Derives the interaction-relevant facts of one authored move row."""

from __future__ import annotations

from dataclasses import dataclass
from fractions import Fraction

_TARGET = {"ResolvedTarget", "AllResolvedTargets"}
_FIXED_DAMAGE = {"FixedDamageAmount", "UserLevelDamage", "TargetCurrentHPFractionDamage", "OneHitKnockOut",
                 "ReturnsPhysicalDamage", "ReturnsSpecialDamage", "HPDifferenceDamage", "RandomUserLevelDamage",
                 "UserCurrentHPDamage"}
# Counter and Mirror Coat: their damage depends on the hit the user took.
_RETURNED_DAMAGE = {"ReturnsPhysicalDamage", "ReturnsSpecialDamage"}
_MAJOR_STATUS = {"Condition.Burn", "Condition.Paralysis", "Condition.Sleep", "Condition.Freeze",
                 "Condition.Poison", "Condition.Toxic"}
# Flags on the Damage effect that give the hit a rule of its own.
_DAMAGE_RULES = {"IgnoresTargetStages", "UsesTargetDefense", "LeavesTargetAtOneHP", "RequiresSleepingTarget",
                 "SuperEffectiveAgainstWater", "OneHitKnockOutFavorsOwnType", "RequiresSharedTypeWithUser"}
# The engine runner's pick for a RandomMajorStatus effect (its lowest draw).
_PICKED_MAJOR_STATUS = "Condition.Burn"
# Power of the roll the engine runner forces for a RandomMagnitude move.
FORCED_MAGNITUDE_POWER = 70
# Psywave's damage at the engine runner's level 50 and lowest roll (50%).
FORCED_RANDOM_LEVEL_DAMAGE = 25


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
    damage_rules: frozenset[str] = frozenset()
    boosts_on_knockout: bool = False
    use_rule: str = "None"
    crash_damage: bool = False
    returns_damage: bool = False
    hp_difference: bool = False
    random_level_damage: bool = False
    requires_poisoned_target: bool = False

    @property
    def needs_sleeping_target(self) -> bool:
        return "RequiresSleepingTarget" in self.damage_rules or self.applies_condition("Condition.Nightmare")

    @property
    def needs_sleeping_user(self) -> bool:
        """Snore fails unless the user is asleep."""
        return self.use_rule == "UserAsleep"

    @property
    def needs_poisoned_target(self) -> bool:
        """Venom Drench fails unless the target is poisoned or badly poisoned."""
        return self.requires_poisoned_target

    @property
    def needs_stockpile(self) -> bool:
        """Spit Up and Swallow fail without Stockpile layers."""
        return self.use_rule == "HasStockpile" or "StockpileHeal" in self.effect_kinds

    @property
    def needs_attacking_target(self) -> bool:
        """Sucker Punch fails unless the target is about to use a damaging move."""
        return self.use_rule == "TargetReadyingAttack"

    @property
    def needs_user_of_its_type(self) -> bool:
        """Burn Up fails for a user that does not have the move's type."""
        return "UserLosesMoveType" in self.effect_kinds

    @property
    def can_knock_out(self) -> bool:
        return self.damaging and "LeavesTargetAtOneHP" not in self.damage_rules and not self.hp_difference

    @property
    def user_faints(self) -> bool:
        """The user is gone after a hit, so nothing can show on it."""
        return bool(self.flags & {"UserFaintsOnUse", "UserFaintsOnHit"})

    @property
    def against_defense(self) -> bool:
        """The hit is calculated against Defense: every physical move, and Psyshock."""
        return self.category == "Physical" or "UsesTargetDefense" in self.damage_rules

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

    @property
    def only_freezes(self) -> bool:
        """The move's one major status is a freeze, which harsh sunlight prevents by itself."""
        statuses = {e.condition for e in self.target_effects if e.kind == "ApplyCondition"} & _MAJOR_STATUS
        return statuses == {"Condition.Freeze"}

    def lowers_target_stat(self, stat: str | None = None) -> bool:
        return any(e.kind == "ModifyStatStage" and e.magnitude < 0 and (stat is None or e.stat == stat)
                   for e in self.target_effects)

    def has_effect(self, kind: str) -> bool:
        return kind in self.effect_kinds


def _target_effect(effect: dict) -> TargetEffect:
    picked = effect["Kind"] == "RandomMajorStatus"
    return TargetEffect("ApplyCondition" if picked else effect["Kind"],
                        _PICKED_MAJOR_STATUS if picked else effect["ConditionId"],
                        effect["Stat"], effect["MagnitudeNumerator"],
                        Fraction(effect["ChanceNumerator"], effect["ChanceDenominator"]))


def move_facts(row: dict) -> MoveFacts:
    target_effects = tuple(
        _target_effect(e) for e in row["Effects"]
        if e["Target"] in _TARGET and e["Kind"] in {"ApplyCondition", "ModifyStatStage", "RandomMajorStatus"})
    return MoveFacts(
        id=row["Name"], type=row["Type"], category=row["Category"],
        power=FORCED_MAGNITUDE_POWER if row.get("PowerRule") == "RandomMagnitude" else row["Power"],
        accuracy=row["Accuracy"], always_hits=row["bAlwaysHits"], target_class=row["TargetClass"],
        flags=frozenset(row["Flags"]),
        effect_kinds=frozenset(e["Kind"] for e in row["Effects"]),
        target_effects=target_effects,
        fixed_damage=any(set(e["Flags"]) & _FIXED_DAMAGE for e in row["Effects"]),
        power_rule=row.get("PowerRule", "None"),
        priority=row["Priority"],
        damage_rules=frozenset(f for e in row["Effects"] if e["Kind"] == "Damage"
                               for f in e["Flags"] if f in _DAMAGE_RULES),
        boosts_on_knockout=any("OnlyIfTargetFainted" in e["Flags"] for e in row["Effects"]),
        use_rule=row.get("UseRule", "None"),
        crash_damage=any("OnMoveFailure" in e["Flags"] for e in row["Effects"]),
        returns_damage=any(set(e["Flags"]) & _RETURNED_DAMAGE for e in row["Effects"]),
        hp_difference=any("HPDifferenceDamage" in e["Flags"] for e in row["Effects"]),
        random_level_damage=any("RandomUserLevelDamage" in e["Flags"] for e in row["Effects"]),
        one_hit_knockout=any("OneHitKnockOut" in e["Flags"] for e in row["Effects"]),
        requires_poisoned_target=any("RequiresPoisonedTarget" in e["Flags"] for e in row["Effects"]),
    )
