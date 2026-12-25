"""Batch 24b: Counter, Mirror Coat, Focus Punch, Rollout, Defense Curl, and Pursuit."""

from __future__ import annotations

import copy
import sys
import unittest
from pathlib import Path


BATTLE_SOURCE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BATTLE_SOURCE))
import battle_source_validation as validation  # noqa: E402


class DexPart2TurnReactionTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial")
        if diagnostics:
            raise AssertionError(diagnostics)
        cls.moves = {row["Name"]: row for row in cls.documents["moves"]}

    def codes(self, move_name, mutate, dropped_condition=None):
        documents = copy.deepcopy(self.documents)
        mutate(next(row for row in documents["moves"] if row["Name"] == "Move." + move_name))
        documents["conditions"] = [
            row for row in documents["conditions"] if row["Name"] != dropped_condition]
        result = validation.validate_documents(
            documents, dict(self.raw), validation.DEX_PART2_FOCUS_ENERGY_IMPORT_FAMILIES)
        return {(item.field, item.code) for item in result.diagnostics}

    def test_batch_rows_have_the_gen7_values(self):
        contact, protect, punch = "MakesContact", "BlockedByProtect", "Punch"
        expected = {
            "Counter": ("Fighting", "Physical", 0, 100, 20, -5, "RandomLegalOpponent", "None", "None",
                        [contact, protect]),
            "MirrorCoat": ("Psychic", "Special", 0, 100, 20, -5, "RandomLegalOpponent", "None", "None",
                           [protect]),
            "FocusPunch": ("Fighting", "Physical", 150, 100, 20, -3, "SelectedOpponent", "None",
                           "UserNotHitThisTurn", [contact, protect, punch]),
            "Rollout": ("Rock", "Physical", 30, 90, 20, 0, "SelectedOpponent", "RolloutHits", "None",
                        [contact, protect]),
            "Pursuit": ("Dark", "Physical", 40, 100, 20, 0, "SelectedOpponent",
                        "DoubleIfTargetSwitchingOut", "None", [contact, protect]),
        }
        for name, shape in expected.items():
            with self.subTest(move=name):
                move = self.moves["Move." + name]
                self.assertEqual(shape, (
                    move["Type"], move["Category"], move["Power"], move["Accuracy"], move["BasePP"],
                    move["Priority"], move["TargetClass"], move.get("PowerRule", "None"),
                    move.get("UseRule", "None"), move["Flags"]))

    def test_return_damage_effects(self):
        for name, flag in (("Counter", "ReturnsPhysicalDamage"), ("MirrorCoat", "ReturnsSpecialDamage")):
            with self.subTest(move=name):
                (effect,) = self.moves["Move." + name]["Effects"]
                self.assertEqual(("Damage", 2, 1, [flag]), (
                    effect["Kind"], effect["MagnitudeNumerator"], effect["MagnitudeDenominator"],
                    effect["Flags"]))

    def test_defense_curl_marks_the_user_like_minimize(self):
        marks = [dict(self.moves["Move." + name]["Effects"][1], ConditionId="")
                 for name in ("DefenseCurl", "Minimize")]
        self.assertEqual(marks[0], marks[1])
        self.assertEqual("Condition.DefenseCurl", self.moves["Move.DefenseCurl"]["Effects"][1]["ConditionId"])
        kinds = {row["Name"]: row["Kind"] for row in self.documents["conditions"]}
        self.assertEqual("Volatile", kinds["Condition.DefenseCurl"])
        self.assertEqual("Volatile", kinds["Condition.Rollout"])

    def test_current_rows_are_valid(self):
        self.assertEqual(set(), self.codes("Counter", lambda move: None))

    def test_bad_shapes_are_rejected(self):
        direct, power = "Effects.DirectDamage", "PowerRule"
        bad = (
            ("a chosen target", "Counter", direct, lambda m: m.update(TargetClass="SelectedOpponent")),
            ("no multiple", "MirrorCoat", direct, lambda m: m["Effects"][0].update(MagnitudeNumerator=0)),
            ("both categories", "Counter", direct,
             lambda m: m["Effects"][0]["Flags"].append("ReturnsSpecialDamage")),
            ("a spread pursuer", "Pursuit", power, lambda m: m.update(TargetClass="FixedOpponentSpreadSet")),
            ("a random Rollout", "Rollout", power, lambda m: m.update(TargetClass="RandomLegalOpponent")),
        )
        for label, name, field, mutate in bad:
            with self.subTest(label):
                self.assertIn((field, "effect.incompatible"), self.codes(name, mutate))
        self.assertIn(("PowerRule", "effect.incompatible"),
                      self.codes("Rollout", lambda m: None, "Condition.Rollout"))


if __name__ == "__main__":
    unittest.main()
