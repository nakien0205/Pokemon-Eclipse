"""Contracts of the direct held-item checks: which cases an item gets and how they are judged."""

from __future__ import annotations

import contextlib
import io
import json
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import move_sweep_compare as compare  # noqa: E402
import move_sweep_plan  # noqa: E402
from move_sweep_catalog import load_catalog  # noqa: E402
from move_sweep_item_checks import ITEM_CHECKS, judge_item  # noqa: E402
from move_sweep_item_plan import UNCHECKED_ITEMS, plan_item  # noqa: E402


class ItemPlanTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.catalog = load_catalog()

    def cases(self, item):
        """Every case of the item as (tag, move row, case)."""
        return [(case["class"].rsplit(".", 1)[1], self.catalog.moves[entry["move"]], case)
                for entry in plan_item(self.catalog, item)[0] for case in entry["cases"]]

    def test_every_held_item_has_cases_or_a_covering_test(self):
        for item in self.catalog.items:
            entries, reason = plan_item(self.catalog, item)
            self.assertNotEqual(bool(entries), item in UNCHECKED_ITEMS, item)
            self.assertNotIn("no item cases yet", reason, item)

    def test_every_checked_item_has_a_case_it_must_leave_alone(self):
        quiet = {"item_leaves_damage", "item_unused", "item_costs_no_hp", "item_used_up_by_hit"}
        for item in set(self.catalog.items) - set(UNCHECKED_ITEMS):
            checks = {case["check"] for _, _, case in self.cases(item)}
            self.assertTrue(checks & quiet and checks - quiet, item)
            self.assertLessEqual(checks, ITEM_CHECKS, item)
            self.assertLessEqual(len(self.cases(item)), 6, item)

    def test_type_booster_meets_both_categories_and_another_type(self):
        raised = [row for tag, row, _ in self.cases("Item.Charcoal") if tag == "raises"]
        self.assertEqual({("Fire", "Physical"), ("Fire", "Special")}, {(r["Type"], r["Category"]) for r in raised})
        self.assertTrue(all(r["Type"] != "Fire" for tag, r, _ in self.cases("Item.Charcoal") if tag == "leaves"))

    def test_choice_band_leaves_a_special_move_alone(self):
        self.assertEqual({"Special"}, {r["Category"] for tag, r, _ in self.cases("Item.ChoiceBand") if tag == "leaves"})

    def test_expert_belt_target_matches_each_effectiveness(self):
        wanted = {"raises": lambda x: x > 1, "leaves_neutral": lambda x: x == 1,
                  "leaves_not_very_effective": lambda x: 0 < x < 1}
        cases = self.cases("Item.ExpertBelt")
        self.assertEqual(set(wanted), {tag for tag, _, _ in cases})
        for tag, row, case in cases:
            self.assertTrue(wanted[tag](self.catalog.effectiveness(row["Type"], case["defender"]["species"])), tag)

    def test_no_battler_has_an_ability_that_changes_items(self):
        for item in self.catalog.items:
            for _, _, case in self.cases(item):
                abilities = {case["attacker"]["ability"], case["defender"]["ability"]}
                self.assertFalse(abilities & {"Ability.MagicGuard", "Ability.StickyHold", "Ability.Harvest"}, item)

    def test_sitrus_berry_target_can_be_halved_exactly(self):
        case = next(case for tag, _, case in self.cases("Item.SitrusBerry") if tag == "heals")
        self.assertEqual(1, self.catalog.species[case["defender"]["species"]]["BaseHP"] % 2)


class ItemPlanCommandTests(unittest.TestCase):
    def run_plan(self, *args):
        """Exit code, printed text, and the written plan (None when nothing was written)."""
        with tempfile.TemporaryDirectory() as folder, contextlib.redirect_stdout(io.StringIO()) as text, \
                contextlib.redirect_stderr(text):
            code = move_sweep_plan.main([*args, "--out", folder])
            path = Path(folder) / "plan.json"
            return code, text.getvalue(), json.loads(path.read_text(encoding="utf-8")) if path.exists() else None

    def test_items_and_moves_add_up(self):
        code, _, plan = self.run_plan("Move.Growl", "--items", "Item.Charcoal")
        self.assertEqual(0, code)
        self.assertEqual({None, "Item.Charcoal"}, {entry.get("item") for entry in plan["plans"]})
        self.assertIn("Move.Growl", {entry["move"] for entry in plan["plans"] if "item" not in entry})
        ids = [case["id"] for entry in plan["plans"] for case in entry["cases"]]
        self.assertEqual(len(ids), len(set(ids)))

    def test_unknown_and_bag_items_stop_before_a_plan_is_written(self):
        for item in ("Item.Nothing", "Item.HyperPotion"):
            code, text, plan = self.run_plan("--items", item)
            self.assertEqual((2, None), (code, plan))
            self.assertIn(item, text)

    def test_only_unchecked_items_is_not_a_pass(self):
        code, text, plan = self.run_plan("--items", "Item.Leftovers")
        self.assertEqual((2, None), (code, plan))
        self.assertIn("LeftoversEndTurn", text)
        code, _, plan = self.run_plan("--items", "Item.Leftovers", "Item.Charcoal")
        self.assertEqual(0, code)
        self.assertEqual(["Item.Leftovers"], [entry["item"] for entry in plan["unchecked_items"]])

    def test_changed_includes_items_and_nothing_changed_writes_no_plan(self):
        changed = {"moves.json": [], "items.json": ["Item.Charcoal"]}
        with mock.patch.object(move_sweep_plan, "_changed_rows", lambda name, rows: changed[name]):
            code, _, plan = self.run_plan("--changed")
            self.assertEqual((0, {"Item.Charcoal"}), (code, {entry["item"] for entry in plan["plans"]}))
            changed["items.json"] = []
            code, _, plan = self.run_plan("--changed")
            self.assertEqual((move_sweep_plan.NOTHING_TO_CHECK, None), (code, plan))


class ItemJudgeTests(unittest.TestCase):
    ENTRY = {"min": 50, "max": 60, "defender_max_hp": 160, "without_item": {"min": 42, "max": 50}}

    def judge(self, check, entry=None, landed=False, **result):
        full = {"damage_dealt": 0, "target_max_hp": 160, "target_hp_after": 160, "target_holds_item": True,
                "player_hp_before": 155, "player_hp_after": 155, "player_max_hp": 155, **result}
        return judge_item({"check": check, "roll": "max"}, full, self.ENTRY if entry is None else entry, landed)[0]

    def test_a_raised_hit_must_equal_the_prediction_with_the_item(self):
        self.assertEqual("PASS", self.judge("item_raises_damage", damage_dealt=60))
        self.assertEqual("FAIL", self.judge("item_raises_damage", damage_dealt=50))
        self.assertEqual("FAIL", self.judge("item_raises_damage", {}, damage_dealt=60))

    def test_a_boost_hidden_by_a_knockout_is_a_note(self):
        entry = {**self.ENTRY, "defender_max_hp": 45}
        self.assertEqual("NOTE", self.judge("item_raises_damage", entry, damage_dealt=45))

    def test_a_hit_the_item_must_leave_alone(self):
        same = {**self.ENTRY, "without_item": {"min": 50, "max": 60}}
        self.assertEqual("PASS", self.judge("item_leaves_damage", same, damage_dealt=60))
        self.assertEqual("FAIL", self.judge("item_leaves_damage", same, damage_dealt=72))
        self.assertEqual("FAIL", self.judge("item_leaves_damage", damage_dealt=60))

    def test_life_orb_must_cost_a_tenth(self):
        self.assertEqual("PASS", self.judge("item_raises_damage_for_hp", damage_dealt=60, player_hp_after=140))
        self.assertEqual("FAIL", self.judge("item_raises_damage_for_hp", damage_dealt=60))
        self.assertEqual("PASS", self.judge("item_costs_no_hp", landed=True))
        self.assertEqual("FAIL", self.judge("item_costs_no_hp", landed=True, player_hp_after=140))

    def test_berries_must_work_and_be_used_up(self):
        healed = {"damage_dealt": 80, "target_hp_after": 120}
        self.assertEqual("PASS", self.judge("item_heals", target_holds_item=False, **healed))
        self.assertEqual("FAIL", self.judge("item_heals", **healed))
        self.assertEqual("FAIL", self.judge("item_heals", target_holds_item=False, damage_dealt=80, target_hp_after=80))
        self.assertEqual("NOTE", self.judge("item_heals", damage_dealt=20, target_hp_after=140))
        self.assertEqual("PASS", self.judge("item_cures", target_holds_item=False))
        self.assertEqual("FAIL", self.judge("item_cures"))  # nothing landed, so nothing was cured

    def test_sash_and_balloon(self):
        knockout = {**self.ENTRY, "max": 200}
        self.assertEqual("PASS", self.judge("item_survives_at_1", knockout, target_hp_after=1, target_holds_item=False))
        self.assertEqual("FAIL", self.judge("item_survives_at_1", knockout, target_hp_after=0, target_holds_item=False))
        self.assertEqual("NOTE", self.judge("item_survives_at_1", target_hp_after=100))
        self.assertEqual("PASS", self.judge("item_blocks_hit"))
        self.assertEqual("FAIL", self.judge("item_blocks_hit", damage_dealt=60))
        self.assertEqual("PASS", self.judge("item_used_up_by_hit", damage_dealt=60, target_holds_item=False))
        self.assertEqual("FAIL", self.judge("item_used_up_by_hit", damage_dealt=60))

    def test_unused_item_must_stay(self):
        hit = {"damage_dealt": 20, "target_hp_after": 140}
        self.assertEqual("PASS", self.judge("item_unused", **hit))
        self.assertEqual("FAIL", self.judge("item_unused", target_holds_item=False, **hit))
        self.assertEqual("FAIL", self.judge("item_unused"))  # the hit never landed

    def test_report_lists_item_passes_and_unchecked_items(self):
        catalog = load_catalog()
        entries, _ = plan_item(catalog, "Item.Charcoal")
        case = entries[0]["cases"][-1]
        doc = {"plans": [{**entries[0], "cases": [case]}],
               "unchecked_items": [{"item": "Item.Leftovers", "reason": "end of turn"}]}
        engine = {"cases": [{"id": case["id"], "problems": [], "damage_dealt": 60}]}
        report, totals = compare.build_report(doc, {case["id"]: self.ENTRY}, engine, catalog)
        self.assertEqual(1, totals["PASS"])
        self.assertIn("## Item.Charcoal: 1 PASS", report)
        self.assertIn("dealt 60, calculator 60 with the item and 50 without", report)
        self.assertIn("`Item.Leftovers`: end of turn", report)


if __name__ == "__main__":
    unittest.main()
