"""Batch 22a healing, status-cure, and stage-reset move shapes."""

from __future__ import annotations

import copy
import sys
import unittest
from pathlib import Path


BATTLE_SOURCE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BATTLE_SOURCE))
import battle_source_validation as validation  # noqa: E402


class DexPart2HealingTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial")
        if diagnostics:
            raise AssertionError(diagnostics)

    def move(self, name, documents=None):
        documents = self.documents if documents is None else documents
        return next(row for row in documents["moves"] if row["Name"] == name)

    def fields(self, mutate=lambda documents: None):
        documents = copy.deepcopy(self.documents)
        mutate(documents)
        result = validation.validate_documents(
            documents, dict(self.raw), validation.DEX_PART2_FOCUS_ENERGY_IMPORT_FAMILIES)
        return {(item.row, item.field) for item in result.diagnostics}

    def test_batch_rows_have_the_gen7_shape(self):
        expected = {
            "Move.Moonlight": ("Fairy", 5, "Self", [("Heal", "User", 1, 2, ["ScalesWithWeather"])]),
            "Move.Synthesis": ("Grass", 5, "Self", [("Heal", "User", 1, 2, ["ScalesWithWeather"])]),
            "Move.Growth": ("Normal", 20, "Self", [
                ("ModifyStatStage", "User", 1, 1, ["DoubledInSun"])] * 2),
            "Move.Haze": ("Ice", 30, "Field", [("ResetStatStages", "Field", 0, 1, [])]),
            "Move.Refresh": ("Normal", 20, "Self", [("CureMajorStatus", "User", 0, 1, [])]),
            "Move.Aromatherapy": ("Grass", 5, "UserSide", [("CureMajorStatus", "UserSide", 0, 1, [])]),
            "Move.Rest": ("Psychic", 10, "Self", [
                ("RestSleep", "User", 0, 1, []), ("Heal", "User", 2, 2, ["RequiresPreviousEffect"])]),
            "Move.Roost": ("Flying", 10, "Self", [
                ("Heal", "User", 1, 2, ["MinimumOne"]),
                ("ApplyCondition", "User", 0, 1, ["RequiresPreviousEffect"])]),
        }
        for name, (move_type, base_pp, target_class, effects) in expected.items():
            with self.subTest(move=name):
                move = self.move(name)
                self.assertEqual(("Status", 0, True, 0, []), (
                    move["Category"], move["Power"], move["bAlwaysHits"], move["Priority"], move["Flags"]))
                self.assertEqual((move_type, base_pp, target_class),
                                 (move["Type"], move["BasePP"], move["TargetClass"]))
                self.assertEqual(effects, [
                    (effect["Kind"], effect["Target"], effect["MagnitudeNumerator"],
                     effect["MagnitudeDenominator"], effect["Flags"]) for effect in move["Effects"]])
        self.assertEqual("Condition.Roost", self.move("Move.Roost")["Effects"][1]["ConditionId"])
        self.assertEqual(set(), self.fields())

    def test_wrong_shapes_are_rejected(self):
        cases = (
            ("Move.Rest", 0, {"Target": "Field"}),
            ("Move.Rest", 0, {"Flags": ["RequiresPreviousEffect"]}),
            ("Move.Refresh", 0, {"Target": "UserSide"}),
            ("Move.Aromatherapy", 0, {"Target": "User"}),
            ("Move.Haze", 0, {"Target": "BothSides"}),
            ("Move.Haze", 0, {"ChanceNumerator": 50, "ChanceDenominator": 100}),
            ("Move.Synthesis", 0, {"MagnitudeDenominator": 4}),
            ("Move.Growth", 0, {"MagnitudeNumerator": -1}),
            ("Move.Growth", 0, {"Flags": ["ScalesWithWeather"]}),
            ("Move.Flamethrower", 1, {"Flags": ["RequiresPreviousEffect"]}),
        )
        for name, index, change in cases:
            with self.subTest(move=name, change=change):
                fields = self.fields(
                    lambda documents: self.move(name, documents)["Effects"][index].update(change))
                self.assertIn((name, "Effects.Restoring"), fields)


if __name__ == "__main__":
    unittest.main()
