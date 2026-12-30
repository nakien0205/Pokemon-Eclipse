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
  move_fails        the move does nothing: no damage, no effect, and the user keeps its HP
  attacker_loses_hp draining damages the attacker instead of healing
  attacker_hurt_by_knockout knocking the target out costs the attacker 1/4 of its HP
  target_poisoned   the attacker's ability poisons the target
  target_flinches   the attacker's ability makes the target flinch
  status_passed_back the target's new status also lands on the attacker
  no_recoil         the attacker takes no recoil
  ability_stat_change the ability changes its holder's stats as ABILITY_STAT_CHANGES says
  landed_then_cured (Mold Breaker vs a CURE_ABILITIES holder) the condition lands, then the ability cures it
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


def _item(role, name, applies, check, note, setup=None, observable_if=""):
    return Rule(f"{role}.item.{name}", role, f"Item.{name}", applies, check, note, setup or {},
                observable_if=observable_if)


def _state(name, applies, check, note, setup, subject=""):
    return Rule(f"state.{name}", "state", subject, applies, check, note, setup)


def _typed(*types: str) -> Predicate:
    return lambda m: m.damaging and m.type in types


def _recoils(move: MoveFacts) -> bool:
    """Pays recoil for a hit; crash damage (Jump Kick) is paid only for a move that hits nobody."""
    return move.damaging and move.has_effect("Recoil") and not move.crash_damage


def _status_of(*conditions: str) -> Predicate:
    return lambda m: m.applies_condition(*conditions)


_KO = {"attacker_stages": {"Attack": 6, "SpecialAttack": 6}}


# Statuses Synchronize passes back (never sleep or freeze).
SYNCHRONIZED_STATUS = ("Condition.Burn", "Condition.Paralysis", "Condition.Poison", "Condition.Toxic")


# The only stat each of these abilities protects from drops.
GUARDED_STAT = {
    "Ability.HyperCutter": "Attack",
    "Ability.BigPecks": "Defense",
    "Ability.KeenEye": "Accuracy",
}

# Net direction of every stat each ability moves on its own holder.
ABILITY_STAT_CHANGES = {
    "Ability.Defiant": {"Attack": 1},
    "Ability.Justified": {"Attack": 1},
    "Ability.Rattled": {"Speed": 1},
    "Ability.WeakArmor": {"Defense": -1, "Speed": 1},
    "Ability.Steadfast": {"Speed": 1},
    "Ability.Moxie": {"Attack": 1},
}


# Entry hazards that still cost extra PP against Pressure; other moves on the opposing side do not.
PRESSURED_HAZARDS = frozenset({"Move.Spikes", "Move.ToxicSpikes", "Move.StealthRock"})


def _pressured(m) -> bool:
    """Moves that spend an extra PP while an opponent has Pressure (Gen VII)."""
    if m.target_class == "OpponentSide":
        return m.id in PRESSURED_HAZARDS
    return m.target_class in {"Field", "BothSides"} or m.targets_opponent


def _multi_hit(m) -> bool:
    """Later hits of a multi-hit move knock out past Sturdy and a used Focus Sash."""
    return "MultiHit" in m.effect_kinds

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
    _ability("defender", "DrySkin", _typed("Fire"),
             "damage", "Fire deals 1.25x.", breakable=True),
    Rule("defender.DrySkin.water", "defender", "Ability.DrySkin",
         lambda m: m.type == "Water" and m.targets_opponent,
         "immune", "Water moves heal the target by 1/4 instead.", {}, True),
    _ability("defender", "ThickFat", _typed("Fire", "Ice"),
             "damage", "Fire and Ice damage is halved.", breakable=True),
    _ability("defender", "Filter", lambda m: m.formula_damage,
             "damage", "Super-effective damage is cut to 0.75x.", breakable=True,
             observable_if="super_effective"),
    _ability("defender", "Sturdy", lambda m: m.can_knock_out and not m.one_hit_knockout and not _multi_hit(m),
             "survives_at_1", "From full HP, a knockout hit leaves 1 HP.", _KO, breakable=True),
    Rule("defender.Sturdy.ohko", "defender", "Ability.Sturdy", lambda m: m.one_hit_knockout,
         "immune", "One-hit KO moves do not affect the target.", {}, True),
    _ability("defender", "BattleArmor", lambda m: m.damaging and not m.one_hit_knockout,
             "no_critical", "Critical hits cannot happen.", {"critical": True}, breakable=True),
    _ability("defender", "ShellArmor", lambda m: m.damaging and not m.one_hit_knockout,
             "no_critical", "Critical hits cannot happen.", {"critical": True}, breakable=True),
    _ability("defender", "Multiscale", lambda m: m.formula_damage,
             "damage", "Damage to a full-HP target is halved.", breakable=True),
    _ability("defender", "MarvelScale", lambda m: m.formula_damage and m.against_defense,
             "damage", "With a major status, the target's Defense is 1.5x.",
             {"defender_status": "Condition.Burn"}, breakable=True),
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
    _ability("defender", "BigPecks", lambda m: m.lowers_target_stat("Defense"),
             "stat_drop_blocked", "The target's Defense cannot be lowered.",
             {"secondary": "hit"}, breakable=True),
    _ability("defender", "LeafGuard", lambda m: m.applies_major_status and not m.only_freezes,
             "status_blocked", "In harsh sunlight the target gets no major status.",
             {"secondary": "hit", "weather": "Condition.Sun"}, breakable=True),
    _ability("defender", "Overcoat", lambda m: "Powder" in m.flags and m.targets_opponent,
             "immune", "Powder moves do not affect the target.", breakable=True),
    _ability("defender", "Soundproof", lambda m: "Sound" in m.flags and m.targets_opponent,
             "immune", "Sound moves do not affect the target.", breakable=True),
    _ability("defender", "KeenEye", lambda m: m.lowers_target_stat("Accuracy"),
             "stat_drop_blocked", "The target's accuracy cannot be lowered.",
             {"secondary": "hit"}, breakable=True),
    _ability("defender", "Unaware", lambda m: m.formula_damage,
             "damage", "The attacker's Attack and Sp. Atk stages are ignored.",
             {"attacker_stages": {"Attack": 2, "SpecialAttack": 2}}, breakable=True),
    _ability("defender", "Competitive", lambda m: m.lowers_target_stat(),
             "damage", "A stat drop raises the target's Sp. Atk by 2.", {"secondary": "hit"}),
    _ability("defender", "Defiant", lambda m: m.lowers_target_stat(),
             "ability_stat_change", "A stat drop raises the target's Attack by 2.", {"secondary": "hit"}),
    _ability("defender", "Justified", _typed("Dark"),
             "ability_stat_change", "Dark hits raise the target's Attack by 1."),
    _ability("defender", "Rattled", _typed("Bug", "Dark", "Ghost"),
             "ability_stat_change", "Bug, Dark, and Ghost hits raise the target's Speed by 1."),
    _ability("defender", "WeakArmor", lambda m: m.damaging and m.category == "Physical",
             "ability_stat_change", "Physical hits lower Defense by 1 and raise Speed by 2."),
    _ability("defender", "Steadfast", _status_of("Condition.Flinch"),
             "ability_stat_change", "Flinching raises the target's Speed by 1.", {"secondary": "hit"}),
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
    _ability("defender", "CursedBody", lambda m: m.damaging and not m.user_faints,
             "attacker_affected", "Being hit may disable the attacker's move.", {"secondary": "hit"}),
    _ability("defender", "LiquidOoze", lambda m: m.has_effect("Drain"),
             "attacker_loses_hp", "Draining moves hurt the attacker instead."),
    _ability("defender", "Aftermath", lambda m: m.can_knock_out and m.contact and not m.has_effect("Drain"),
             "attacker_hurt_by_knockout", "A contact knockout costs the attacker 1/4 of its HP.", _KO),
    _ability("defender", "Synchronize", _status_of(*SYNCHRONIZED_STATUS),
             "status_passed_back", "Burn, paralysis, and poison are passed back to the attacker.",
             {"secondary": "hit"}),
    _ability("defender", "Pressure", _pressured,
             "pp_cost_2", "Moves aimed at the target, the whole field, or its side's hazards spend 2 PP."),
    _ability("defender", "CloudNine", lambda m: m.formula_damage and m.type in {"Fire", "Water"},
             "damage", "Rain has no effect while the target is on the field.", {"weather": "Condition.Rain"}),
    _ability("defender", "Intimidate", lambda m: m.damaging and m.category == "Physical",
             "damage", "On entry the target lowers the attacker's Attack by 1."),
)

ATTACKER_ABILITIES = (
    _ability("attacker", "Adaptability", lambda m: m.formula_damage,
             "damage", "STAB is 2x instead of 1.5x.", {"stab": True}),
    _ability("attacker", "Technician",
             lambda m: m.formula_damage and (m.power <= 60 or m.power_rule != "None"),
             "damage", "Moves of power 60 or less deal 1.5x."),
    _ability("attacker", "Reckless", lambda m: m.damaging and m.has_effect("Recoil"),
             "damage", "Recoil moves deal 1.2x."),
    _ability("attacker", "RockHead", _recoils,
             "no_recoil", "The attacker takes no recoil."),
    _ability("attacker", "MagicGuard", _recoils,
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
    _ability("attacker", "Hustle", lambda m: m.formula_damage and m.category == "Physical",
             "damage", "Physical moves deal 1.5x (and lose 20% accuracy)."),
    _ability("attacker", "SheerForce", lambda m: m.formula_damage and bool(m.secondary),
             "damage", "Moves with secondary effects deal 1.3x and lose those effects."),
    _ability("attacker", "IronFist", lambda m: m.formula_damage and "Punch" in m.flags,
             "damage", "Punching moves deal 1.2x."),
    _ability("attacker", "SolarPower", lambda m: m.formula_damage and m.category == "Special",
             "damage", "In harsh sunlight special moves deal 1.5x.", {"weather": "Condition.Sun"}),
    _ability("attacker", "SandForce", lambda m: m.formula_damage and m.type in {"Rock", "Ground", "Steel"},
             "damage", "In a sandstorm Rock, Ground, and Steel moves deal 1.3x.",
             {"weather": "Condition.Sandstorm"}),
    _ability("attacker", "Analytic", lambda m: m.formula_damage,
             "damage", "Moving after the target: power 1.3x."),
    _ability("attacker", "Unaware", lambda m: m.formula_damage,
             "damage", "The target's Defense and Sp. Def stages are ignored.",
             {"defender_stages": {"Defense": 2, "SpecialDefense": 2}}),
    _ability("attacker", "PoisonTouch", lambda m: m.damaging and m.contact,
             "target_poisoned", "Contact may poison the target.", {"secondary": "hit"}),
    _ability("attacker", "Stench", lambda m: m.damaging and m.priority >= 0 and not m.applies_condition("Condition.Flinch")
             and not m.user_faints,
             "target_flinches", "Moves without a flinch gain a 10% flinch.", {"secondary": "hit"}),
    _ability("attacker", "Moxie", lambda m: m.can_knock_out and not m.user_faints,
             "ability_stat_change", "Knocking out the target raises the attacker's Attack by 1.",
             {"attacker_stages": {"Attack": 5, "SpecialAttack": 6}, "opponent_reserve": True}),
    _ability("attacker", "Download", lambda m: m.formula_damage,
             "damage", "On entry Sp. Atk or Attack rises by 1 from the target's lower defense."),
    _ability("attacker", "Infiltrator", lambda m: m.formula_damage and m.category == "Physical",
             "damage", "Reflect does not weaken the move.", {"defender_side": "Condition.Reflect"}),
)

# Mold Breaker is paired with every breakable defender rule kept for the move.
MOLD_BREAKER = "Ability.MoldBreaker"
# Gen VII: these holders cure the condition right after it lands, so under Mold Breaker it
# lands and is then cured instead of staying on the target.
CURE_ABILITIES = frozenset({
    "Ability.Limber", "Ability.VitalSpirit", "Ability.Immunity", "Ability.Insomnia",
    "Ability.WaterVeil", "Ability.OwnTempo", "Ability.Oblivious",
})

DEFENDER_ITEMS = (
    _item("defender", "AirBalloon", lambda m: m.type == "Ground" and m.damaging,
          "immune", "A balloon holder is not hit by Ground moves."),
    _item("defender", "FocusSash", lambda m: m.can_knock_out and not _multi_hit(m),
          "survives_at_1", "From full HP, a knockout hit leaves 1 HP and uses the sash.", _KO),
    _item("defender", "SitrusBerry", lambda m: m.formula_damage,
          "damage", "Dropping to half HP or less restores 1/4 HP."),
    # A multi-hit move (Twineedle) can apply the status again after the berry is gone.
    _item("defender", "LumBerry", lambda m: (m.applies_major_status or m.applies_condition("Condition.Confusion"))
          and not _multi_hit(m),
          "status_blocked", "The berry cures the condition at once.", {"secondary": "hit"}),
)

# Held items that raise the power of one move type 1.2x (engine table: BattleItemDamageBoost.cpp).
TYPE_BOOST_ITEMS = {
    "Normal": ("SilkScarf",),
    "Fire": ("Charcoal", "FlamePlate",),
    "Water": ("MysticWater", "SplashPlate", "SeaIncense", "WaveIncense",),
    "Electric": ("Magnet", "ZapPlate",),
    "Grass": ("MiracleSeed", "MeadowPlate", "RoseIncense",),
    "Ice": ("NeverMeltIce", "IciclePlate",),
    "Fighting": ("BlackBelt", "FistPlate",),
    "Poison": ("PoisonBarb", "ToxicPlate",),
    "Ground": ("SoftSand", "EarthPlate",),
    "Flying": ("SharpBeak", "SkyPlate",),
    "Psychic": ("TwistedSpoon", "MindPlate", "OddIncense",),
    "Bug": ("SilverPowder", "InsectPlate",),
    "Rock": ("HardStone", "StonePlate", "RockIncense",),
    "Ghost": ("SpellTag", "SpookyPlate",),
    "Dragon": ("DragonFang", "DracoPlate",),
    "Dark": ("BlackGlasses", "DreadPlate",),
    "Steel": ("MetalCoat", "IronPlate",),
    "Fairy": ("PixiePlate",),
}

ATTACKER_ITEMS = (
    _item("attacker", "LifeOrb", lambda m: m.damaging,
          "damage", "Damage is 1.3x; the attacker loses 1/10 HP."),
    _item("attacker", "ChoiceBand", lambda m: m.damaging and m.category == "Physical",
          "damage", "Physical damage is 1.5x."),
    _item("attacker", "MuscleBand", lambda m: m.formula_damage and m.category == "Physical",
          "damage", "Physical moves have 1.1x power."),
    _item("attacker", "WiseGlasses", lambda m: m.formula_damage and m.category == "Special",
          "damage", "Special moves have 1.1x power."),
    _item("attacker", "ExpertBelt", lambda m: m.formula_damage,
          "damage", "Super-effective hits deal 1.2x.", observable_if="super_effective"),
) + tuple(
    _item("attacker", name, lambda m, boosted=move_type: m.formula_damage and m.type == boosted,
          "damage", f"{move_type} moves have 1.2x power.")
    for move_type, names in TYPE_BOOST_ITEMS.items() for name in names
)

STATES = (
    _state("protect", lambda m: m.targets_opponent and "BlockedByProtect" in m.flags,
           "blocked", "The target uses Protect first.", {"opponent_move": "Move.Protect"},
           subject="Condition.Protect"),
    _state("substitute", lambda m: m.targets_opponent and "BypassesSubstitute" not in m.flags,
           "hits_substitute", "The target is behind a Substitute.",
           {"defender_condition": "Condition.Substitute"}, subject="Condition.Substitute"),
    _state("semi_invulnerable_fly", lambda m: m.targets_opponent and not m.always_hits
           and "ReachesAirborneSemiInvulnerableTarget" not in m.flags,
           "misses", "The target is in the air (Fly).",
           {"defender_condition": "Condition.FlySemiInvulnerable"}, subject="Condition.FlySemiInvulnerable"),
    _state("semi_invulnerable_dig", lambda m: m.targets_opponent and not m.always_hits
           and "HitsUndergroundTargetForDoublePower" not in m.flags,
           "misses", "The target is underground (Dig).",
           {"defender_condition": "Condition.DigSemiInvulnerable"}, subject="Condition.DigSemiInvulnerable"),
    _state("underground_double_power", lambda m: "HitsUndergroundTargetForDoublePower" in m.flags,
           "damage", "The move hits an underground target with double power.",
           {"defender_condition": "Condition.DigSemiInvulnerable"}, subject="Condition.DigSemiInvulnerable"),
    _state("semi_invulnerable_dive", lambda m: m.targets_opponent and not m.always_hits
           and "HitsUnderwaterTargetForDoublePower" not in m.flags,
           "misses", "The target is underwater (Dive).",
           {"defender_condition": "Condition.DiveSemiInvulnerable"}, subject="Condition.DiveSemiInvulnerable"),
    _state("underwater_double_power", lambda m: "HitsUnderwaterTargetForDoublePower" in m.flags,
           "damage", "The move hits an underwater target with double power.",
           {"defender_condition": "Condition.DiveSemiInvulnerable"}, subject="Condition.DiveSemiInvulnerable"),
    _state("minimize", lambda m: "MinimizedTargetHitAndDamage" in m.flags,
           "damage", "A minimized target takes 2x and cannot dodge.",
           {"defender_condition": "Condition.Minimize"}, subject="Condition.Minimize"),
    _state("critical", lambda m: m.formula_damage,
           "damage", "A critical hit deals 1.5x and ignores the target's raised Defense.",
           {"critical": True, "defender_stages": {"Defense": 2, "SpecialDefense": 2}}),
    _state("raised_defense", lambda m: m.formula_damage,
           "damage", "The target's +2 defense stage reduces damage.",
           {"defender_stages": {"Defense": 2, "SpecialDefense": 2}}),
    _state("raised_special_defense", lambda m: m.formula_damage and "UsesTargetDefense" in m.damage_rules,
           "damage", "The target's +2 Sp. Def does not matter to a move that strikes Defense.",
           {"defender_stages": {"SpecialDefense": 2}}),
    _state("awake_target", lambda m: m.needs_sleeping_target,
           "immune", "The move does not affect a target that is awake.", {"defender_status": ""}),
    _state("healthy_target", lambda m: m.needs_poisoned_target,
           "move_fails", "The move fails on a target that is not poisoned.", {"defender_status": ""}),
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
    _state("hail_accuracy", lambda m: "AlwaysHitsInHail" in m.flags,
           "damage", "Hail: the move skips its accuracy check (forced miss still hits).",
           {"weather": "Condition.Hail", "accuracy": "miss"}, subject="Condition.Hail"),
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
    _state("water_sport", _typed("Fire"), "damage", "Water Sport cuts the power of Fire moves to about a third.",
           {"field_effect": "Condition.WaterSport"}, subject="Condition.WaterSport"),
    _state("mud_sport", _typed("Electric"), "damage", "Mud Sport cuts the power of Electric moves to about a third.",
           {"field_effect": "Condition.MudSport"}, subject="Condition.MudSport"),
    _state("doubles_spread", lambda m: m.formula_damage and m.spread,
           "damage", "In a Double battle the spread move deals 0.75x to every target it hits.",
           {"format": "Double"}),
)

# Abilities and items that never change what the player's move does in a single battle.
NEUTRAL_ABILITIES = frozenset({
    "Ability.RunAway", "Ability.Pickup", "Ability.Illuminate", "Ability.Forewarn", "Ability.EarlyBird",
    "Ability.ArenaTrap", "Ability.MagnetPull", "Ability.ShedSkin", "Ability.NaturalCure",
    "Ability.Hydration", "Ability.Regenerator", "Ability.RainDish", "Ability.Chlorophyll", "Ability.SwiftSwim",
    "Ability.SandVeil", "Ability.SpeedBoost", "Ability.Drizzle", "Ability.Drought", "Ability.CloudNine",
    "Ability.TangledFeet", "Ability.Trace", "Ability.Imposter", "Ability.QuickFeet", "Ability.SandRush",
    "Ability.Rivalry", "Ability.CuteCharm", "Ability.StickyHold",
    "Ability.IceBody", "Ability.SnowCloak", "Ability.MoldBreaker", "Ability.WonderSkin",
    "Ability.Unburden", "Ability.Harvest", "Ability.Unnerve", "Ability.Gluttony", "Ability.Frisk",
    "Ability.Anticipation", "Ability.FriendGuard", "Ability.Healer",
})
NEUTRAL_ITEMS = frozenset({"Item.Leftovers", "Item.QuickClaw", "Item.HeavyDutyBoots"})

# Abilities that change every battle they enter (weather, whether Berries work, or a copy of the
# other battler's ability or whole form), so no case uses their holder as an ordinary battler.
FIELD_CHANGERS = frozenset({"Ability.Drizzle", "Ability.Drought", "Ability.CloudNine", "Ability.Unnerve",
                            "Ability.Trace", "Ability.Imposter"})

# No case may put a holder of these to sleep.
SLEEPLESS_ABILITIES = frozenset({"Ability.Insomnia", "Ability.VitalSpirit"})

# No case may poison a holder of these.
POISONPROOF_ABILITIES = frozenset({"Ability.Immunity"})

# Known abilities the planner cannot target yet, with the reason (shown in every plan).
BLIND_SPOTS = {
    "Ability.WonderSkin": "Sets status moves' accuracy to 50; the sweep forces only hit or miss draws.",
}

ALL_RULES = DEFENDER_ABILITIES + ATTACKER_ABILITIES + DEFENDER_ITEMS + ATTACKER_ITEMS + STATES
