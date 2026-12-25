"""Judges the cases of move_sweep_item_plan.py: whether a held item did its job, and only that.

  item_raises_damage        damage equals the prediction with the item, which is above the one without
  item_raises_damage_for_hp the same, and the holder lost 1/10 of its HP
  item_leaves_damage        damage equals the prediction, which is the same without the item
  item_costs_no_hp          the move ran and the holder lost no HP
  item_blocks_hit           no damage, and the item is still held
  item_used_up_by_hit       normal damage, and the item is gone
  item_survives_at_1        a knockout hit left 1 HP, and the item is gone
  item_heals                at half HP or less, 1/4 of max HP came back, and the item is gone
  item_cures                the condition is gone, and so is the item
  item_unused               the hit landed, nothing came back, and the item is still held
"""

from __future__ import annotations

ITEM_CHECKS = frozenset({
    "item_raises_damage", "item_raises_damage_for_hp", "item_leaves_damage", "item_costs_no_hp",
    "item_blocks_hit", "item_used_up_by_hit", "item_survives_at_1", "item_heals", "item_cures", "item_unused",
})


def _verdict(ok: bool, reason: str) -> tuple[str, str]:
    return ("PASS" if ok else "FAIL"), reason


def _judge_damage(case: dict, result: dict, entry: dict) -> tuple[str, str]:
    """Compares the hit with the calculator's damage with and without the item."""
    if "without_item" not in entry:
        return "FAIL", "the calculator has no prediction to compare with"
    roll, dealt = case["roll"], result["damage_dealt"]
    expected, bare = (min(source[roll], entry["defender_max_hp"]) for source in (entry, entry["without_item"]))
    detail = f"dealt {dealt}, calculator {expected} with the item and {bare} without"
    if case["check"] == "item_leaves_damage":
        return _verdict(dealt == expected == bare, detail)
    if expected == bare and dealt == expected:
        return "NOTE", detail + ", so the boost does not show"
    ok = dealt == expected > bare
    if case["check"] == "item_raises_damage_for_hp":
        lost, cost = result["player_hp_before"] - result["player_hp_after"], max(1, result["player_max_hp"] // 10)
        ok = ok and lost == cost
        detail += f"; the holder lost {lost} HP, expected {cost}"
    return _verdict(ok, detail)


def judge_item(case: dict, result: dict, entry: dict, effect_landed: bool) -> tuple[str, str]:
    """Returns (PASS/FAIL/NOTE, reason). entry is the calculator's result for the case, or empty;
    effect_landed says whether the move's effect still shows on the target."""
    check = case["check"]
    if check in {"item_raises_damage", "item_raises_damage_for_hp", "item_leaves_damage"}:
        return _judge_damage(case, result, entry)
    if check == "item_costs_no_hp":
        lost = result["player_hp_before"] - result["player_hp_after"]
        return _verdict(lost == 0 and effect_landed, f"the holder lost {lost} HP"
                        + ("" if effect_landed else ", but the move did not work"))

    held, dealt = result["target_holds_item"], result["damage_dealt"]
    max_hp, after = result["target_max_hp"], result["target_hp_after"]
    item = "item still held" if held else "item used up"
    if check == "item_blocks_hit":
        return _verdict(dealt == 0 and held, f"dealt {dealt}, {item}")
    if check == "item_used_up_by_hit":
        if case["roll"] not in entry:
            return "FAIL", "the calculator has no prediction to compare with"
        return _verdict(dealt == entry[case["roll"]] and not held, f"dealt {dealt}, calculator "
                        f"{entry[case['roll']]}, {item}")
    if check == "item_survives_at_1":
        if entry.get(case["roll"], 0) < max_hp:
            return "NOTE", "the hit would not knock out the target, so the item is not exercised"
        return _verdict(after == 1 and not held, f"left {after} HP, {item}")
    if check == "item_heals":
        if dealt * 2 < max_hp:
            return "NOTE", f"the hit took {dealt} of {max_hp} HP, too little to trigger the item"
        healed = after - (max_hp - dealt)
        return _verdict(healed == max_hp // 4 and not held, f"healed {healed} HP, expected {max_hp // 4}, {item}")
    if check == "item_cures":
        return _verdict(not effect_landed and not held,
                        ("the condition stayed, " if effect_landed else "no condition left, ") + item)
    if check == "item_unused":
        return _verdict(dealt > 0 and after == max_hp - dealt and held,
                        f"dealt {dealt} of {max_hp} HP, {after} left, {item}")
    return "NOTE", f"no judge for check '{check}'"
