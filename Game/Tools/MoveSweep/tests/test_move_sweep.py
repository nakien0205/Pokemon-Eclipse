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

    def test_a_status_cure_has_a_status_to_cure(self):
        for move, status in (("Move.Refresh", "Condition.Burn"), ("Move.Haze", "")):
            self.assertEqual(status, self.classes(move)["baseline"]["engine"]["attacker_status"], move)

    def test_tri_attack_is_judged_by_its_forced_pick(self):
        cases = self.classes("Move.TriAttack")
        self.assertEqual("secondary_blocked", cases["defender.ShieldDust"]["check"])
        self.assertEqual("status_blocked", cases["defender.WaterVeil"]["check"])
        self.assertNotIn("defender.Limber", cases)

    def test_magnitude_uses_the_forced_roll(self):
        self.assertEqual(70, plan_move(self.catalog, "Move.Magnitude")["facts"]["power"])

    def test_freeze_dry_groups_water_types_as_weak(self):
        cases = self.classes("Move.FreezeDry")
        self.assertIn("type.x4", cases)
        for name, case in cases.items():
            if name in {"type.x0.5", "type.x0.25"}:
                self.assertNotIn("Water", self.catalog.types(case["defender"]["species"]))

    def test_psyshock_meets_a_target_with_only_special_defense_raised(self):
        case = self.classes("Move.Psyshock")["state.raised_special_defense"]
        self.assertEqual({"SpecialDefense": 2}, case["engine"]["defender_stages"])
        self.assertNotIn("state.raised_special_defense", self.classes("Move.Psychic"))

    def test_false_swipe_has_no_knockout_cases(self):
        cases = self.classes("Move.FalseSwipe")
        for name in ("defender.Sturdy", "defender.Aftermath", "attacker.Moxie", "defender.item.FocusSash"):
            self.assertNotIn(name, cases)

    def test_dream_eater_targets_sleep_and_never_act_first(self):
        cases = self.classes("Move.DreamEater")
        for name, case in cases.items():
            asleep = "" if name == "state.awake_target" else "Condition.Sleep"
            self.assertEqual(asleep, case["engine"]["defender_status"], name)
            self.assertFalse(case["engine"]["opponent_first"], name)
            self.assertNotIn(case["defender"]["ability"], {"Ability.Insomnia", "Ability.VitalSpirit"})
        self.assertEqual("immune", cases["state.awake_target"]["check"])
        self.assertNotIn("state.protect", cases)

    def test_sucker_punch_meets_a_target_about_to_attack(self):
        plan = plan_move(self.catalog, "Move.SuckerPunch")
        self.assertEqual({"Move.Swift"}, {case["engine"]["opponent_move"] for case in plan["cases"]})
        self.assertFalse(any(case["engine"]["opponent_first"] for case in plan["cases"]))
        self.assertIn("the target must still be about to attack", {s["reason"] for s in plan["skipped"]})

    def test_crash_damage_is_not_recoil_but_reckless_still_counts_it(self):
        cases = self.classes("Move.JumpKick")
        self.assertIn("attacker.Reckless", cases)
        self.assertNotIn("attacker.RockHead", cases)
        self.assertNotIn("attacker.MagicGuard", cases)
        self.assertIn("attacker.RockHead", self.classes("Move.DoubleEdge"))

    def test_endeavor_users_start_with_less_hp_than_the_target(self):
        cases = self.classes("Move.Endeavor")
        self.assertEqual({3}, {case["engine"]["attacker_hp_divisor"] for case in cases.values()})
        self.assertNotIn("attacker.Moxie", cases)  # it never knocks out

    def test_teleport_is_not_judged_in_a_trainer_battle(self):
        plan = plan_move(self.catalog, "Move.Teleport")
        self.assertEqual([], plan["cases"])
        self.assertEqual(1, len(plan["skipped"]))

    def test_a_move_that_costs_the_user_skips_effects_on_the_user(self):
        cases = self.classes("Move.FinalGambit")
        for absent in ("defender.CursedBody", "attacker.Moxie", "attacker.Stench", "defender.Damp"):
            self.assertNotIn(absent, cases)

    def test_sheer_cold_does_not_affect_ice_types(self):
        case = self.classes("Move.SheerCold")["type.x0"]
        self.assertEqual("immune", case["check"])
        self.assertIn("Ice", self.catalog.types(case["defender"]["species"]))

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

    def test_nightmare_and_snore_start_the_needed_battler_asleep(self):
        nightmare = self.classes("Move.Nightmare")
        self.assertTrue(nightmare)
        self.assertEqual("Condition.Sleep", nightmare["baseline"]["setup"]["defender_status"])
        snore = self.classes("Move.Snore")
        self.assertTrue(snore)
        self.assertEqual("Condition.Sleep", snore["type.x1"]["setup"]["attacker_status"])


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

    def test_damage_the_oracle_does_not_know_is_worked_out_here(self):
        oracle = {"x": {"min": 0, "max": 0, "defender_max_hp": 170}}
        for name, dealt in (("Endeavor", 120), ("Psywave", 25)):
            move = move_facts(self.catalog.moves["Move." + name])
            for damage, verdict in ((dealt, "PASS"), (dealt - 1, "FAIL")):
                result = {"damage_dealt": damage, "target_max_hp": 170, "player_hp_before": 50, "problems": []}
                self.assertEqual(verdict, compare.verdict(self.case("damage"), result, move, oracle)[0], name)

    def test_added_effects_that_cannot_show_are_not_expected(self):
        classes = lambda move: {c["class"]: c for c in plan_move(catalog, move)["cases"]}
        catalog = load_catalog()
        self.assertNotIn("defender.LeafGuard", classes("Move.FreezeDry"))
        twineedle = classes("Move.Twineedle")
        self.assertNotIn("defender.item.LumBerry", twineedle)
        self.assertEqual("damage", twineedle["defender.ShellArmor+MoldBreaker"]["check"])
        self.assertEqual({"Attack": 2}, classes("Move.FellStinger")["attacker.Moxie"]["engine"]["attacker_stages"])

    def test_burn_up_is_only_given_to_fire_types(self):
        catalog = load_catalog()
        cases = plan_move(catalog, "Move.BurnUp")["cases"]
        self.assertTrue(cases)
        self.assertEqual([], [c["class"] for c in cases if "Fire" not in catalog.types(c["attacker"]["species"])])

    def test_batch30_moves_plan_only_observable_cases(self):
        catalog = load_catalog()
        self.assertEqual([], plan_move(catalog, "Move.Conversion")["cases"])
        self.assertEqual([], plan_move(catalog, "Move.Conversion2")["cases"])
        soak = plan_move(catalog, "Move.Soak")["cases"]
        self.assertTrue(soak)
        self.assertEqual([], [c["class"] for c in soak if catalog.types(c["defender"]["species"]) == ("Water",)])
        camo = plan_move(catalog, "Move.Camouflage")["cases"]
        self.assertTrue(camo)
        self.assertNotEqual(("Normal",), catalog.types(camo[0]["attacker"]["species"]))
        role_play = plan_move(catalog, "Move.RolePlay")["cases"]
        self.assertTrue(role_play)
        self.assertEqual([], [
            c["class"] for c in role_play
            if c["defender"]["ability"] == c["attacker"]["ability"]
            or c["defender"]["ability"] in {"Ability.Trace", "Ability.Imposter"}
        ])

    def test_moves_that_reach_a_flying_target_have_no_fly_miss_case(self):
        classes = {c["class"] for c in plan_move(load_catalog(), "Move.SmackDown")["cases"]}
        self.assertNotIn("state.semi_invulnerable_fly", classes)
        self.assertIn("state.semi_invulnerable_dig", classes)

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

    def test_stockpile_spenders_are_skipped_by_sweep(self):
        for move_id in ("Move.SpitUp", "Move.Swallow"):
            plan = plan_move(self.catalog, move_id)
            self.assertEqual([], plan["cases"], move_id)
            self.assertTrue(plan["skipped"], move_id)

    def test_venom_drench_poisons_targets_and_tests_healthy_target(self):
        cases = {c["class"]: c for c in plan_move(self.catalog, "Move.VenomDrench")["cases"]}
        self.assertEqual("Condition.Poison", cases["baseline"]["engine"]["defender_status"])
        self.assertEqual("move_fails", cases["state.healthy_target"]["check"])
        self.assertEqual("", cases["state.healthy_target"]["engine"]["defender_status"])
        for name, case in cases.items():
            self.assertNotEqual("Ability.Immunity", case["defender"]["ability"], name)
        sub_case = cases["state.substitute"]
        move = move_facts(self.catalog.moves["Move.VenomDrench"])
        self.assertEqual(
            "PASS",
            compare.verdict(sub_case, {
                "target_max_hp": 160, "target_hp_after": 160 - 40,
                "target_status": "Condition.Poison", "target_stages": {}, "problems": [],
            }, move, {})[0],
        )

    def test_rototiller_picks_grounded_grass_defender_and_psych_up_skips_protect(self):
        roto = {c["class"]: c for c in plan_move(self.catalog, "Move.Rototiller")["cases"]}
        defender_species = roto["baseline"]["defender"]["species"]
        self.assertIn("Grass", self.catalog.types(defender_species))
        self.assertNotIn("Flying", self.catalog.types(defender_species))
        self.assertNotEqual("Ability.Levitate", roto["baseline"]["defender"]["ability"])
        psych_up = {c["class"]: c for c in plan_move(self.catalog, "Move.PsychUp")["cases"]}
        self.assertNotIn("state.protect", psych_up)


if __name__ == "__main__":
    unittest.main()
