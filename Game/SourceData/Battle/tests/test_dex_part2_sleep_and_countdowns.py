"""Gen VII validation tests for Move Batch 29 (sleep and countdown moves)."""

from __future__ import annotations

import copy
import sys
import unittest
from pathlib import Path


BATTLE_SOURCE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BATTLE_SOURCE))
import battle_source_validation as validation  # noqa: E402


EXPECTED_MOVES = (
    "Move.Curse",
    "Move.Nightmare",
    "Move.Uproar",
    "Move.Yawn",
    "Move.PerishSong",
    "Move.Snore",
)

EXPECTED_CONDITIONS = {
    "Condition.Curse": "Volatile",
    "Condition.Nightmare": "Volatile",
    "Condition.Yawn": "Volatile",
    "Condition.PerishSong": "Volatile",
    "Condition.Uproar": "Volatile",
}


class DexPart2SleepAndCountdownsTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial")
        if diagnostics:
            raise AssertionError(diagnostics)
        cls.moves = {row["Name"]: row for row in cls.documents["moves"]}
        cls.conditions = {row["Name"]: row for row in cls.documents["conditions"]}
        cls.presentations = {row["Name"]: row for row in cls.documents["move_presentations"]}

    def validate_mutated(self, mutator):
        documents = copy.deepcopy(self.documents)
        mutator(documents)
        result = validation.validate_documents(
            documents, dict(self.raw), validation.DEX_PART2_FOCUS_ENERGY_IMPORT_FAMILIES)
        return {(item.family, item.code) for item in result.diagnostics}

    def test_source_bundle_contains_batch29_rows(self) -> None:
        for name in EXPECTED_MOVES:
            self.assertIn(name, self.moves)
            self.assertIn(name, self.presentations)
        for cond, kind in EXPECTED_CONDITIONS.items():
            self.assertEqual(self.conditions.get(cond, {}).get("Kind"), kind)

    def test_move_shapes_match_gen_vii_facts(self) -> None:
        curse = self.moves["Move.Curse"]
        self.assertEqual(curse["Type"], "Ghost")
        self.assertEqual(curse["BasePP"], 10)
        self.assertEqual(curse["TargetClass"], "SelectedOtherBattler")
        self.assertEqual(curse["Flags"], ["BypassesSubstitute"])
        self.assertEqual(curse["Effects"][0]["Kind"], "Curse")

        nightmare = self.moves["Move.Nightmare"]
        self.assertEqual(nightmare["Type"], "Ghost")
        self.assertEqual(nightmare["BasePP"], 15)
        self.assertEqual(nightmare["Accuracy"], 100)
        self.assertEqual(nightmare["Effects"][0]["ConditionId"], "Condition.Nightmare")

        uproar = self.moves["Move.Uproar"]
        self.assertEqual(uproar["Type"], "Normal")
        self.assertEqual(uproar["Category"], "Special")
        self.assertEqual(uproar["Power"], 90)
        self.assertEqual(uproar["BasePP"], 10)
        self.assertEqual(uproar["TargetClass"], "RandomLegalOpponent")
        self.assertEqual(uproar["Traits"], ["UproarLock"])
        self.assertIn("Sound", uproar["Flags"])
        self.assertIn("BypassesSubstitute", uproar["Flags"])

        yawn = self.moves["Move.Yawn"]
        self.assertEqual(yawn["Type"], "Normal")
        self.assertEqual(yawn["BasePP"], 10)
        self.assertTrue(yawn["bAlwaysHits"])
        self.assertEqual(yawn["Effects"][0]["ConditionId"], "Condition.Yawn")

        perish = self.moves["Move.PerishSong"]
        self.assertEqual(perish["Type"], "Normal")
        self.assertEqual(perish["BasePP"], 5)
        self.assertEqual(perish["TargetClass"], "Field")
        self.assertEqual(perish["Effects"][0]["Kind"], "PerishSong")
        self.assertIn("Sound", perish["Flags"])
        self.assertIn("BypassesSubstitute", perish["Flags"])

        snore = self.moves["Move.Snore"]
        self.assertEqual(snore["Type"], "Normal")
        self.assertEqual(snore["Category"], "Special")
        self.assertEqual(snore["Power"], 50)
        self.assertEqual(snore["BasePP"], 15)
        self.assertEqual(snore["UseRule"], "UserAsleep")
        self.assertEqual(snore["Traits"], ["UsableWhileAsleep"])
        self.assertEqual(snore["Effects"][1]["ConditionId"], "Condition.Flinch")
        self.assertEqual(snore["Effects"][1]["ChanceNumerator"], 30)

    def test_invalid_shapes_are_rejected(self) -> None:
        self.assertIn(
            ("moves", "effect.incompatible"),
            self.validate_mutated(lambda docs: next(
                m for m in docs["moves"] if m["Name"] == "Move.Curse"
            ).__setitem__("TargetClass", "Self")),
        )
        self.assertIn(
            ("moves", "effect.incompatible"),
            self.validate_mutated(lambda docs: next(
                m for m in docs["moves"] if m["Name"] == "Move.PerishSong"
            )["Flags"].remove("Sound")),
        )
        self.assertIn(
            ("moves", "effect.incompatible"),
            self.validate_mutated(lambda docs: next(
                m for m in docs["moves"] if m["Name"] == "Move.Uproar"
            )["Flags"].append("RampageLock")),
        )
        self.assertIn(
            ("moves", "effect.incompatible"),
            self.validate_mutated(lambda docs: next(
                m for m in docs["moves"] if m["Name"] == "Move.Snore"
            ).__setitem__("Category", "Status")),
        )


if __name__ == "__main__":
    unittest.main()
