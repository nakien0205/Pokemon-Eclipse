"""Batch 22b lasting effects: Aqua Ring, Ingrain, Water Sport, and Mud Sport."""

from __future__ import annotations

import copy
import sys
import unittest
from pathlib import Path


BATTLE_SOURCE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BATTLE_SOURCE))
import battle_source_validation as validation  # noqa: E402


class DexPart2LastingEffectTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial")
        if diagnostics:
            raise AssertionError(diagnostics)

    def is_valid(self, mutate=lambda move: None) -> bool:
        documents = copy.deepcopy(self.documents)
        mutate(next(row for row in documents["moves"] if row["Name"] == "Move.WaterSport"))
        result = validation.validate_documents(
            documents, dict(self.raw), validation.DEX_PART2_FOCUS_ENERGY_IMPORT_FAMILIES)
        return not result.diagnostics

    def test_batch_rows_have_the_gen7_shape(self):
        expected = {
            "WaterSport": ("Water", 15, "Field", "SetFieldCondition", "Field", "FieldEffect"),
            "MudSport": ("Ground", 15, "Field", "SetFieldCondition", "Field", "FieldEffect"),
            "AquaRing": ("Water", 20, "Self", "ApplyCondition", "User", "Volatile"),
            "Ingrain": ("Grass", 20, "Self", "ApplyCondition", "User", "Volatile"),
        }
        moves = {row["Name"]: row for row in self.documents["moves"]}
        kinds = {row["Name"]: row["Kind"] for row in self.documents["conditions"]}
        for name, shape in expected.items():
            with self.subTest(move=name):
                move = moves["Move." + name]
                self.assertEqual(1, len(move["Effects"]))
                effect = move["Effects"][0]
                self.assertEqual("Condition." + name, effect["ConditionId"])
                self.assertEqual(shape, (
                    move["Type"], move["BasePP"], move["TargetClass"], effect["Kind"],
                    effect["Target"], kinds[effect["ConditionId"]]))

    def test_a_field_effect_needs_the_field_effect_kind(self):
        self.assertTrue(self.is_valid())
        self.assertFalse(self.is_valid(
            lambda move: move["Effects"][0].update(Kind="SetSideCondition")))


if __name__ == "__main__":
    unittest.main()
