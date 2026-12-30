"""Plans the interaction sweep: one representative case per interaction class of each move, plus
the direct checks of held items.

Usage:
  python move_sweep_plan.py Move.Earthquake [Move.Surf ...]   plan named moves
  python move_sweep_plan.py --items Item.Charcoal [...]        check named held items (or: --items All)
  python move_sweep_plan.py --changed                          plan moves and held items added/changed since git HEAD
  python move_sweep_plan.py --all                              plan every move
Options: --out DIR (default: Game/Tools/MoveSweep/out), --summary (print a readable plan)
Exit code: 0 planned, 2 bad request, 3 nothing changed. plan.json is written only on 0.
"""

from __future__ import annotations

import argparse
import json
import subprocess
import sys
from fractions import Fraction
from pathlib import Path

from move_sweep_case import make_case
from move_sweep_catalog import REPO, Catalog, load_catalog
from move_sweep_item_plan import plan_item
from move_sweep_move_facts import MoveFacts, move_facts
from move_sweep_representatives import ADDED_EFFECT_IMMUNITY, TYPE_STATUS_IMMUNITY, Representatives
from move_sweep_rules import (ALL_RULES, BLIND_SPOTS, CURE_ABILITIES, MOLD_BREAKER, NEUTRAL_ABILITIES,
                              NEUTRAL_ITEMS, POISONPROOF_ABILITIES, SLEEPLESS_ABILITIES, Rule)

DEFAULT_OUT = Path(__file__).resolve().parent / "out"
# Exit code when --changed finds no difference, so the caller does not replay an old plan.
NOTHING_TO_CHECK = 3
INVARIANTS = (
    "battle resolves without error or stall",
    "HP stays within 0..max for every battler",
    "PP spent is 1 (2 against Pressure) and never negative",
    "stat stages stay within -6..+6",
    "running the same case twice gives an identical event log",
)
# Setup states the target creates with its own faster move.
_TARGET_ACTS_FIRST = {"opponent_move", "defender_condition", "defender_side", "weather", "terrain", "field_effect"}
# Checks whose expected result is something happening to the attacker.
_ATTACKER_CHECKS = {"attacker_affected", "attacker_loses_hp", "attacker_hurt_by_knockout", "status_passed_back"}


class _Planner:
    def __init__(self, catalog: Catalog, move: MoveFacts):
        self.catalog = catalog
        self.move = move
        self.rules = [r for r in ALL_RULES if r.applies(move)]
        self.pick = Representatives(catalog, move)
        self.cases: list[dict] = []
        self.skipped: list[dict] = []

    # -- cases -------------------------------------------------------------------------------
    def _add(self, class_id: str, check: str, note: str, attacker: dict, defender: dict,
             setup: dict | None = None, subject: str = "", rolls: tuple[str, ...] | None = None):
        setup = dict(setup or {})
        if self.move.returns_damage:
            return self._skip(class_id, "it only returns a hit; proven in MoveBehavior.ReturnDamage")
        if self.move.has_effect("EndWildBattle"):
            return self._skip(class_id, "it fails in the sweep's trainer battles; proven in MoveBehavior.Teleport")
        if self.move.needs_stockpile:
            return self._skip(class_id, "needs Stockpile first; proven in MoveBehavior.Stockpile")
        if self.move.has_effect("ChangeUserTypeToFirstMove"):
            return self._skip(class_id, "needs a different-type move in slot 0; proven in MoveBehavior.TypesAndAbilities")
        if self.move.has_effect("ChangeUserTypeToResistLastMove"):
            return self._skip(class_id, "needs the target's prior move; proven in MoveBehavior.TypesAndAbilities")
        if self.move.has_effect("ChangeTargetType") and self.catalog.types(defender["species"]) == (self.move.type,):
            return self._skip(class_id, f"target is already pure {self.move.type}")
        if self.move.has_effect("SetTargetAbilityToInsomnia") and defender["ability"] == "Ability.Insomnia":
            return self._skip(class_id, "target already has Insomnia")
        if self.move.has_effect("CopyTargetAbility") and (
            defender["ability"] == attacker["ability"]
            or defender["ability"] in {"Ability.Trace", "Ability.Imposter"}
        ):
            return self._skip(class_id, "Role Play cannot copy the same ability, Trace, or Imposter")
        if (
            "RequiresSharedTypeWithUser" in self.move.damage_rules
            and check != "immune"
            and not (set(self.catalog.types(attacker["species"])) & set(self.catalog.types(defender["species"])))
        ):
            return self._skip(class_id, "attacker and target share no type")
        if self.move.needs_poisoned_target:
            if setup.get("defender_status"):
                return self._skip(class_id, "the target already has another status")
            if defender["ability"] in POISONPROOF_ABILITIES:
                return self._skip(class_id, "the target cannot be poisoned")
            setup.setdefault("defender_status", "Condition.Poison")
        if self.move.needs_sleeping_target:
            if reason := self._why_target_cannot_sleep(setup, defender):
                return self._skip(class_id, reason)
            setup.setdefault("defender_status", "Condition.Sleep")
        if self.move.needs_sleeping_user:
            if setup.get("attacker_status"):
                return self._skip(class_id, "the user already has another status")
            if attacker["ability"] in SLEEPLESS_ABILITIES:
                return self._skip(class_id, "the user cannot sleep")
            setup.setdefault("attacker_status", "Condition.Sleep")
        if self.move.hp_difference:
            setup.setdefault("attacker_hp", "1/3")  # Endeavor fails unless the target has more HP
        if self.move.needs_attacking_target and _TARGET_ACTS_FIRST & setup.keys():
            return self._skip(class_id, "the target must still be about to attack")
        engine_rule = True
        if subject.startswith(("Ability.", "Item.")):
            engine_rule = self.catalog.has_engine_rule(subject)
        if check == "damage" and not self.move.damaging:
            check = "effect_applied"
        if rolls is None:
            rolls = ("min", "max") if check == "damage" and self.move.formula_damage else ("max",)
        for roll in rolls:
            self.cases.append(make_case(self.move, class_id, check, note, attacker, defender,
                                        setup, roll, engine_rule, subject))

    @staticmethod
    def _why_target_cannot_sleep(setup: dict, defender: dict) -> str | None:
        """Why a move that needs a sleeping target cannot be judged in this case, or None."""
        if _TARGET_ACTS_FIRST & setup.keys():
            return "a sleeping target cannot act first"
        if setup.get("defender_status"):
            return "the target already has another status"
        if defender["ability"] in SLEEPLESS_ABILITIES:
            return "the target cannot sleep"
        return None

    def _skip(self, class_id: str, reason: str):
        self.skipped.append({"class": class_id, "reason": reason})

    def build(self) -> None:
        move = self.move
        stab = self.pick.attacker(True)
        attacker = stab or self.pick.attacker(False)
        if "PoisonTypeUserBypassesSemiInvulnerabilityAndAccuracy" in move.flags:
            attacker = self.pick.attacker(False) or attacker  # a Poison user would never miss
        buckets = self.pick.type_buckets()
        defender = buckets.get(Fraction(1)) or next(iter(buckets.values()))

        if move.has_effect("ChangeUserTypeByTerrain"):
            attacker = next(
                (self.pick.side(s, a) for s in sorted(self.catalog.species)
                 if self.catalog.types(s) != ("Normal",)
                 and (a := self.pick.neutral_ability(s, self.pick.attacker_abilities))),
                attacker,
            )
        if move.damaging:
            if "RequiresSharedTypeWithUser" in move.damage_rules:
                defender = next(
                    (self.pick.side(s, a) for s in sorted(self.catalog.species)
                     if (set(self.catalog.types(attacker["species"])) & set(self.catalog.types(s)))
                     and (a := self.pick.neutral_ability(s, self.pick.defender_abilities))),
                    defender,
                )
            for key, rep in buckets.items():
                check = "immune" if key == 0 else "damage"
                self._add(f"type.x{float(key):g}", check, f"Type effectiveness {float(key):g}x.", attacker, rep)
            other = self.pick.attacker(False) if stab else None
            if other:
                self._add("attacker.no_stab", "damage", "A non-STAB user of the move.", other, defender)
        else:
            setup = {"secondary": "hit"}
            if move.has_effect("CureMajorStatus"):  # the move fails when there is nothing to cure
                setup["attacker_status"] = "Condition.Burn"
            baseline_defender = defender
            if move.has_effect("BoostGroundedGrassTypes"):
                baseline_defender = next(
                    (self.pick.side(s, a) for s in sorted(self.catalog.species)
                     if "Grass" in self.catalog.types(s)
                     and "Flying" not in self.catalog.types(s)
                     and (a := self.pick.neutral_ability(s, self.pick.defender_abilities | {"Ability.Levitate"}))),
                    defender,
                )
            elif move.has_effect("ChangeTargetType"):
                baseline_defender = next(
                    (self.pick.side(s, a) for s in sorted(self.catalog.species)
                     if self.catalog.types(s) != (move.type,)
                     and (a := self.pick.neutral_ability(s, self.pick.defender_abilities))),
                    defender,
                )
            elif move.has_effect("CopyTargetAbility"):
                baseline_defender = next(
                    (self.pick.side(s, a) for s in sorted(self.catalog.species)
                     if (a := self.pick.neutral_ability(s, self.pick.defender_abilities | {attacker["ability"], "Ability.Trace", "Ability.Imposter"}))),
                    defender,
                )
            self._add("baseline", "effect_applied", "The move's effect lands on an ordinary target.",
                      attacker, baseline_defender, setup)
            if "RespectsTypeImmunity" in move.flags and Fraction(0) in buckets:
                self._add("type.x0", "immune", "The move respects type immunity.", attacker, buckets[Fraction(0)])
            for condition, immune_types in TYPE_STATUS_IMMUNITY.items():
                if move.applies_condition(condition):
                    rep = next((self.pick.side(s, a) for s in sorted(self.catalog.species)
                                if set(self.catalog.types(s)) & immune_types
                                and (a := self.pick.neutral_ability(s, self.pick.defender_abilities))), None)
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

    def _add_rule(self, rule: Rule, attacker: dict, defender: dict, buckets: dict[Fraction, dict]):
        catalog, move = self.catalog, self.move
        if rule.subject.startswith("Ability.") and rule.subject not in catalog.abilities:
            return self._skip(rule.id, "ability not in the catalog")
        if rule.subject.startswith("Item.") and rule.subject not in catalog.items:
            return self._skip(rule.id, "item not in the catalog")
        setup = dict(rule.setup)

        if rule.role == "defender" and rule.subject.startswith("Ability."):
            wanted = {"super_effective": lambda s: self.pick.effective(s) > 1,
                      "not_very_effective": lambda s: 0 < self.pick.effective(s) < 1}.get(
                rule.observable_if, lambda s: self.pick.effective(s) > 0 or not move.damaging)
            knockout = rule.check in {"survives_at_1", "attacker_hurt_by_knockout"}
            if knockout:
                wanted = lambda s: self.pick.effective(s) >= 1
            holder = (self.pick.holder(rule.subject, lambda s: wanted(s) and self.pick.effect_can_land(s), frail=knockout)
                      or self.pick.holder(rule.subject, wanted, frail=knockout))
            if holder is None and knockout:  # every holder resists: a +6 hit can still knock out
                holder = self.pick.holder(rule.subject, lambda s: self.pick.effective(s) > 0, frail=True)
            if holder is None:
                return self._skip(rule.id, "no catalog species with this ability makes it observable")
            if rule.check in _ATTACKER_CHECKS:
                attacker = self.pick.susceptible_attacker(rule.subject) or attacker
            self._add(rule.id, rule.check, rule.note, attacker, holder, setup, rule.subject)
            if rule.breakable:
                breaker = self.pick.holder(MOLD_BREAKER, self.pick.can_use)
                needs_effect = move.target_effects and (not move.formula_damage or setup.get("secondary") == "hit")
                if breaker and needs_effect and not self.pick.effect_can_land(holder["species"]):
                    self._skip(f"{rule.id}+MoldBreaker", "every holder's type blocks the effect")
                elif breaker and rule.subject in CURE_ABILITIES and needs_effect:
                    self._add(f"{rule.id}+MoldBreaker", "landed_then_cured",
                              f"Mold Breaker lets the effect land; {rule.subject} then cures it.",
                              breaker, holder, setup, MOLD_BREAKER)
                elif breaker:
                    # An added effect lands only when its roll is forced, so such a move is judged by its hit.
                    judged_by_hit = move.formula_damage or (move.damaging and move.secondary)
                    self._add(f"{rule.id}+MoldBreaker", "damage" if judged_by_hit else "effect_applied",
                              f"Mold Breaker ignores {rule.subject}.", breaker, holder,
                              setup, MOLD_BREAKER)
                else:
                    self._skip(f"{rule.id}+MoldBreaker", "no Mold Breaker holder can use the move")
            return None

        if rule.role == "attacker" and rule.subject.startswith("Ability."):
            target = defender
            if rule.check in ADDED_EFFECT_IMMUNITY:
                target = self.pick.receptive_target(rule.check)
            if rule.subject == "Ability.Moxie" and move.boosts_on_knockout:
                setup["attacker_stages"] = {"Attack": 2}  # leaves room for the move's own boost before Moxie's
            if setup.get("opponent_reserve"):  # the ability needs a knockout that does not end the battle
                target = self.pick.frail_defender() or defender
            if rule.observable_if == "not_very_effective":
                target = next((rep for key, rep in buckets.items() if 0 < key < 1), None)
            if setup.pop("defender_type", None) == "Ghost":
                target = next((self.pick.side(s, catalog.species[s]["AbilityIds"][0])
                               for s in sorted(catalog.species) if "Ghost" in catalog.types(s)), None)
            if setup.pop("stab", False):
                holder = self.pick.holder(rule.subject, lambda s: move.type in catalog.types(s))
            else:
                holder = self.pick.holder(rule.subject, self.pick.can_use)
            if holder is None or target is None:
                return self._skip(rule.id, "no catalog species makes it observable")
            return self._add(rule.id, rule.check, rule.note, holder, target, setup, rule.subject)

        if rule.subject.startswith("Item."):
            key = "defender_item" if rule.role == "defender" else "attacker_item"
            setup[key] = rule.subject
            target = (self.pick.frail_defender() or defender) if rule.check == "survives_at_1" else defender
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


def _changed_rows(file_name: str, rows: dict[str, dict]) -> list[str]:
    """Ids whose rows differ from (or are missing in) the source file at git HEAD."""
    result = subprocess.run(["git", "show", f"HEAD:Game/SourceData/Battle/Initial/{file_name}"], cwd=REPO,
                            capture_output=True, text=True, encoding="utf-8")
    before = {} if result.returncode else {row["Name"]: row for row in json.loads(result.stdout)}
    return [name for name, row in rows.items() if before.get(name) != row]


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


def item_summary(plan: dict) -> str:
    return "\n".join(f"  - {plan['item']} {c['class'].rsplit('.', 1)[1]} ({c['roll']}): {plan['move']}, "
                     f"{c['attacker']['species'].split('.')[1]} -> {c['defender']['species'].split('.')[1]}"
                     for c in plan["cases"])


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("moves", nargs="*")
    parser.add_argument("--items", nargs="+", default=[])
    parser.add_argument("--changed", action="store_true")
    parser.add_argument("--all", action="store_true")
    parser.add_argument("--out", type=Path, default=DEFAULT_OUT)
    parser.add_argument("--summary", action="store_true")
    args = parser.parse_args(argv)

    catalog = load_catalog()
    moves = list(args.moves)
    items = [i for name in args.items for i in (catalog.items if name.lower() == "all" else [name])]
    notes = []
    if args.changed:
        moves += _changed_rows("moves.json", catalog.moves)
        items += _changed_rows("items.json", catalog.items)
        notes.append("Changed items are found in items.json only. After changing an item's C++ rule, name it with -Items.")
    if args.all:
        moves = sorted(catalog.moves)
    unknown = [m for m in moves if m not in catalog.moves]
    if unknown:
        print(f"Unknown move ids: {', '.join(unknown)}", file=sys.stderr)
        return 2
    not_held = [i for i in items if i not in catalog.items]
    if not_held:
        print(f"Not held items in items.json: {', '.join(not_held)} (Bag items and Balls have their own tests)",
              file=sys.stderr)
        return 2

    plans = [plan_move(catalog, move_id) for move_id in dict.fromkeys(moves)]
    move_count, unchecked = len(plans), []
    for item in dict.fromkeys(items):
        entries, reason = plan_item(catalog, item)
        plans += entries
        if reason:
            unchecked.append({"item": item, "reason": reason})
            print(f"Not checked here: {item} {reason}")
    if not plans:
        print("Nothing to check.")
        return 2 if args.items else NOTHING_TO_CHECK

    args.out.mkdir(parents=True, exist_ok=True)
    out = args.out / "plan.json"
    out.write_text(json.dumps({"plans": plans, "unchecked_items": unchecked, "notes": notes}, indent=2),
                   encoding="utf-8")
    total = sum(p["case_count"] for p in plans)
    item_count = len({p["item"] for p in plans if "item" in p})
    print(f"Planned {move_count} move(s) and {item_count} item(s), {total} engine runs -> {out}")
    if args.summary:
        for plan in plans:
            print(item_summary(plan) if "item" in plan else summary(plan))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
