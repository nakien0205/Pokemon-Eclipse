"""Batch 24a: moves checked when they are used (UseRule), Fury Cutter, and crash damage."""

from __future__ import annotations

import copy
import sys
import unittest
from pathlib import Path


BATTLE_SOURCE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BATTLE_SOURCE))
import battle_source_validation as validation  # noqa: E402


class DexPart2UseRuleTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial")
        if diagnostics:
            raise AssertionError(diagnostics)
        cls.moves = {row["Name"]: row for row in cls.documents["moves"]}

    def codes(self, move_name, mutate):
        documents = copy.deepcopy(self.documents)
        mutate(next(row for row in documents["moves"] if row["Name"] == "Move." + move_name))
        result = validation.validate_documents(
            documents, dict(self.raw), validation.DEX_PART2_DAMAGE_IMPORT_FAMILIES)
        return {(item.field, item.code) for item in result.diagnostics}

    def test_batch_rows_have_the_gen7_values(self):
        expected = {
            "FakeOut": ("Normal", 40, 100, 10, 3, "None", "FirstActionOnField"),
            "SuckerPunch": ("Dark", 70, 100, 5, 1, "None", "TargetReadyingAttack"),
            "FuryCutter": ("Bug", 40, 95, 20, 0, "ConsecutiveHits", "None"),
            "JumpKick": ("Fighting", 100, 95, 10, 0, "None", "None"),
            "HighJumpKick": ("Fighting", 130, 90, 10, 0, "None", "None"),
        }
        for name, shape in expected.items():
            with self.subTest(move=name):
                move = self.moves["Move." + name]
                self.assertEqual(shape, (
                    move["Type"], move["Power"], move["Accuracy"], move["BasePP"], move["Priority"],
                    move.get("PowerRule", "None"), move.get("UseRule", "None")))
                self.assertEqual("Physical", move["Category"])
                self.assertEqual(["MakesContact", "BlockedByProtect"], move["Flags"])

    def test_added_effects(self):
        flinch = self.moves["Move.FakeOut"]["Effects"][1]
        self.assertEqual(("Condition.Flinch", 100, 100), (
            flinch["ConditionId"], flinch["ChanceNumerator"], flinch["ChanceDenominator"]))
        for name in ("JumpKick", "HighJumpKick"):
            crash = self.moves["Move." + name]["Effects"][1]
            self.assertEqual(("Recoil", "User", 1, 2, ["OnMoveFailure"]), (
                crash["Kind"], crash["Target"], crash["MagnitudeNumerator"],
                crash["MagnitudeDenominator"], crash["Flags"]))

    def test_current_rows_are_valid(self):
        self.assertEqual(set(), self.codes("FakeOut", lambda move: None))

    def test_bad_use_rules_are_rejected(self):
        self.assertIn(("UseRule", "enum.unknown"),
                      self.codes("FakeOut", lambda m: m.update(UseRule="Sometimes")))
        for label, name in (("a status move", "Growl"), ("a spread move", "Surf")):
            with self.subTest(label):
                self.assertIn(("UseRule", "effect.incompatible"), self.codes(
                    name, lambda m: m.update(UseRule="FirstActionOnField")))

    def test_bad_crash_shapes_are_rejected(self):
        bad = {
            "on the damage": lambda m: m["Effects"][0]["Flags"].append("OnMoveFailure"),
            "with another flag": lambda m: m["Effects"][1]["Flags"].append("MinimumOne"),
            "with a chance": lambda m: m["Effects"][1].update(ChanceNumerator=50, ChanceDenominator=100),
            "all of the HP": lambda m: m["Effects"][1].update(MagnitudeNumerator=1, MagnitudeDenominator=1),
            "before the damage": lambda m: m["Effects"].reverse(),
            "twice": lambda m: m["Effects"].append(dict(m["Effects"][1], Order=2)),
        }
        for label, mutate in bad.items():
            with self.subTest(label):
                self.assertIn(("Effects.CrashDamage", "effect.incompatible"),
                              self.codes("JumpKick", mutate))


if __name__ == "__main__":
    unittest.main()
