"""The record of one planned engine run, and the setup the engine runner reads from it."""

from __future__ import annotations

from move_sweep_move_facts import MoveFacts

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
    "Condition.WaterSport": "Move.WaterSport", "Condition.MudSport": "Move.MudSport",
}


def engine_setup(setup: dict, roll: str, idle_move: str = "Move.Harden") -> dict:
    """Translates a case's setup into what the engine runner does: sides' extras, setup move, dice."""
    setup_condition = next((setup[k] for k in ("defender_condition", "defender_side", "weather", "terrain",
                                              "field_effect")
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


def idle_move(move: MoveFacts) -> str:
    """The opponent's do-nothing move. A weak attack without contact for Sucker Punch, which needs one; Agility when Harden would change the result: it hides a
    Defense drop, and it comes before a negative-priority move strikes."""
    if move.needs_attacking_target:
        return "Move.Swift"
    harden_matters = move.lowers_target_stat("Defense") or move.priority < 0
    return "Move.Agility" if harden_matters else "Move.Harden"


def make_case(move: MoveFacts, class_id: str, check: str, note: str, attacker: dict, defender: dict,
              setup: dict, roll: str, engine_rule: bool, subject: str) -> dict:
    """One planned engine run of the move."""
    return {
        "id": f"{move.id}|{class_id}|{roll}",
        "class": class_id, "check": check, "note": note,
        "attacker": attacker, "defender": defender,
        "setup": dict(setup), "roll": roll,
        "engine": engine_setup(setup, roll, idle_move(move)),
        "engine_rule": engine_rule, "subject": subject,
    }
