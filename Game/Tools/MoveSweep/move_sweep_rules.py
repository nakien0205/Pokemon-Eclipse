"""Interaction-class registry: which abilities, items, and battle states change what a move does.

Every rule names one interaction class. The planner keeps a rule only when its `applies`
predicate holds for the move and the catalog has something to represent it, then runs one
representative per class instead of every species. A catalog ability or held item with no
rule here and no entry in NEUTRAL_* is reported as unclassified, so new content cannot slip
past the sweep silently.

`check` names what the runner and comparer verify:
  damage            HP lost lies inside the damage calculator's range for the case
  immune            no damage and no effect on the target
  blocked           Protect stopped the move
  hits_substitute   the Substitute took the hit; the target's HP is unchanged
  misses            the target is out of reach (semi-invulnerable)
  survives_at_1     a would-be knockout leaves the target at 1 HP
  no_critical       the forced critical hit does not happen
  secondary_blocked the forced secondary effect does not happen
  status_blocked    the move's condition is not applied
  stat_drop_blocked the move's stat drop is not applied
  pp_cost_2         the move spends 2 PP
  attacker_affected the contact ability affects the attacker
  move_fails        the move fails before doing anything
  attacker_loses_hp draining damages the attacker instead of healing
  no_recoil         the attacker takes no recoil
"""

from __future__ import annotations

from dataclasses import dataclass, field
from typing import Callable

from move_sweep_move_facts import MoveFacts

Predicate = Callable[[MoveFacts], bool]


@dataclass(frozen=True)
class Rule:
    id: str
    role: str                 # "defender", "attacker", or "state"
    subject: str              # Ability.*, Item.*, Condition.*, or "" for a plain state
    applies: Predicate
    check: str
    note: str
    setup: dict = field(default_factory=dict)
    breakable: bool = False   # a Mold Breaker attacker ignores it
    observable_if: str = ""   # "super_effective" / "not_very_effective": representative must match


def _ability(role, name, applies, check, note, setup=None, breakable=False, observable_if=""):
    return Rule(f"{role}.{name}", role, f"Ability.{name}", applies, check, note,
                setup or {}, breakable, observable_if)


def _item(role, name, applies, check, note, setup=None):
    return Rule(f"{role}.item.{name}", role, f"Item.{name}", applies, check, note, setup or {})


def _state(name, applies, check, note, setup, subject=""):
    return Rule(f"state.{name}", "state", subject, applies, check, note, setup)


def _typed(*types: str) -> Predicate:
    return lambda m: m.damaging and m.type in types


def _status_of(*conditions: str) -> Predicate:
    return lambda m: m.applies_condition(*conditions)


_KO = {"attacker_stages": {"Attack": 6, "SpecialAttack": 6}}

DEFENDER_ABILITIES = (
    _ability("defender", "Levitate", lambda m: m.type == "Ground" and m.targets_opponent,
             "immune", "Ground moves do not touch a levitating target.", breakable=True),
    _ability("defender", "FlashFire", lambda m: m.type == "Fire" and m.targets_opponent,
             "immune", "Fire moves are absorbed and power up the target's Fire moves.", breakable=True),
    _ability("defender", "VoltAbsorb", lambda m: m.type == "Electric" and m.targets_opponent,
             "immune", "Electric moves heal the target by 1/4 instead.", breakable=True),
    _ability("defender", "LightningRod", lambda m: m.type == "Electric" and m.targets_opponent,
             "immune", "Electric moves raise the target's Sp. Atk instead.", breakable=True),
    _ability("defender", "WaterAbsorb", lambda m: m.type == "Water" and m.targets_opponent,
             "immune", "Water moves heal the target by 1/4 instead.", breakable=True),
    _ability("defender", "DrySkin", lambda m: m.type in {"Water", "Fire"} and m.targets_opponent,
             "damage", "Water heals instead of hurting; Fire deals 1.25x.", breakable=True),
    _ability("defender", "ThickFat", _typed("Fire", "Ice"),
             "damage", "Fire and Ice damage is halved.", breakable=True),
    _ability("defender", "Filter", lambda m: m.formula_damage,
             "damage", "Super-effective damage is cut to 0.75x.", breakable=True,
             observable_if="super_effective"),
    _ability("defender", "Sturdy", lambda m: m.damaging,
             "survives_at_1", "From full HP, a knockout hit leaves 1 HP.", _KO, breakable=True),
    _ability("defender", "BattleArmor", lambda m: m.damaging,
             "no_critical", "Critical hits cannot happen.", {"critical": True}, breakable=True),
    _ability("defender", "ShellArmor", lambda m: m.damaging,
             "no_critical", "Critical hits cannot happen.", {"critical": True}, breakable=True),
    _ability("defender", "Damp", lambda m: "UserFaintsOnUse" in m.flags,
             "move_fails", "Self-destructing moves cannot be used.", breakable=True),
    _ability("defender", "ShieldDust", lambda m: m.damaging and bool(m.secondary),
             "secondary_blocked", "Secondary effects of damaging moves do not apply.",
             {"secondary": "hit"}, breakable=True),
    _ability("defender", "InnerFocus", _status_of("Condition.Flinch"),
             "secondary_blocked", "The target cannot flinch.", {"secondary": "hit"}, breakable=True),
    _ability("defender", "Immunity", _status_of("Condition.Poison", "Condition.Toxic"),
             "status_blocked", "The target cannot be poisoned.", {"secondary": "hit"}, breakable=True),
    _ability("defender", "Limber", _status_of("Condition.Paralysis"),
             "status_blocked", "The target cannot be paralyzed.", {"secondary": "hit"}, breakable=True),
    _ability("defender", "Insomnia", _status_of("Condition.Sleep"),
             "status_blocked", "The target cannot fall asleep.", {"secondary": "hit"}, breakable=True),
    _ability("defender", "VitalSpirit", _status_of("Condition.Sleep"),
             "status_blocked", "The target cannot fall asleep.", {"secondary": "hit"}, breakable=True),
    _ability("defender", "WaterVeil", _status_of("Condition.Burn"),
             "status_blocked", "The target cannot be burned.", {"secondary": "hit"}, breakable=True),
    _ability("defender", "OwnTempo", _status_of("Condition.Confusion"),
             "status_blocked", "The target cannot be confused.", {"secondary": "hit"}, breakable=True),
    _ability("defender", "Oblivious", _status_of("Condition.Taunt"),
             "status_blocked", "The target cannot be taunted.", {"secondary": "hit"}, breakable=True),
    _ability("defender", "ClearBody", lambda m: m.lowers_target_stat(),
             "stat_drop_blocked", "Other Pokemon cannot lower the target's stats.",
             {"secondary": "hit"}, breakable=True),
    _ability("defender", "HyperCutter", lambda m: m.lowers_target_stat("Attack"),
             "stat_drop_blocked", "The target's Attack cannot be lowered.",
             {"secondary": "hit"}, breakable=True),
    _ability("defender", "KeenEye", lambda m: m.lowers_target_stat("Accuracy"),
             "stat_drop_blocked", "The target's accuracy cannot be lowered.",
             {"secondary": "hit"}, breakable=True),
    _ability("defender", "Competitive", lambda m: m.lowers_target_stat(),
             "damage", "A stat drop raises the target's Sp. Atk by 2.", {"secondary": "hit"}),
    _ability("defender", "AngerPoint", lambda m: m.damaging,
             "damage", "A critical hit maxes the target's Attack.", {"critical": True}),
    _ability("defender", "Static", lambda m: m.damaging and m.contact,
             "attacker_affected", "Contact may paralyze the attacker.", {"secondary": "hit"}),
    _ability("defender", "PoisonPoint", lambda m: m.damaging and m.contact,
             "attacker_affected", "Contact may poison the attacker.", {"secondary": "hit"}),
    _ability("defender", "FlameBody", lambda m: m.damaging and m.contact,
             "attacker_affected", "Contact may burn the attacker.", {"secondary": "hit"}),
    _ability("defender", "EffectSpore", lambda m: m.damaging and m.contact,
             "attacker_affected", "Contact may poison, paralyze, or sleep the attacker.",
             {"secondary": "hit"}),
    _ability("defender", "CursedBody", lambda m: m.damaging,
             "attacker_affected", "Being hit may disable the attacker's move.", {"secondary": "hit"}),
    _ability("defender", "LiquidOoze", lambda m: m.has_effect("Drain"),
             "attacker_loses_hp", "Draining moves hurt the attacker instead."),
    _ability("defender", "Pressure", lambda m: m.targets_opponent,
             "pp_cost_2", "Moves aimed at the target spend 2 PP."),
    _ability("defender", "Intimidate", lambda m: m.damaging and m.category == "Physical",
             "damage", "On entry the target lowers the attacker's Attack by 1."),
)

ATTACKER_ABILITIES = (
    _ability("attacker", "Adaptability", lambda m: m.formula_damage,
             "damage", "STAB is 2x instead of 1.5x.", {"stab": True}),
    _ability("attacker", "Technician", lambda m: m.formula_damage and 0 < m.power <= 60,
             "damage", "Moves of power 60 or less deal 1.5x."),
    _ability("attacker", "Reckless", lambda m: m.damaging and m.has_effect("Recoil"),
             "damage", "Recoil moves deal 1.2x."),
    _ability("attacker", "RockHead", lambda m: m.damaging and m.has_effect("Recoil"),
             "no_recoil", "The attacker takes no recoil."),
    _ability("attacker", "MagicGuard", lambda m: m.damaging and m.has_effect("Recoil"),
             "no_recoil", "The attacker takes no indirect damage."),
    _ability("attacker", "SkillLink", lambda m: m.has_effect("MultiHit"),
             "damage", "Multi-hit moves always hit the maximum number of times."),
    _ability("attacker", "SereneGrace", lambda m: bool(m.secondary),
             "damage", "Secondary-effect chances are doubled."),
    _ability("attacker", "NoGuard", lambda m: m.accuracy_checked,
             "damage", "The move cannot miss.", {"accuracy": "miss"}),
    _ability("attacker", "CompoundEyes", lambda m: m.accuracy_checked,
             "damage", "Accuracy is 1.3x."),
    _ability("attacker", "Sniper", lambda m: m.damaging,
             "damage", "Critical hits deal 2.25x instead of 1.5x.", {"critical": True}),
    _ability("attacker", "Guts", lambda m: m.damaging and m.category == "Physical",
             "damage", "Burned: Attack is 1.5x and the burn does not halve damage.",
             {"attacker_status": "Condition.Burn"}),
    _ability("attacker", "Blaze", _typed("Fire"), "damage", "At 1/3 HP or less, Fire moves deal 1.5x.",
             {"attacker_hp": "1/3"}),
    _ability("attacker", "Torrent", _typed("Water"), "damage", "At 1/3 HP or less, Water moves deal 1.5x.",
             {"attacker_hp": "1/3"}),
    _ability("attacker", "Overgrow", _typed("Grass"), "damage", "At 1/3 HP or less, Grass moves deal 1.5x.",
             {"attacker_hp": "1/3"}),
    _ability("attacker", "Swarm", _typed("Bug"), "damage", "At 1/3 HP or less, Bug moves deal 1.5x.",
             {"attacker_hp": "1/3"}),
    _ability("attacker", "TintedLens", lambda m: m.formula_damage,
             "damage", "Not-very-effective damage is doubled.", observable_if="not_very_effective"),
    _ability("attacker", "Scrappy", lambda m: m.damaging and m.type in {"Normal", "Fighting"},
             "damage", "Normal and Fighting moves hit Ghost types.", {"defender_type": "Ghost"}),
)

# Mold Breaker is paired with every breakable defender rule kept for the move.
MOLD_BREAKER = "Ability.MoldBreaker"

DEFENDER_ITEMS = (
    _item("defender", "AirBalloon", lambda m: m.type == "Ground" and m.damaging,
          "immune", "A balloon holder is not hit by Ground moves."),
    _item("defender", "FocusSash", lambda m: m.damaging,
          "survives_at_1", "From full HP, a knockout hit leaves 1 HP and uses the sash.", _KO),
    _item("defender", "SitrusBerry", lambda m: m.formula_damage,
          "damage", "Dropping to half HP or less restores 1/4 HP."),
    _item("defender", "LumBerry", lambda m: m.applies_major_status or m.applies_condition("Condition.Confusion"),
          "status_blocked", "The berry cures the condition at once.", {"secondary": "hit"}),
)

ATTACKER_ITEMS = (
    _item("attacker", "LifeOrb", lambda m: m.damaging,
          "damage", "Damage is 1.3x; the attacker loses 1/10 HP."),
    _item("attacker", "ChoiceBand", lambda m: m.damaging and m.category == "Physical",
          "damage", "Physical damage is 1.5x."),
)

STATES = (
    _state("protect", lambda m: m.targets_opponent,
           "blocked", "The target uses Protect first.", {"opponent_move": "Move.Protect"},
           subject="Condition.Protect"),
    _state("substitute", lambda m: m.targets_opponent and "BypassesSubstitute" not in m.flags,
           "hits_substitute", "The target is behind a Substitute.",
           {"defender_condition": "Condition.Substitute"}, subject="Condition.Substitute"),
    _state("semi_invulnerable_fly", lambda m: m.targets_opponent and not m.always_hits,
           "misses", "The target is in the air (Fly).",
           {"defender_condition": "Condition.FlySemiInvulnerable"}, subject="Condition.FlySemiInvulnerable"),
    _state("minimize", lambda m: "MinimizedTargetHitAndDamage" in m.flags,
           "damage", "A minimized target takes 2x and cannot dodge.",
           {"defender_condition": "Condition.Minimize"}, subject="Condition.Minimize"),
    _state("critical", lambda m: m.formula_damage,
           "damage", "A critical hit deals 1.5x and ignores the target's raised Defense.",
           {"critical": True, "defender_stages": {"Defense": 2, "SpecialDefense": 2}}),
    _state("raised_defense", lambda m: m.formula_damage,
           "damage", "The target's +2 defense stage reduces damage.",
           {"defender_stages": {"Defense": 2, "SpecialDefense": 2}}),
    _state("lowered_attack", lambda m: m.formula_damage,
           "damage", "The attacker's -2 attack stage reduces damage.",
           {"attacker_stages": {"Attack": -2, "SpecialAttack": -2}}),
    _state("burned_attacker", lambda m: m.formula_damage and m.category == "Physical",
           "damage", "A burned attacker's physical damage is halved.",
           {"attacker_status": "Condition.Burn"}),
    _state("reflect", lambda m: m.formula_damage and m.category == "Physical",
           "damage", "Reflect halves physical damage.", {"defender_side": "Condition.Reflect"},
           subject="Condition.Reflect"),
    _state("light_screen", lambda m: m.formula_damage and m.category == "Special",
           "damage", "Light Screen halves special damage.", {"defender_side": "Condition.LightScreen"},
           subject="Condition.LightScreen"),
    _state("sun", lambda m: m.formula_damage and m.type in {"Fire", "Water"},
           "damage", "Sun: Fire 1.5x, Water 0.5x.", {"weather": "Condition.Sun"}, subject="Condition.Sun"),
    _state("rain", lambda m: m.formula_damage and m.type in {"Fire", "Water"},
           "damage", "Rain: Water 1.5x, Fire 0.5x.", {"weather": "Condition.Rain"}, subject="Condition.Rain"),
    _state("grassy_terrain", lambda m: m.formula_damage and (
               m.type == "Grass" or "ReducedByGrassyTerrain" in m.flags),
           "damage", "Grassy Terrain: grounded Grass moves are boosted; flagged moves are halved.",
           {"terrain": "Condition.GrassyTerrain"}, subject="Condition.GrassyTerrain"),
    _state("electric_terrain", _typed("Electric"), "damage",
           "Electric Terrain boosts a grounded attacker's Electric moves.",
           {"terrain": "Condition.ElectricTerrain"}, subject="Condition.ElectricTerrain"),
    _state("psychic_terrain", _typed("Psychic"), "damage",
           "Psychic Terrain boosts a grounded attacker's Psychic moves.",
           {"terrain": "Condition.PsychicTerrain"}, subject="Condition.PsychicTerrain"),
    _state("misty_terrain", _typed("Dragon"), "damage",
           "Misty Terrain halves Dragon moves against a grounded target.",
           {"terrain": "Condition.MistyTerrain"}, subject="Condition.MistyTerrain"),
    _state("doubles_spread", lambda m: m.formula_damage and m.spread,
           "damage", "In a Double battle the spread move deals 0.75x to every target it hits.",
           {"format": "Double"}),
)

# Abilities and items that never change what the player's move does in a single battle.
NEUTRAL_ABILITIES = frozenset({
    "Ability.RunAway", "Ability.Pickup", "Ability.Illuminate", "Ability.Forewarn", "Ability.EarlyBird",
    "Ability.ArenaTrap", "Ability.MagnetPull", "Ability.ShedSkin", "Ability.NaturalCure",
    "Ability.Hydration", "Ability.LeafGuard", "Ability.Chlorophyll", "Ability.SwiftSwim",
    "Ability.SandVeil", "Ability.SpeedBoost", "Ability.Drizzle", "Ability.CloudNine",
    "Ability.TangledFeet", "Ability.Trace", "Ability.Download", "Ability.Synchronize",
    "Ability.Rivalry", "Ability.CuteCharm", "Ability.StickyHold", "Ability.Stench",
    "Ability.Soundproof", "Ability.IronFist", "Ability.MoldBreaker",
})
NEUTRAL_ITEMS = frozenset({"Item.Leftovers", "Item.QuickClaw", "Item.HeavyDutyBoots"})

# Known abilities the planner cannot target yet, with the reason (shown in every plan).
BLIND_SPOTS = {
    "Ability.Soundproof": "moves.json has no Sound flag, so sound moves cannot be recognised.",
    "Ability.IronFist": "moves.json has no Punch flag, so punching moves cannot be recognised.",
    "Ability.Stench": "Gen VII Stench adds a 10% flinch to damaging moves; not swept yet.",
    "Ability.Synchronize": "Passes a status back to the attacker; only status moves trigger it.",
}

ALL_RULES = DEFENDER_ABILITIES + ATTACKER_ABILITIES + DEFENDER_ITEMS + ATTACKER_ITEMS + STATES
