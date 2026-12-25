"""Plans the direct check of held items: for each item, a few plain moves that must trigger it and
one that must not.

Damage items come from their rule in move_sweep_rules.py: a move the rule applies to must be
raised, the nearest plain move it does not apply to must be left alone. Items that react to
something else have their own cases below. An item without cases is listed with the reason,
never passed silently.
"""

from __future__ import annotations

from fractions import Fraction
from typing import Callable

from move_sweep_case import make_case
from move_sweep_catalog import Catalog
from move_sweep_move_facts import MoveFacts, move_facts
from move_sweep_representatives import Representatives
from move_sweep_rules import ATTACKER_ITEMS, Rule

# Held items one short battle turn cannot show, with the tests that cover them.
UNCHECKED_ITEMS = {
    "Item.Leftovers": "heals at the end of the turn, which the sweep does not play; covered by "
                      "PokemonSolarus.Battle.C08C.HeldItem.Engine.LeftoversEndTurnOrderAndHealing",
    "Item.QuickClaw": "changes who moves first; covered by "
                      "PokemonSolarus.Battle.C08C.HeldItem.Engine.QuickClawStableDrawOrderPriorityAndSuccessOnlyReveal",
    "Item.HeavyDutyBoots": "matters only when switching into hazards; covered by "
                           "PokemonSolarus.Battle.C08C.HeldItem.Engine.HeavyDutyBootsAllHazardsAndSuppression",
}
# Abilities that change what a held item does, or when it is used up.
_ITEM_ABILITIES = frozenset({
    "Ability.MagicGuard", "Ability.SheerForce", "Ability.StickyHold", "Ability.Unburden", "Ability.Harvest",
    "Ability.Gluttony", "Ability.Pickup", "Ability.Klutz",
})
_PLAIN_EFFECTS = {"Damage", "ApplyCondition", "ModifyStatStage"}
_PLAIN_TARGETS = {"SelectedOpponent", "FixedOpponentSpreadSet", "FixedSpreadSet"}
_SPECIAL_FLAGS = {"RampageLock", "UserFaintsOnUse", "UserFaintsOnHit", "AlwaysCritical", "RainAlwaysHitsSunAccuracyFifty"}
_KNOCKOUT = {"attacker_stages": {"Attack": 6, "SpecialAttack": 6}}
_ANY = lambda move: True


class _ItemPlanner:
    """Collects the cases of one item, grouped by the move each case uses."""

    def __init__(self, catalog: Catalog, moves: dict[str, MoveFacts], item: str):
        self.catalog = catalog
        self.moves = moves
        self.item = item
        self.cases: dict[str, list[dict]] = {}

    # -- moves -------------------------------------------------------------------------------
    def _is_plain(self, move: MoveFacts) -> bool:
        """An ordinary one-hit move whose result nothing but the item should change."""
        return (move.formula_damage and move.priority == 0 and move.power_rule == "None" and not move.damage_rules
                and move.effect_kinds <= _PLAIN_EFFECTS and move.target_class in _PLAIN_TARGETS
                and not move.flags & _SPECIAL_FLAGS
                and all(e["Target"] != "User" for e in self.catalog.moves[move.id]["Effects"]))

    def _plain_move(self, applies: Callable[[MoveFacts], bool], category: str | None = None) -> MoveFacts | None:
        """The simplest plain move: single target, middling power, no added effect, sure to hit."""
        found = [m for m in self.moves.values()
                 if self._is_plain(m) and applies(m) and category in (None, m.category)]
        return min(found, default=None, key=lambda m: (
            m.target_class != "SelectedOpponent", not 60 < m.power <= 100, bool(m.target_effects),
            m.accuracy_checked, abs(m.power - 80), m.id))

    def _fixed_damage_move(self, flag: str) -> MoveFacts:
        """The weakest move whose damage follows the given fixed-damage flag."""
        found = [(effect["MagnitudeNumerator"], name) for name, row in self.catalog.moves.items()
                 for effect in row["Effects"] if flag in effect["Flags"]]
        return self.moves[min(found)[1]]

    def _status_move(self, applies: Callable[[MoveFacts], bool]) -> MoveFacts:
        """A single-target status move that only does what applies asks for, preferring one that cannot miss."""
        return min((m for m in self.moves.values()
                    if m.category == "Status" and m.target_class == "SelectedOpponent"
                    and len(m.target_effects) == len(self.catalog.moves[m.id]["Effects"]) == 1 and applies(m)),
                   key=lambda m: (m.accuracy_checked, bool(m.flags - {"BlockedByProtect"}), m.id))

    # -- battlers and cases ------------------------------------------------------------------
    def _pick(self, move: MoveFacts) -> Representatives:
        return Representatives(self.catalog, move, _ITEM_ABILITIES)

    def _add(self, move: MoveFacts, tag: str, check: str, note: str, defender: dict | None = None,
             holder: str = "attacker", setup: dict | None = None, rolls: tuple[str, ...] = ("max",)):
        pick = self._pick(move)
        attacker = pick.attacker(True) or pick.attacker(False)
        defender = defender or pick.type_buckets()[Fraction(1)]
        full_setup = {**(setup or {}), f"{holder}_item": self.item}
        for roll in rolls:
            self.cases.setdefault(move.id, []).append(make_case(
                move, f"{self.item}.{tag}", check, note, attacker, defender, full_setup, roll,
                self.catalog.has_engine_rule(self.item), self.item))

    # -- items -------------------------------------------------------------------------------
    def damage_item(self, rule: Rule, check: str = "item_raises_damage") -> None:
        """The holder's matching hits are raised; the nearest hits outside the rule are not."""
        main = self._plain_move(rule.applies, "Physical")
        other = self._plain_move(rule.applies, "Special")
        if main is None:
            main, other = other, None
        if main is None:
            return
        for move, rolls in ((main, ("min", "max")), (other, ("max",))):
            if move is not None:
                self._add(move, "raises", check, rule.note, self._target(move, rule.observable_if), rolls=rolls)
        if rule.observable_if:
            for name in ("neutral", "super_effective", "not_very_effective"):
                target = self._target(main, name)
                if name != rule.observable_if and target:
                    self._add(main, f"leaves_{name}", "item_leaves_damage",
                              f"The item must not raise a {name.replace('_', ' ')} hit.", target)
            return
        outside = lambda m: not rule.applies(m)
        unaffected = self._plain_move(outside, main.category) or self._plain_move(outside)
        if unaffected:
            self._add(unaffected, "leaves", "item_leaves_damage", "The item must not raise this move.")

    def _target(self, move: MoveFacts, effectiveness: str) -> dict | None:
        wanted = {"super_effective": lambda key: key > 1, "not_very_effective": lambda key: 0 < key < 1}.get(
            effectiveness, lambda key: key == 1)
        return next((rep for key, rep in self._pick(move).type_buckets().items() if wanted(key)), None)

    def life_orb(self, rule: Rule) -> None:
        self.damage_item(rule, "item_raises_damage_for_hp")
        status = self._status_move(lambda m: m.lowers_target_stat())
        self._add(status, "leaves", "item_costs_no_hp", "A status move costs the holder no HP.")

    def _unused(self, move: MoveFacts, note: str) -> None:
        self._add(move, "unused", "item_unused", note, holder="defender")

    def air_balloon(self) -> None:
        self._add(self._plain_move(lambda m: m.type == "Ground"), "blocks", "item_blocks_hit",
                  "The Ground move does nothing and the balloon stays.", holder="defender")
        self._add(self._plain_move(lambda m: m.type != "Ground"), "pops", "item_used_up_by_hit",
                  "Any other hit deals normal damage and pops the balloon.", holder="defender")

    def focus_sash(self) -> None:
        strong = self._plain_move(_ANY)
        self._add(strong, "survives", "item_survives_at_1", "A knockout hit leaves 1 HP and uses the sash.",
                  self._pick(strong).frail_defender(), "defender", _KNOCKOUT)
        self._unused(self._fixed_damage_move("FixedDamageAmount"), "A weak hit leaves the sash unused.")

    def sitrus_berry(self) -> None:
        half = self._fixed_damage_move("TargetCurrentHPFractionDamage")
        self._add(half, "heals", "item_heals", "At half HP the berry restores 1/4 HP and is used up.",
                  self._even_hp_target(half), "defender")
        self._unused(self._fixed_damage_move("FixedDamageAmount"), "Above half HP the berry stays unused.")

    def _even_hp_target(self, move: MoveFacts) -> dict:
        """Halving an odd HP total leaves more than half. The runner's HP (level 50, 31 IV, 0 EV) is
        base HP + 75, so an odd base HP makes it even."""
        pick = self._pick(move)
        return next(pick.side(species, ability) for species in sorted(self.catalog.species)
                    if self.catalog.species[species]["BaseHP"] % 2 == 1 and pick.effective(species) == 1
                    and (ability := pick.neutral_ability(species, pick.defender_abilities)))

    def lum_berry(self) -> None:
        for tag, applies in (("cures_status", lambda m: m.applies_major_status),
                             ("cures_confusion", lambda m: m.applies_condition("Condition.Confusion"))):
            move = self._status_move(applies)
            target = next((rep for key, rep in self._pick(move).type_buckets().items()
                           if key > 0 and self._pick(move).effect_can_land(rep["species"])), None)
            self._add(move, tag, "item_cures", "The berry cures the condition at once and is used up.",
                      target, "defender", {"secondary": "hit"})
        self._unused(self._plain_move(_ANY), "A plain hit leaves the berry unused.")


_REACTING_ITEMS = {
    "Item.AirBalloon": _ItemPlanner.air_balloon, "Item.FocusSash": _ItemPlanner.focus_sash,
    "Item.SitrusBerry": _ItemPlanner.sitrus_berry, "Item.LumBerry": _ItemPlanner.lum_berry,
}


def plan_item(catalog: Catalog, item: str) -> tuple[list[dict], str]:
    """The item's plan entries (one per move used) and, when there are none, the reason."""
    if item in UNCHECKED_ITEMS:
        return [], UNCHECKED_ITEMS[item]
    planner = _ItemPlanner(catalog, {name: move_facts(row) for name, row in catalog.moves.items()}, item)
    rule = next((r for r in ATTACKER_ITEMS if r.subject == item and r.check == "damage"), None)
    if item in _REACTING_ITEMS:
        _REACTING_ITEMS[item](planner)
    elif item == "Item.LifeOrb":
        planner.life_orb(rule)
    elif rule is not None:
        planner.damage_item(rule)
    if not planner.cases:
        return [], "no item cases yet: add them in move_sweep_item_plan.py, or list the test that covers it"
    return [{"item": item, "move": move, "case_count": len(cases), "cases": cases}
            for move, cases in planner.cases.items()], ""
