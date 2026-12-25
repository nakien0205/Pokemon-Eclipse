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
from move_sweep_rules import FIELD_CHANGERS  # noqa: E402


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

    def test_damage_boost_items_meet_only_the_moves_they_raise(self):
        cases = self.classes("Move.Earthquake")
        for item in ("SoftSand", "EarthPlate", "MuscleBand"):
            self.assertEqual("damage", cases[f"attacker.item.{item}"]["check"])
        self.assertNotIn("attacker.item.Charcoal", cases)
        self.assertNotIn("attacker.item.WiseGlasses", cases)
        belt_target = cases["attacker.item.ExpertBelt"]["defender"]["species"]
        self.assertGreater(self.catalog.effectiveness("Ground", belt_target), 1)

    def test_case_count_does_not_scale_with_species(self):
        plan = plan_move(self.catalog, "Move.Earthquake")
        self.assertLess(plan["case_count"], 100)

    def test_contact_ability_attacker_can_receive_the_status(self):
        case = self.classes("Move.Thrash")["defender.Static"]
        self.assertNotIn("Electric", self.catalog.types(case["attacker"]["species"]))
        self.assertNotEqual("Ability.Limber", case["attacker"]["ability"])

    def test_synchronize_attacker_can_receive_the_status_back(self):
        case = self.classes("Move.ThunderWave")["defender.Synchronize"]
        self.assertEqual("status_passed_back", case["check"])
        self.assertNotIn("Electric", self.catalog.types(case["attacker"]["species"]))
        self.assertNotIn("defender.Synchronize", self.classes("Move.Hypnosis"))

    def test_abilities_that_add_an_effect_target_a_receptive_species(self):
        cases = self.classes("Move.Tackle")
        self.assertFalse({"Poison", "Steel"} & set(self.catalog.types(
            cases["attacker.PoisonTouch"]["defender"]["species"])))
        self.assertNotIn(cases["attacker.Stench"]["defender"]["ability"],
                         {"Ability.InnerFocus", "Ability.ShieldDust"})
        self.assertNotIn("attacker.Stench", self.classes("Move.Bite"))
        # A move that strikes last cannot make the target flinch.
        self.assertNotIn("attacker.Stench", self.classes("Move.Revenge"))

    def test_a_move_that_strikes_last_meets_an_unraised_defense(self):
        for move, idle in (("Move.Revenge", "Move.Agility"), ("Move.Tackle", "Move.Harden")):
            self.assertEqual(idle, self.classes(move)["type.x1"]["engine"]["opponent_move"], move)

    def test_state_power_moves_always_check_technician(self):
        # Their resolved power may be 60 or less whatever the row authors.
        for move_id in ("Move.GyroBall", "Move.Hex", "Move.Flail"):
            self.assertIn("attacker.Technician", self.classes(move_id))
        self.assertNotIn("attacker.Technician", self.classes("Move.Earthquake"))

    def test_moxie_needs_a_knockout_that_does_not_end_the_battle(self):
        case = self.classes("Move.Tackle")["attacker.Moxie"]
        self.assertEqual("ability_stat_change", case["check"])
        self.assertTrue(case["engine"]["opponent_reserve"])
        self.assertLess(case["engine"]["attacker_stages"]["Attack"], 6)

    def test_stat_reaction_abilities_follow_the_move(self):
        self.assertIn("defender.Justified", self.classes("Move.NightSlash"))
        self.assertIn("defender.Rattled", self.classes("Move.ShadowBall"))
        self.assertIn("defender.WeakArmor", self.classes("Move.Tackle"))
        self.assertNotIn("defender.WeakArmor", self.classes("Move.ShadowBall"))
        self.assertIn("defender.Steadfast", self.classes("Move.Headbutt"))
        self.assertIn("defender.Defiant", self.classes("Move.Growl"))

    def test_soundproof_and_iron_fist_follow_the_move_flags(self):
        self.assertEqual("immune", self.classes("Move.Growl")["defender.Soundproof"]["check"])
        self.assertIn("defender.Soundproof", self.classes("Move.BugBuzz"))
        self.assertNotIn("defender.Soundproof", self.classes("Move.Tackle"))
        self.assertIn("attacker.IronFist", self.classes("Move.MachPunch"))
        self.assertNotIn("attacker.IronFist", self.classes("Move.Tackle"))

    def test_pressure_counts_field_moves_and_hazards_but_not_sticky_web(self):
        for move in ("Move.Tackle", "Move.RainDance", "Move.Spikes", "Move.ToxicSpikes", "Move.StealthRock"):
            self.assertIn("defender.Pressure", self.classes(move), move)
        for move in ("Move.StickyWeb", "Move.Harden", "Move.LightScreen"):
            self.assertNotIn("defender.Pressure", self.classes(move), move)

    def test_field_changing_abilities_never_hold_an_ordinary_battler(self):
        for move in ("Move.HydroPump", "Move.Flamethrower"):
            for name, case in self.classes(move).items():
                for side in ("attacker", "defender"):
                    if case[side]["ability"] in FIELD_CHANGERS:
                        self.assertEqual(case["subject"], case[side]["ability"], name)
        self.assertEqual("Condition.Rain", self.classes("Move.HydroPump")["defender.CloudNine"]["setup"]["weather"])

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

    def test_aftermath_needs_a_knockout_and_a_quarter_of_the_attackers_hp(self):
        case = self.case("attacker_hurt_by_knockout")
        def verdict(target_hp, after):
            return compare.verdict(case, {"target_hp_after": target_hp, "player_hp_before": 200,
                                          "player_hp_after": after, "problems": []}, self.earthquake, {})[0]
        self.assertEqual("PASS", verdict(0, 150))
        self.assertEqual("FAIL", verdict(0, 200))
        self.assertEqual("NOTE", verdict(5, 200))

    def test_ability_stat_change_reads_only_the_abilitys_own_events(self):
        case = {**self.case("ability_stat_change"), "subject": "Ability.WeakArmor",
                "defender": {"ability": "Ability.WeakArmor"}, "attacker": {"ability": "Ability.Blaze"}}
        def verdict(log, target_hp=50):
            return compare.verdict(case, {"event_log": log, "target_hp_after": target_hp, "problems": []},
                                   self.earthquake, {})[0]
        speed = "9 src=21/Ability.WeakArmor delta=2 stat=Speed"
        defense = "9 src=21/Ability.WeakArmor delta=-1 stat=Defense"
        self.assertEqual("PASS", verdict(f"{defense}\n{speed}"))
        self.assertEqual("FAIL", verdict(f"9 src=11/Move.Crunch delta=-1 stat=Defense\n{speed}"))
        self.assertEqual("NOTE", verdict("", target_hp=0))

    def test_single_stat_guard_ignores_other_drops(self):
        case = {**self.case("stat_drop_blocked"), "defender": {"ability": "Ability.HyperCutter"}}
        def verdict(stages):
            return compare.verdict(case, {"target_stages": stages, "problems": []}, self.earthquake, {})[0]
        self.assertEqual("PASS", verdict({"Attack": 0, "Defense": -1}))
        self.assertEqual("FAIL", verdict({"Attack": -1, "Defense": -1}))

    def test_engine_problems_are_faults(self):
        result = {"problems": ["a replay of the case produced a different event log"]}
        self.assertEqual("FAULT", compare.verdict(self.case("damage"), result, self.earthquake, {})[0])
        self.assertEqual("FAULT", compare.verdict(self.case("damage"), None, self.earthquake, {})[0])


if __name__ == "__main__":
    unittest.main()
