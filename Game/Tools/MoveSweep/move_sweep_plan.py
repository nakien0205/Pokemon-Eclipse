"""Plans the interaction sweep for one or more moves: one representative case per interaction class.

Usage:
  python move_sweep_plan.py Move.Earthquake [Move.Surf ...]   plan named moves
  python move_sweep_plan.py --changed                          plan moves added/changed since git HEAD
  python move_sweep_plan.py --all                              plan every move
Options: --out DIR (default: Game/Tools/MoveSweep/out), --summary (print a readable plan)
"""

from __future__ import annotations

import argparse
import json
import subprocess
import sys
from fractions import Fraction
from pathlib import Path

from move_sweep_catalog import REPO, Catalog, load_catalog
from move_sweep_move_facts import MoveFacts, move_facts
from move_sweep_rules import (ALL_RULES, BLIND_SPOTS, CURE_ABILITIES, FIELD_CHANGERS, MOLD_BREAKER,
                              NEUTRAL_ABILITIES, NEUTRAL_ITEMS,
                              SYNCHRONIZED_STATUS, Rule)

DEFAULT_OUT = Path(__file__).resolve().parent / "out"
INVARIANTS = (
    "battle resolves without error or stall",
    "HP stays within 0..max for every battler",
    "PP spent is 1 (2 against Pressure) and never negative",
    "stat stages stay within -6..+6",
    "running the same case twice gives an identical event log",
)
# The target sets these up with a faster move on turn 1, before the player's move.
_SETUP_MOVES = {
    "Condition.Substitute": "Move.Substitute", "Condition.FlySemiInvulnerable": "Move.Fly",
    "Condition.DigSemiInvulnerable": "Move.Dig", "Condition.DiveSemiInvulnerable": "Move.Dive",
    "Condition.Minimize": "Move.Minimize", "Condition.Reflect": "Move.Reflect",
    "Condition.LightScreen": "Move.LightScreen", "Condition.Sun": "Move.SunnyDay",
    "Condition.Rain": "Move.RainDance", "Condition.Sandstorm": "Move.Sandstorm",
    "Condition.Hail": "Move.Hail",
    "Condition.GrassyTerrain": "Move.GrassyTerrain",
    "Condition.ElectricTerrain": "Move.ElectricTerrain", "Condition.PsychicTerrain": "Move.PsychicTerrain",
    "Condition.MistyTerrain": "Move.MistyTerrain",
}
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
# Checks whose expected result is something happening to the attacker.
_ATTACKER_CHECKS = {"attacker_affected", "attacker_loses_hp", "attacker_hurt_by_knockout", "status_passed_back"}
# Attacker abilities that add an effect: target types and abilities that would stop it.
_ADDED_EFFECT_IMMUNITY = {
    "target_poisoned": ({"Poison", "Steel"}, {"Ability.Immunity", "Ability.ShieldDust"}),
    "target_flinches": (set(), {"Ability.InnerFocus", "Ability.ShieldDust"}),
}
_TYPE_STATUS_IMMUNITY = {
    "Condition.Burn": {"Fire"}, "Condition.Paralysis": {"Electric"}, "Condition.Freeze": {"Ice"},
    "Condition.Poison": {"Poison", "Steel"}, "Condition.Toxic": {"Poison", "Steel"},
}


def engine_setup(setup: dict, roll: str, idle_move: str = "Move.Harden") -> dict:
    """Translates a case's setup into what the engine runner does: sides' extras, setup move, dice."""
    setup_condition = next((setup[k] for k in ("defender_condition", "defender_side", "weather", "terrain")
                            if k in setup), None)
    opponent_move = setup.get("opponent_move") or _SETUP_MOVES.get(setup_condition, idle_move)
    return {
        "format": setup.get("format", "Single"),
        "opponent_move": opponent_move,
        "opponent_first": setup_condition is not None,
        "attacker_item": setup.get("attacker_item", ""),
        "defender_item": setup.get("defender_item", ""),
        "attacker_stages": setup.get("attacker_stages", {}),
        "defender_stages": setup.get("defender_stages", {}),
        "attacker_status": setup.get("attacker_status", ""),
        "defender_status": setup.get("defender_status", ""),
        "attacker_hp_divisor": 3 if setup.get("attacker_hp") == "1/3" else 0,
        "critical": bool(setup.get("critical")),
        "damage_roll": roll,
        "secondary": setup.get("secondary", "miss"),
        "accuracy": setup.get("accuracy", "hit"),
        "opponent_reserve": bool(setup.get("opponent_reserve")),
    }


def _attack(catalog: Catalog, species: str, move: MoveFacts) -> int:
    row = catalog.species[species]
    return row["BaseSpecialAttack"] if move.category == "Special" else row["BaseAttack"]


def _bulk(catalog: Catalog, species: str, move: MoveFacts) -> int:
    row = catalog.species[species]
    return row["BaseHP"] * (row["BaseSpecialDefense"] if move.category == "Special" else row["BaseDefense"])


class _Planner:
    def __init__(self, catalog: Catalog, move: MoveFacts):
        self.catalog = catalog
        self.move = move
        self.rules = [r for r in ALL_RULES if r.applies(move)]
        self.defender_abilities = {r.subject for r in self.rules if r.role == "defender" and r.subject.startswith("Ability.")}
        self.attacker_abilities = {r.subject for r in self.rules if r.role == "attacker" and r.subject.startswith("Ability.")}
        self.cases: list[dict] = []
        self.skipped: list[dict] = []

    # -- representatives -------------------------------------------------------------------
    def _neutral_ability(self, species: str, interacting: set[str]) -> str | None:
        for ability in self.catalog.species[species]["AbilityIds"]:
            if ability not in interacting and ability != MOLD_BREAKER and ability not in FIELD_CHANGERS:
                return ability
        return None

    def _side(self, species: str, ability: str) -> dict:
        return {"species": species, "ability": ability}

    def _pick_attacker(self, stab: bool) -> dict | None:
        candidates = []
        for species in sorted(self.catalog.species):
            ability = self._neutral_ability(species, self.attacker_abilities)
            if ability and (self.move.type in self.catalog.types(species)) == stab:
                candidates.append((_attack(self.catalog, species, self.move), species, ability))
        if not candidates:
            return None
        candidates.sort()
        _, species, ability = candidates[len(candidates) // 2]  # median attacker: no extreme rolls
        return self._side(species, ability)

    def _type_buckets(self) -> dict[Fraction, dict]:
        """Bulkiest neutral-ability defender for every type-effectiveness value the catalog covers."""
        best: dict[Fraction, tuple] = {}
        for species in sorted(self.catalog.species):
            ability = self._neutral_ability(species, self.defender_abilities)
            if not ability:
                continue
            key = self.catalog.effectiveness(self.move.type, species)
            score = _bulk(self.catalog, species, self.move)
            if key not in best or score > best[key][0]:
                best[key] = (score, species, ability)
        return {key: self._side(s, a) for key, (_, s, a) in sorted(best.items())}

    def _holder(self, ability: str, prefer, frail: bool = False) -> dict | None:
        """A species with the ability; bulkiest by default, frailest when a knockout must be possible."""
        holders = [s for s in sorted(self.catalog.species) if ability in self.catalog.species[s]["AbilityIds"]]
        if not holders:
            return None
        sign = 1 if frail else -1
        holders.sort(key=lambda s: (not prefer(s), sign * _bulk(self.catalog, s, self.move)))
        return self._side(holders[0], ability) if prefer(holders[0]) else None

    def _frail_defender(self) -> dict | None:
        """Least bulky neutral-ability species the move hits at least neutrally (knockout checks)."""
        best = None
        for species in sorted(self.catalog.species):
            ability = self._neutral_ability(species, self.defender_abilities)
            if ability and self._effective(species) >= 1:
                score = _bulk(self.catalog, species, self.move)
                if best is None or score < best[0]:
                    best = (score, species, ability)
        return self._side(best[1], best[2]) if best else None

    def _susceptible_attacker(self, contact_ability: str) -> dict | None:
        """Median-attack neutral attacker that the contact ability's status can affect."""
        immune_types, immune_abilities = _CONTACT_IMMUNITY.get(contact_ability, (set(), set()))
        if contact_ability == "Ability.Synchronize":
            passed = [c for c in SYNCHRONIZED_STATUS if self.move.applies_condition(c)]
            immune_types = set().union(*(_TYPE_STATUS_IMMUNITY[c] for c in passed))
            immune_abilities = _STATUS_IMMUNE_ABILITIES
        candidates = []
        for species in sorted(self.catalog.species):
            if set(self.catalog.types(species)) & immune_types:
                continue
            ability = self._neutral_ability(species, self.attacker_abilities | immune_abilities)
            if ability and ability not in immune_abilities:
                candidates.append((_attack(self.catalog, species, self.move), species, ability))
        if not candidates:
            return None
        candidates.sort()
        _, species, ability = candidates[len(candidates) // 2]
        return self._side(species, ability)

    def _receptive_target(self, check: str) -> dict | None:
        """Bulkiest neutral target the attacker ability's added effect can land on."""
        immune_types, immune_abilities = _ADDED_EFFECT_IMMUNITY[check]
        candidates = []
        for species in sorted(self.catalog.species):
            ability = self._neutral_ability(species, self.defender_abilities | immune_abilities)
            if ability and self._effective(species) > 0 and not set(self.catalog.types(species)) & immune_types:
                candidates.append((-_bulk(self.catalog, species, self.move), species, ability))
        return self._side(*min(candidates)[1:]) if candidates else None

    # -- cases -------------------------------------------------------------------------------
    def _add(self, class_id: str, check: str, note: str, attacker: dict, defender: dict,
             setup: dict | None = None, subject: str = "", rolls: tuple[str, ...] | None = None):
        engine_rule = True
        if subject.startswith(("Ability.", "Item.")):
            engine_rule = self.catalog.has_engine_rule(subject)
        if check == "damage" and not self.move.damaging:
            check = "effect_applied"
        if rolls is None:
            rolls = ("min", "max") if check == "damage" and self.move.formula_damage else ("max",)
        for roll in rolls:
            self.cases.append({
                "id": f"{self.move.id}|{class_id}|{roll}",
                "class": class_id, "check": check, "note": note,
                "attacker": attacker, "defender": defender,
                "setup": dict(setup or {}), "roll": roll,
                "engine": engine_setup(setup or {}, roll, self._idle_move()),
                "engine_rule": engine_rule, "subject": subject,
            })

    def _idle_move(self) -> str:
        """The opponent's do-nothing move. Agility when Harden would change the result: it hides a
        Defense drop, and it comes before a negative-priority move strikes."""
        harden_matters = self.move.lowers_target_stat("Defense") or self.move.priority < 0
        return "Move.Agility" if harden_matters else "Move.Harden"

    def _effect_can_land(self, species: str) -> bool:
        """False when the species' type alone stops the move's target effects (powder, status types)."""
        types = set(self.catalog.types(species))
        if self._effective(species) == 0:
            return False
        if "Powder" in self.move.flags and "Grass" in types:
            return False
        effects = self.move.target_effects
        return not effects or any(
            e.kind != "ApplyCondition" or not (_TYPE_STATUS_IMMUNITY.get(e.condition, set()) & types)
            for e in effects)

    def _skip(self, class_id: str, reason: str):
        self.skipped.append({"class": class_id, "reason": reason})

    def build(self) -> None:
        move = self.move
        stab = self._pick_attacker(True)
        attacker = stab or self._pick_attacker(False)
        if "PoisonTypeUserBypassesSemiInvulnerabilityAndAccuracy" in move.flags:
            attacker = self._pick_attacker(False) or attacker  # a Poison user would never miss
        buckets = self._type_buckets()
        defender = buckets.get(Fraction(1)) or next(iter(buckets.values()))

        if move.damaging:
            for key, rep in buckets.items():
                check = "immune" if key == 0 else "damage"
                self._add(f"type.x{float(key):g}", check, f"Type effectiveness {float(key):g}x.", attacker, rep)
            other = self._pick_attacker(False) if stab else None
            if other:
                self._add("attacker.no_stab", "damage", "A non-STAB user of the move.", other, defender)
        else:
            self._add("baseline", "effect_applied", "The move's effect lands on an ordinary target.",
                      attacker, defender, {"secondary": "hit"})
            if "RespectsTypeImmunity" in move.flags and Fraction(0) in buckets:
                self._add("type.x0", "immune", "The move respects type immunity.", attacker, buckets[Fraction(0)])
            for condition, immune_types in _TYPE_STATUS_IMMUNITY.items():
                if move.applies_condition(condition):
                    rep = next((self._side(s, a) for s in sorted(self.catalog.species)
                                if set(self.catalog.types(s)) & immune_types
                                and (a := self._neutral_ability(s, self.defender_abilities))), None)
                    if rep:
                        self._add(f"type.status_immune.{condition.split('.')[1]}", "status_blocked",
                                  f"{'/'.join(sorted(immune_types))} types are immune to {condition}.",
                                  attacker, rep, {"secondary": "hit"})

        if move.secondary:
            self._add("secondary.hit", "damage" if move.damaging else "effect_applied",
                      "Forced secondary roll succeeds: the effect lands.", attacker, defender,
                      {"secondary": "hit"}, rolls=("max",))
            self._add("secondary.miss", "damage" if move.damaging else "effect_applied",
                      "Forced secondary roll fails: no effect.", attacker, defender,
                      {"secondary": "miss"}, rolls=("max",))
        if move.accuracy_checked:
            self._add("accuracy.miss", "misses", "Forced accuracy roll fails.", attacker, defender,
                      {"accuracy": "miss"})

        for rule in self.rules:
            self._add_rule(rule, attacker, defender, buckets)

    def _effective(self, species: str) -> Fraction:
        return self.catalog.effectiveness(self.move.type, species)

    def _add_rule(self, rule: Rule, attacker: dict, defender: dict, buckets: dict[Fraction, dict]):
        catalog, move = self.catalog, self.move
        if rule.subject.startswith("Ability.") and rule.subject not in catalog.abilities:
            return self._skip(rule.id, "ability not in the catalog")
        if rule.subject.startswith("Item.") and rule.subject not in catalog.items:
            return self._skip(rule.id, "item not in the catalog")
        setup = dict(rule.setup)

        if rule.role == "defender" and rule.subject.startswith("Ability."):
            wanted = {"super_effective": lambda s: self._effective(s) > 1,
                      "not_very_effective": lambda s: 0 < self._effective(s) < 1}.get(
                rule.observable_if, lambda s: self._effective(s) > 0 or not move.damaging)
            knockout = rule.check in {"survives_at_1", "attacker_hurt_by_knockout"}
            if knockout:
                wanted = lambda s: self._effective(s) >= 1
            holder = (self._holder(rule.subject, lambda s: wanted(s) and self._effect_can_land(s), frail=knockout)
                      or self._holder(rule.subject, wanted, frail=knockout))
            if holder is None and knockout:  # every holder resists: a +6 hit can still knock out
                holder = self._holder(rule.subject, lambda s: self._effective(s) > 0, frail=True)
            if holder is None:
                return self._skip(rule.id, "no catalog species with this ability makes it observable")
            if rule.check in _ATTACKER_CHECKS:
                attacker = self._susceptible_attacker(rule.subject) or attacker
            self._add(rule.id, rule.check, rule.note, attacker, holder, setup, rule.subject)
            if rule.breakable:
                breaker = self._holder(MOLD_BREAKER, lambda s: True)
                needs_effect = move.target_effects and (not move.formula_damage or setup.get("secondary") == "hit")
                if breaker and needs_effect and not self._effect_can_land(holder["species"]):
                    self._skip(f"{rule.id}+MoldBreaker", "every holder's type blocks the effect")
                elif breaker and rule.subject in CURE_ABILITIES and needs_effect:
                    self._add(f"{rule.id}+MoldBreaker", "landed_then_cured",
                              f"Mold Breaker lets the effect land; {rule.subject} then cures it.",
                              breaker, holder, setup, MOLD_BREAKER)
                elif breaker:
                    self._add(f"{rule.id}+MoldBreaker", "damage" if move.formula_damage else "effect_applied",
                              f"Mold Breaker ignores {rule.subject}.", breaker, holder,
                              setup, MOLD_BREAKER)
            return None

        if rule.role == "attacker" and rule.subject.startswith("Ability."):
            target = defender
            if rule.check in _ADDED_EFFECT_IMMUNITY:
                target = self._receptive_target(rule.check)
            if setup.get("opponent_reserve"):  # the ability needs a knockout that does not end the battle
                target = self._frail_defender() or defender
            if rule.observable_if == "not_very_effective":
                target = next((rep for key, rep in buckets.items() if 0 < key < 1), None)
            if setup.pop("defender_type", None) == "Ghost":
                target = next((self._side(s, catalog.species[s]["AbilityIds"][0])
                               for s in sorted(catalog.species) if "Ghost" in catalog.types(s)), None)
            if setup.pop("stab", False):
                holder = self._holder(rule.subject, lambda s: move.type in catalog.types(s))
            else:
                holder = self._holder(rule.subject, lambda s: True)
            if holder is None or target is None:
                return self._skip(rule.id, "no catalog species makes it observable")
            return self._add(rule.id, rule.check, rule.note, holder, target, setup, rule.subject)

        if rule.subject.startswith("Item."):
            key = "defender_item" if rule.role == "defender" else "attacker_item"
            setup[key] = rule.subject
            target = (self._frail_defender() or defender) if rule.check == "survives_at_1" else defender
            if rule.observable_if == "super_effective":
                target = next((rep for key, rep in buckets.items() if key > 1), None)
                if target is None:
                    return self._skip(rule.id, "no catalog species is weak to the move")
            return self._add(rule.id, rule.check, rule.note, attacker, target, setup, rule.subject)

        return self._add(rule.id, rule.check, rule.note, attacker, defender, setup, rule.subject)


def unclassified(catalog: Catalog) -> list[str]:
    """Catalog abilities and held items the registry neither targets nor declares neutral."""
    covered = {r.subject for r in ALL_RULES} | NEUTRAL_ABILITIES | NEUTRAL_ITEMS
    return sorted((catalog.abilities | set(catalog.items)) - covered)


def plan_move(catalog: Catalog, move_id: str) -> dict:
    move = move_facts(catalog.moves[move_id])
    planner = _Planner(catalog, move)
    planner.build()
    species = len(catalog.species)
    return {
        "move": move_id,
        "facts": {"type": move.type, "category": move.category, "power": move.power,
                  "target_class": move.target_class, "flags": sorted(move.flags)},
        "invariants": list(INVARIANTS),
        "case_count": len(planner.cases),
        "naive_count": species * species * len(catalog.moves),
        "cases": planner.cases,
        "skipped": planner.skipped,
        "unclassified": unclassified(catalog),
        "blind_spots": BLIND_SPOTS,
    }


def changed_moves(catalog: Catalog) -> list[str]:
    """Move ids whose rows differ from (or are missing in) moves.json at git HEAD."""
    path = "Game/SourceData/Battle/Initial/moves.json"
    result = subprocess.run(["git", "show", f"HEAD:{path}"], cwd=REPO, capture_output=True,
                            text=True, encoding="utf-8")
    before = {} if result.returncode else {row["Name"]: row for row in json.loads(result.stdout)}
    return [move_id for move_id, row in catalog.moves.items() if before.get(move_id) != row]


def summary(plan: dict) -> str:
    lines = [f"{plan['move']}  {plan['facts']['type']} {plan['facts']['category']} "
             f"power {plan['facts']['power']}  target {plan['facts']['target_class']}",
             f"  {plan['case_count']} engine runs (a species x species x move sweep would be "
             f"{plan['naive_count']:,})"]
    seen = set()
    for case in plan["cases"]:
        if case["class"] in seen:
            continue
        seen.add(case["class"])
        a, d = case["attacker"], case["defender"]
        gap = "" if case["engine_rule"] else "   [engine has no rule: expected to differ]"
        extra = {k: v for k, v in case["setup"].items()}
        lines.append(f"  - {case['class']:<34} {case['check']:<17} "
                     f"{a['species'].split('.')[1]}({a['ability'].split('.')[1]}) -> "
                     f"{d['species'].split('.')[1]}({d['ability'].split('.')[1]})"
                     f"{'  ' + json.dumps(extra) if extra else ''}{gap}")
    for item in plan["skipped"]:
        lines.append(f"  ~ skipped {item['class']}: {item['reason']}")
    if plan["unclassified"]:
        lines.append(f"  ! unclassified (add a rule or mark neutral): {', '.join(plan['unclassified'])}")
    return "\n".join(lines)


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("moves", nargs="*")
    parser.add_argument("--changed", action="store_true")
    parser.add_argument("--all", action="store_true")
    parser.add_argument("--out", type=Path, default=DEFAULT_OUT)
    parser.add_argument("--summary", action="store_true")
    args = parser.parse_args(argv)

    catalog = load_catalog()
    moves = list(args.moves)
    if args.changed:
        moves += changed_moves(catalog)
    if args.all:
        moves = sorted(catalog.moves)
    unknown = [m for m in moves if m not in catalog.moves]
    if unknown:
        print(f"Unknown move ids: {', '.join(unknown)}", file=sys.stderr)
        return 2
    if not moves:
        print("No moves to plan.")
        return 0

    plans = [plan_move(catalog, move_id) for move_id in dict.fromkeys(moves)]
    args.out.mkdir(parents=True, exist_ok=True)
    out = args.out / "plan.json"
    out.write_text(json.dumps({"plans": plans}, indent=2), encoding="utf-8")
    total = sum(p["case_count"] for p in plans)
    print(f"Planned {len(plans)} move(s), {total} engine runs -> {out}")
    if args.summary:
        for plan in plans:
            print(summary(plan))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
