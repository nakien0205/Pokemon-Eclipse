"""Judges every engine run of the move sweep and writes the report.

Reads out/plan.json, out/oracle.json, and out/engine.json; writes out/report.md and prints a
summary. Each case gets one verdict:
  PASS     the engine did what the case's check expects
  FAIL     it did not (a bug in the move or the engine)
  GAP      it did not, and the case needs an ability/item the engine has no rule for yet
  FAULT    the engine run itself broke (could not run, out-of-range state, replay differs)
  NOTE     the check could not be observed (for example, the hit was too weak to test Sturdy)
Exit code: 0 when nothing is FAIL or FAULT, else 1.

Usage: python move_sweep_compare.py [--out DIR]
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path

from move_sweep_catalog import load_catalog
from move_sweep_item_checks import ITEM_CHECKS, judge_item
from move_sweep_move_facts import FORCED_RANDOM_LEVEL_DAMAGE, MoveFacts, move_facts
from move_sweep_rules import ABILITY_STAT_CHANGES, GUARDED_STAT, SYNCHRONIZED_STATUS

DEFAULT_OUT = Path(__file__).resolve().parent / "out"
CONTACT_STATUS = {
    "Ability.Static": {"Condition.Paralysis"},
    "Ability.PoisonPoint": {"Condition.Poison"},
    "Ability.FlameBody": {"Condition.Burn"},
    "Ability.EffectSpore": {"Condition.Poison", "Condition.Paralysis", "Condition.Sleep"},
}
MAJOR_STATUS = {"Condition.Burn", "Condition.Paralysis", "Condition.Sleep", "Condition.Freeze",
                "Condition.Poison", "Condition.Toxic"}


def _damage(result: dict) -> int:
    return result.get("damage_dealt", 0)


def effect_landed(move: MoveFacts, result: dict) -> bool:
    """Whether any of the move's target effects shows on the target after the run."""
    for effect in move.target_effects:
        if effect.kind == "ApplyCondition":
            condition = effect.condition
            if condition == "Condition.Flinch" and result.get("target_flinched"):
                return True
            if condition == "Condition.Confusion" and result.get("target_confused"):
                return True
            if condition in MAJOR_STATUS and result.get("target_status") == condition:
                return True
            if condition == "Condition.Poison" and result.get("target_status") == "Condition.Toxic":
                return True
            if condition in result.get("target_volatiles", []):
                return True
        elif effect.kind == "ModifyStatStage" and result.get("target_stages", {}).get(effect.stat, 0) != 0:
            return True
    return False


def landed_then_cured(case: dict, move: MoveFacts, result: dict) -> bool:
    """Whether the move's condition landed and the defender's ability then removed it (event log)."""
    conditions = {e.condition for e in move.target_effects if e.kind == "ApplyCondition"}
    if "Condition.Poison" in conditions:
        conditions.add("Condition.Toxic")
    cure_source = f"/{case['defender']['ability']} "
    landed = set()
    for line in result.get("event_log", "").splitlines():
        condition = next((c for c in conditions if line.endswith(f" cond={c}")), None)
        if condition is None:
            continue
        if f"/{move.id} " in line and " delta=1 " in line:
            landed.add(condition)
        elif condition in landed and cure_source in line and " delta=-1 " in line:
            return not effect_landed(move, result)
    return False


def ability_stat_totals(ability: str, result: dict) -> dict[str, int]:
    """Net stage change of every stat the ability itself moved (event log)."""
    totals: Counter = Counter()
    pattern = re.compile(rf"/{re.escape(ability)} delta=(-?\d+) stat=(\w+)")
    for line in result.get("event_log", "").splitlines():
        if found := pattern.search(line):
            totals[found[2]] += int(found[1])
    return dict(totals)


def _expected_damage(case: dict, oracle: dict, move: MoveFacts, result: dict) -> int | None:
    # The oracle answers 0 for these two, so their damage is worked out here.
    if move.hp_difference:
        return result["target_max_hp"] - result["player_hp_before"]
    if move.random_level_damage:
        return min(FORCED_RANDOM_LEVEL_DAMAGE, result["target_max_hp"])
    entry = oracle.get(case["id"])
    if not entry or "error" in entry:
        return None
    value = entry["min"] if case["roll"] == "min" else entry["max"]
    return min(value, entry["defender_max_hp"] - (0 if move.can_knock_out else 1))


def _would_ko(case: dict, oracle: dict) -> bool | None:
    entry = oracle.get(case["id"])
    if not entry or "error" in entry:
        return None
    value = entry["min"] if case["roll"] == "min" else entry["max"]
    return value >= entry["defender_max_hp"]


def judge(case: dict, result: dict, move: MoveFacts, oracle: dict) -> tuple[str, str]:
    """Returns (PASS/FAIL/NOTE, reason) for one case, before engine-gap and fault handling."""
    check = case["check"]
    damage = _damage(result)

    if check in ITEM_CHECKS:
        return judge_item(case, result, oracle.get(case["id"], {}), effect_landed(move, result))

    if check == "damage":
        if "targets" in result:
            expected = _expected_damage(case, oracle, move, result)
            got = {t["slot"]: t["hp_lost"] for t in result["targets"]}
            want = {"opponent_left": expected, "opponent_right": expected,
                    "ally": expected if move.hits_ally else 0}
            ok = expected is not None and got == want
            return ("PASS" if ok else "FAIL"), f"spread HP lost {got}, expected {want}"
        # An Immunity event after the hit (a secondary status the target's type blocks) still connected.
        if result.get("missed") or result.get("unreachable") or (result.get("immune") and damage == 0):
            return "FAIL", "the move did not connect"
        fainted = result.get("target_hp_after", 1) == 0  # no secondary effect on a fainted target
        if (case["setup"].get("secondary") == "hit" and move.secondary and not fainted
                and not effect_landed(move, result)):
            return "FAIL", "the forced secondary effect did not land"
        if case["setup"].get("secondary") == "miss" and move.secondary and effect_landed(move, result):
            return "FAIL", "the secondary effect landed although its roll was forced to fail"
        expected = _expected_damage(case, oracle, move, result)
        if expected is None:
            return ("PASS" if damage > 0 else "FAIL"), f"dealt {damage} (no oracle for this move)"
        return ("PASS" if damage == expected else "FAIL"), f"dealt {damage}, oracle {expected}"

    if check == "landed_then_cured":
        ok = landed_then_cured(case, move, result)
        return ("PASS" if ok else "FAIL"), ("the effect landed, then the ability cured it" if ok
                                            else "the effect did not land and get cured")

    if check == "effect_applied":
        if move.target_effects:
            ok = effect_landed(move, result)
            return ("PASS" if ok else "FAIL"), "effect landed" if ok else "the effect did not land"
        ok = result.get("move_failures", 0) == 0
        return ("PASS" if ok else "FAIL"), "the move ran" if ok else "the move failed"

    if check == "immune":
        ok = damage == 0 and not effect_landed(move, result)
        return ("PASS" if ok else "FAIL"), f"dealt {damage}, effect {'landed' if effect_landed(move, result) else 'absent'}"

    if check == "blocked":
        ok = damage == 0 and not effect_landed(move, result)
        return ("PASS" if ok else "FAIL"), f"dealt {damage} through Protect" if not ok else "blocked"

    if check == "hits_substitute":
        cost = result["target_max_hp"] // 4
        ok = result["target_hp_after"] == result["target_max_hp"] - cost and not effect_landed(move, result)
        return ("PASS" if ok else "FAIL"), (f"target HP {result['target_hp_after']}/{result['target_max_hp']} "
                                           f"(only the {cost} HP Substitute cost expected)")

    if check == "misses":
        ok = damage == 0 and (result.get("missed") or result.get("unreachable")) and not effect_landed(move, result)
        return ("PASS" if ok else "FAIL"), "missed" if ok else f"connected (dealt {damage})"

    if check == "survives_at_1":
        ko = _would_ko(case, oracle)
        if ko is False:
            return "NOTE", "the hit would not knock out the target, so the survival rule is not exercised"
        # The move's own damage: a later self-hit (e.g. its confusion) may still faint the target.
        left = result["target_max_hp"] - result["damage_dealt"]
        ok = left == 1
        return ("PASS" if ok else "FAIL"), f"the hit left {left} HP, expected 1"

    if check == "no_critical":
        ok = not result.get("critical")
        return ("PASS" if ok else "FAIL"), "no critical hit" if ok else "a critical hit happened"

    if check in {"secondary_blocked", "status_blocked"}:
        ok = not effect_landed(move, result)
        return ("PASS" if ok else "FAIL"), "blocked" if ok else "the effect landed"

    if check == "stat_drop_blocked":
        # Some abilities guard one stat; a move like Tickle still lowers the others.
        guarded = GUARDED_STAT.get(case["defender"]["ability"])
        lowered = [k for k, v in result.get("target_stages", {}).items()
                   if v < 0 and guarded in (None, k)]
        return ("PASS" if not lowered else "FAIL"), f"lowered stats: {lowered or 'none'}"

    if check == "pp_cost_2":
        return ("PASS" if result.get("pp_spent") == 2 else "FAIL"), f"spent {result.get('pp_spent')} PP"

    if check == "attacker_affected":
        ability = case["defender"]["ability"]
        if ability == "Ability.CursedBody":
            ok = "Condition.Disable" in result.get("player_volatiles", [])
            return ("PASS" if ok else "FAIL"), "attacker's move disabled" if ok else "no Disable on the attacker"
        status = result.get("player_status", "")
        ok = status in CONTACT_STATUS.get(ability, set())
        return ("PASS" if ok else "FAIL"), f"attacker status '{status or 'none'}'"

    if check == "move_fails":
        # A prevented move (Damp) publishes no damage, no effect, and costs the user no HP.
        ok = (damage == 0 and not effect_landed(move, result)
              and result["player_hp_after"] == result["player_hp_before"])
        return ("PASS" if ok else "FAIL"), ("the move failed" if ok else
                                           f"the move ran (dealt {damage}, user HP "
                                           f"{result['player_hp_before']} -> {result['player_hp_after']})")

    if check == "attacker_loses_hp":
        ok = result["player_hp_after"] < result["player_hp_before"]
        return ("PASS" if ok else "FAIL"), f"attacker HP {result['player_hp_before']} -> {result['player_hp_after']}"

    if check == "attacker_hurt_by_knockout":
        if result.get("target_hp_after", 1) > 0:
            return "NOTE", "the hit did not knock out the target, so the knockout rule is not exercised"
        lost = result["player_hp_before"] - result["player_hp_after"]
        ok = lost >= max(1, result["player_hp_before"] // 4)
        return ("PASS" if ok else "FAIL"), f"attacker lost {lost} of {result['player_hp_before']} HP"

    if check in {"target_poisoned", "target_flinches", "status_passed_back"} and result.get("target_hp_after", 1) == 0:
        return "NOTE", "the hit knocked out the target, so the added effect is not exercised"

    if check == "target_poisoned":
        ok = result.get("target_status") == "Condition.Poison"
        return ("PASS" if ok else "FAIL"), f"target status '{result.get('target_status') or 'none'}'"

    if check == "target_flinches":
        ok = bool(result.get("target_flinched"))
        return ("PASS" if ok else "FAIL"), "the target flinched" if ok else "the target did not flinch"

    if check == "status_passed_back":
        landed, passed = result.get("target_status", ""), result.get("player_status", "")
        ok = landed in SYNCHRONIZED_STATUS and passed == landed
        return ("PASS" if ok else "FAIL"), f"target '{landed or 'none'}', attacker '{passed or 'none'}'"

    if check == "ability_stat_change":
        attacks = case["attacker"]["ability"] == case["subject"]
        knocked_out = result.get("target_hp_after", 1) == 0
        if attacks != knocked_out:
            return "NOTE", ("the hit did not knock out the target, so the knockout rule is not exercised" if attacks
                            else "the hit knocked out the target, so its ability is not exercised")
        totals = ability_stat_totals(case["subject"], result)
        expected = ABILITY_STAT_CHANGES[case["subject"]]
        ok = totals.keys() == expected.keys() and all(totals[s] * sign > 0 for s, sign in expected.items())
        return ("PASS" if ok else "FAIL"), f"ability stat changes {totals or 'none'}, expected signs {expected}"

    if check == "no_recoil":
        ok = result["player_hp_after"] == result["player_hp_before"]
        return ("PASS" if ok else "FAIL"), f"attacker HP {result['player_hp_before']} -> {result['player_hp_after']}"

    return "NOTE", f"no judge for check '{check}'"


def verdict(case: dict, result: dict | None, move: MoveFacts, oracle: dict) -> tuple[str, str]:
    if result is None:
        return "FAULT", "the engine did not report this case (rebuild or re-import data?)"
    if result.get("problems"):
        return "FAULT", "; ".join(result["problems"])
    entry = oracle.get(case["id"], {})
    if "error" in entry:
        return "FAULT", f"oracle error: {entry['error']}"
    status, reason = judge(case, result, move, oracle)
    if status == "FAIL" and not case["engine_rule"]:
        return "GAP", reason
    return status, reason


def _short(side: dict) -> str:
    return f"{side['species'].split('.')[1]}({side['ability'].split('.')[1]})"


def _item_section(plan_doc: dict, results: dict, oracle: dict, catalog, totals: Counter) -> list[str]:
    """One line per item case, passes included: an item is named to see that it was really checked."""
    by_item: dict[str, list[dict]] = defaultdict(list)
    for plan in plan_doc["plans"]:
        if "item" in plan:
            by_item[plan["item"]].append(plan)
    lines = []
    for item, plans in by_item.items():
        rows, counts = [], Counter()
        for plan in plans:
            move = move_facts(catalog.moves[plan["move"]])
            for case in plan["cases"]:
                status, reason = verdict(case, results.get(case["id"]), move, oracle)
                counts[status] += 1
                rows.append(f"- {status}: {move.id} ({case['roll']} roll), {_short(case['attacker'])} -> "
                            f"{_short(case['defender'])}. {case['note']} Result: {reason}.")
        totals.update(counts)
        lines += [f"## {item}: {_counted(counts)}", "", *rows, ""]
    if plan_doc.get("unchecked_items"):
        lines += ["## Items not checked here", "",
                  *[f"- `{entry['item']}`: {entry['reason']}" for entry in plan_doc["unchecked_items"]], ""]
    return lines


def _counted(counts: Counter) -> str:
    return ", ".join(f"{counts[k]} {k}" for k in ("PASS", "FAIL", "FAULT", "GAP", "NOTE") if counts[k])


def build_report(plan_doc: dict, oracle: dict, engine: dict, catalog) -> tuple[str, Counter]:
    results = {r["id"]: r for r in engine.get("cases", [])}
    totals: Counter = Counter()
    lines = ["# Move sweep report", ""]
    gaps_by_subject: dict[str, set] = defaultdict(set)
    move_plans = [plan for plan in plan_doc["plans"] if "item" not in plan]
    lines += [line for note in plan_doc.get("notes", []) for line in (note, "")]
    lines += _item_section(plan_doc, results, oracle, catalog, totals)
    for plan in move_plans:
        move = move_facts(catalog.moves[plan["move"]])
        rows, counts = [], Counter()
        for case in plan["cases"]:
            status, reason = verdict(case, results.get(case["id"]), move, oracle)
            counts[status] += 1
            if status == "GAP":
                gaps_by_subject[case["class"].split("+")[0]].add(plan["move"])
            if status != "PASS":
                rows.append(f"| {status} | `{case['class']}` ({case['roll']}) | {case['check']} | "
                            f"{_short(case['attacker'])} -> {_short(case['defender'])} | {reason} |")
        totals.update(counts)
        lines += [f"## {plan['move']}: {_counted(counts)}", ""]
        if rows:
            lines += ["| Verdict | Class | Check | Attacker -> Defender | Detail |", "| --- | --- | --- | --- | --- |",
                      *rows, ""]
        for item in plan["skipped"]:
            lines.append(f"- Skipped `{item['class']}`: {item['reason']}")
        lines.append("")
    if gaps_by_subject:
        lines += ["## Engine rules missing (GAP)", ""]
        lines += [f"- `{subject}`: {len(moves)} move(s)" for subject, moves in sorted(gaps_by_subject.items())]
        lines.append("")
    unclassified = move_plans[0]["unclassified"] if move_plans else []
    if unclassified:
        lines += ["## Unclassified catalog content", "",
                  "Give each a rule in `move_sweep_rules.py` or mark it neutral:", "",
                  *[f"- `{item}`" for item in unclassified], ""]
    return "\n".join(lines), totals


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--out", type=Path, default=DEFAULT_OUT)
    args = parser.parse_args(argv)
    plan_doc = json.loads((args.out / "plan.json").read_text(encoding="utf-8"))
    oracle_path = args.out / "oracle.json"
    oracle = json.loads(oracle_path.read_text(encoding="utf-8"))["results"] if oracle_path.exists() else {}
    engine = json.loads((args.out / "engine.json").read_text(encoding="utf-8"))
    report, totals = build_report(plan_doc, oracle, engine, load_catalog())
    (args.out / "report.md").write_text(report, encoding="utf-8")
    items = {p["item"] for p in plan_doc["plans"] if "item" in p}
    moves = sum("item" not in p for p in plan_doc["plans"])
    print(f"Move sweep: {moves} move(s), {len(items)} item(s), {_counted(totals)} -> {args.out / 'report.md'}")
    for entry in plan_doc.get("unchecked_items", []):
        print(f"Not checked here: {entry['item']} {entry['reason']}")
    return 1 if totals["FAIL"] or totals["FAULT"] else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
