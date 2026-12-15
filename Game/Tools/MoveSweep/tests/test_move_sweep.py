"""Planner and comparer contracts of the move interaction sweep."""

from __future__ import annotations

import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import move_sweep_compare as compare  # noqa: E402
from move_sweep_catalog import load_catalog  # noqa: E402
from move_sweep_move_facts import move_facts  # noqa: E402
from move_sweep_plan import plan_move  # noqa: E402


class MoveSweepPlanTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.catalog = load_catalog()

    def classes(self, move_id):
        return {case["class"]: case for case in plan_move(self.catalog, move_id)["cases"]}

    def test_every_catalog_ability_and_item_is_classified(self):
        self.assertEqual([], plan_move(self.catalog, "Move.Tackle")["unclassified"])

    def test_ground_move_covers_airborne_and_levitate_classes(self):
        cases = self.classes("Move.Earthquake")
        self.assertEqual("immune", cases["type.x0"]["check"])
        self.assertIn("Flying", self.catalog.types(cases["type.x0"]["defender"]["species"]))
        self.assertEqual("immune", cases["defender.Levitate"]["check"])
        self.assertEqual("Ability.MoldBreaker", cases["defender.Levitate+MoldBreaker"]["attacker"]["ability"])
        self.assertEqual("immune", cases["defender.item.AirBalloon"]["check"])

    def test_case_count_does_not_scale_with_species(self):
        plan = plan_move(self.catalog, "Move.Earthquake")
        self.assertLess(plan["case_count"], 100)

    def test_contact_ability_attacker_can_receive_the_status(self):
        case = self.classes("Move.Thrash")["defender.Static"]
        self.assertNotIn("Electric", self.catalog.types(case["attacker"]["species"]))
        self.assertNotEqual("Ability.Limber", case["attacker"]["ability"])

    def test_setup_states_become_a_faster_target_setup_move(self):
        engine = self.classes("Move.Earthquake")["state.substitute"]["engine"]
        self.assertEqual("Move.Substitute", engine["opponent_move"])
        self.assertTrue(engine["opponent_first"])

    def test_status_move_respecting_type_immunity_gets_an_immune_case(self):
        self.assertEqual("immune", self.classes("Move.ThunderWave")["type.x0"]["check"])


class MoveSweepCompareTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.catalog = load_catalog()
        cls.earthquake = move_facts(cls.catalog.moves["Move.Earthquake"])

    @staticmethod
    def case(check, roll="max", engine_rule=True):
        return {"id": "x", "check": check, "roll": roll, "setup": {}, "engine_rule": engine_rule,
                "class": "c", "attacker": {}, "defender": {"ability": "Ability.Torrent"}}

    def test_damage_must_equal_the_oracle_roll_capped_at_max_hp(self):
        oracle = {"x": {"min": 49, "max": 58, "defender_max_hp": 170}}
        self.assertEqual("PASS", compare.verdict(self.case("damage"), {"damage_dealt": 58, "problems": []},
                                                 self.earthquake, oracle)[0])
        self.assertEqual("FAIL", compare.verdict(self.case("damage"), {"damage_dealt": 57, "problems": []},
                                                 self.earthquake, oracle)[0])
        capped = {"x": {"min": 220, "max": 264, "defender_max_hp": 125}}
        self.assertEqual("PASS", compare.verdict(self.case("damage"), {"damage_dealt": 125, "problems": []},
                                                 self.earthquake, capped)[0])

    def test_missing_engine_rule_is_a_gap_not_a_failure(self):
        result = {"critical": True, "problems": []}
        self.assertEqual("GAP", compare.verdict(self.case("no_critical", engine_rule=False), result,
                                                self.earthquake, {})[0])

    def test_engine_problems_are_faults(self):
        result = {"problems": ["a replay of the case produced a different event log"]}
        self.assertEqual("FAULT", compare.verdict(self.case("damage"), result, self.earthquake, {})[0])
        self.assertEqual("FAULT", compare.verdict(self.case("damage"), None, self.earthquake, {})[0])


if __name__ == "__main__":
    unittest.main()
