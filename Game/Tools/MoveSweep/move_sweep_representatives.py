"""Picks the species and abilities that represent an interaction class of one move."""

from __future__ import annotations

from fractions import Fraction

from move_sweep_catalog import Catalog
from move_sweep_move_facts import MoveFacts
from move_sweep_rules import (ALL_RULES, FIELD_CHANGERS, MOLD_BREAKER, POISONPROOF_ABILITIES,
                              SLEEPLESS_ABILITIES, SYNCHRONIZED_STATUS)

# Contact abilities: attacker types and abilities that cannot receive their status.
_CONTACT_IMMUNITY = {
    "Ability.Static": ({"Electric"}, {"Ability.Limber"}),
    "Ability.PoisonPoint": ({"Poison", "Steel"}, {"Ability.Immunity"}),
    "Ability.FlameBody": ({"Fire"}, {"Ability.WaterVeil"}),
    "Ability.EffectSpore": ({"Grass", "Poison", "Steel", "Electric"},
                            {"Ability.Limber", "Ability.Immunity", "Ability.Insomnia", "Ability.VitalSpirit"}),
    "Ability.Aftermath": (set(), {"Ability.MagicGuard", "Ability.Damp"}),
    "Ability.LiquidOoze": (set(), {"Ability.MagicGuard"}),
}
_STATUS_IMMUNE_ABILITIES = {"Ability.Limber", "Ability.Immunity", "Ability.WaterVeil"}
# Attacker abilities that add an effect: target types and abilities that would stop it.
ADDED_EFFECT_IMMUNITY = {
    "target_poisoned": ({"Poison", "Steel"}, {"Ability.Immunity", "Ability.ShieldDust"}),
    "target_flinches": (set(), {"Ability.InnerFocus", "Ability.ShieldDust"}),
}
TYPE_STATUS_IMMUNITY = {
    "Condition.Burn": {"Fire"}, "Condition.Paralysis": {"Electric"}, "Condition.Freeze": {"Ice"},
    "Condition.Poison": {"Poison", "Steel"}, "Condition.Toxic": {"Poison", "Steel"},
}


def _attack(catalog: Catalog, species: str, move: MoveFacts) -> int:
    row = catalog.species[species]
    return row["BaseSpecialAttack"] if move.category == "Special" else row["BaseAttack"]


def _bulk(catalog: Catalog, species: str, move: MoveFacts) -> int:
    row = catalog.species[species]
    return row["BaseHP"] * (row["BaseDefense"] if move.against_defense else row["BaseSpecialDefense"])


class Representatives:
    """The battlers one move's cases use. Ordinary battlers never have an ability that interacts
    with the move, changes the field, or is listed in avoid."""

    def __init__(self, catalog: Catalog, move: MoveFacts, avoid: frozenset[str] = frozenset()):
        self.catalog = catalog
        self.move = move
        self.avoid = avoid | FIELD_CHANGERS | {MOLD_BREAKER}
        if move.needs_sleeping_target:
            self.avoid |= SLEEPLESS_ABILITIES
        if move.needs_poisoned_target:
            self.avoid |= POISONPROOF_ABILITIES
        rules = [r for r in ALL_RULES if r.subject.startswith("Ability.") and r.applies(move)]
        self.defender_abilities = {r.subject for r in rules if r.role == "defender"}
        self.attacker_abilities = {r.subject for r in rules if r.role == "attacker"}

    def neutral_ability(self, species: str, interacting: set[str]) -> str | None:
        for ability in self.catalog.species[species]["AbilityIds"]:
            if ability not in interacting and ability not in self.avoid:
                return ability
        return None

    def can_use(self, species: str) -> bool:
        """Whether the move works for this species (Burn Up needs a user of its type)."""
        return not self.move.needs_user_of_its_type or self.move.type in self.catalog.types(species)

    def side(self, species: str, ability: str) -> dict:
        return {"species": species, "ability": ability}

    def attacker(self, stab: bool) -> dict | None:
        candidates = []
        for species in sorted(self.catalog.species):
            ability = self.neutral_ability(species, self.attacker_abilities)
            if ability and self.can_use(species) and (self.move.type in self.catalog.types(species)) == stab:
                candidates.append((_attack(self.catalog, species, self.move), species, ability))
        if not candidates:
            return None
        candidates.sort()
        _, species, ability = candidates[len(candidates) // 2]  # median attacker: no extreme rolls
        return self.side(species, ability)

    def type_buckets(self) -> dict[Fraction, dict]:
        """Bulkiest neutral-ability defender for every type-effectiveness value the catalog covers."""
        best: dict[Fraction, tuple] = {}
        for species in sorted(self.catalog.species):
            ability = self.neutral_ability(species, self.defender_abilities)
            if not ability:
                continue
            key = self.effective(species)
            score = _bulk(self.catalog, species, self.move)
            if key not in best or score > best[key][0]:
                best[key] = (score, species, ability)
        return {key: self.side(s, a) for key, (_, s, a) in sorted(best.items())}

    def holder(self, ability: str, prefer, frail: bool = False) -> dict | None:
        """A species with the ability; bulkiest by default, frailest when a knockout must be possible."""
        holders = [s for s in sorted(self.catalog.species) if ability in self.catalog.species[s]["AbilityIds"]]
        if not holders:
            return None
        sign = 1 if frail else -1
        holders.sort(key=lambda s: (not prefer(s), sign * _bulk(self.catalog, s, self.move)))
        return self.side(holders[0], ability) if prefer(holders[0]) else None

    def frail_defender(self) -> dict | None:
        """Least bulky neutral-ability species the move hits at least neutrally (knockout checks)."""
        best = None
        for species in sorted(self.catalog.species):
            ability = self.neutral_ability(species, self.defender_abilities)
            if ability and self.effective(species) >= 1:
                score = _bulk(self.catalog, species, self.move)
                if best is None or score < best[0]:
                    best = (score, species, ability)
        return self.side(best[1], best[2]) if best else None

    def susceptible_attacker(self, contact_ability: str) -> dict | None:
        """Median-attack neutral attacker that the contact ability's status can affect."""
        immune_types, immune_abilities = _CONTACT_IMMUNITY.get(contact_ability, (set(), set()))
        if contact_ability == "Ability.Synchronize":
            passed = [c for c in SYNCHRONIZED_STATUS if self.move.applies_condition(c)]
            immune_types = set().union(*(TYPE_STATUS_IMMUNITY[c] for c in passed))
            immune_abilities = _STATUS_IMMUNE_ABILITIES
        candidates = []
        for species in sorted(self.catalog.species):
            if set(self.catalog.types(species)) & immune_types or not self.can_use(species):
                continue
            ability = self.neutral_ability(species, self.attacker_abilities | immune_abilities)
            if ability and ability not in immune_abilities:
                candidates.append((_attack(self.catalog, species, self.move), species, ability))
        if not candidates:
            return None
        candidates.sort()
        _, species, ability = candidates[len(candidates) // 2]
        return self.side(species, ability)

    def receptive_target(self, check: str) -> dict | None:
        """Bulkiest neutral target the attacker ability's added effect can land on."""
        immune_types, immune_abilities = ADDED_EFFECT_IMMUNITY[check]
        candidates = []
        for species in sorted(self.catalog.species):
            ability = self.neutral_ability(species, self.defender_abilities | immune_abilities)
            if ability and self.effective(species) > 0 and not set(self.catalog.types(species)) & immune_types:
                candidates.append((-_bulk(self.catalog, species, self.move), species, ability))
        return self.side(*min(candidates)[1:]) if candidates else None

    def effective(self, species: str) -> Fraction:
        """The move's type multiplier, with the rules of Freeze-Dry and Sheer Cold."""
        types = self.catalog.types(species)
        if "OneHitKnockOutFavorsOwnType" in self.move.damage_rules and self.move.type in types:
            return Fraction(0)
        result = self.catalog.effectiveness(self.move.type, species)
        if "SuperEffectiveAgainstWater" in self.move.damage_rules and "Water" in types:
            result *= 2 / self.catalog.type_chart.get((self.move.type, "Water"), Fraction(1))
        return result

    def effect_can_land(self, species: str) -> bool:
        """False when the species' type alone stops the move's target effects (powder, status types)."""
        types = set(self.catalog.types(species))
        if self.effective(species) == 0:
            return False
        if "Powder" in self.move.flags and "Grass" in types:
            return False
        effects = self.move.target_effects
        return not effects or any(
            e.kind != "ApplyCondition" or not (TYPE_STATUS_IMMUNITY.get(e.condition, set()) & types)
            for e in effects)
