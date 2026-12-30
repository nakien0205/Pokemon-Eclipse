"""Source validation tests for Gen VII Move Batch 28: guards and next-move states."""

from __future__ import annotations

import json
import sys
import unittest
from pathlib import Path

SOURCE_ROOT = Path(__file__).resolve().parents[1]
if str(SOURCE_ROOT) not in sys.path:
    sys.path.insert(0, str(SOURCE_ROOT))

import battle_source_validation as validation  # noqa: E402


INITIAL_DIR = SOURCE_ROOT / "Initial"

EXPECTED_MOVES = {
    "Move.Rage",
    "Move.DestinyBond",
    "Move.Endure",
    "Move.QuickGuard",
    "Move.WideGuard",
    "Move.Charge",
    "Move.LuckyChant",
    "Move.Grudge",
    "Move.LaserFocus",
}

EXPECTED_CONDITIONS = {
    "Condition.Rage": "Volatile",
    "Condition.DestinyBond": "Volatile",
    "Condition.Grudge": "Volatile",
    "Condition.Charge": "Volatile",
    "Condition.LaserFocus": "Volatile",
    "Condition.Endure": "Volatile",
    "Condition.QuickGuard": "SideCondition",
    "Condition.WideGuard": "SideCondition",
    "Condition.LuckyChant": "SideCondition",
}


class GuardsAndStatesBatch28Tests(unittest.TestCase):
    def test_source_bundle_valid_with_batch28_rows(self) -> None:
        result = validation.validate_source_bundle(
            INITIAL_DIR,
            validation.DEX_PART2_FOCUS_ENERGY_IMPORT_FAMILIES,
        )
        self.assertTrue(result.is_valid, [d.message for d in result.diagnostics])

        moves = {row["Name"]: row for row in json.loads((INITIAL_DIR / "moves.json").read_text("utf-8"))}
        presentations = {
            row["Name"]: row
            for row in json.loads((INITIAL_DIR / "move_presentations.json").read_text("utf-8"))
        }
        conditions = {
            row["Name"]: row
            for row in json.loads((INITIAL_DIR / "conditions.json").read_text("utf-8"))
        }

        for move_name in EXPECTED_MOVES:
            self.assertIn(move_name, moves)
            self.assertIn(move_name, presentations)

        for cond_name, cond_kind in EXPECTED_CONDITIONS.items():
            self.assertIn(cond_name, conditions)
            self.assertEqual(conditions[cond_name]["Kind"], cond_kind)

        self.assertEqual(moves["Move.Rage"]["Power"], 20)
        self.assertEqual(moves["Move.Rage"]["Effects"][1]["ConditionId"], "Condition.Rage")
        self.assertEqual(moves["Move.DestinyBond"]["Flags"], ["BypassesSubstitute"])
        self.assertEqual(moves["Move.Grudge"]["Flags"], ["BypassesSubstitute"])
        self.assertEqual(moves["Move.Endure"]["Priority"], 4)
        self.assertEqual(moves["Move.Endure"]["Effects"][0]["Kind"], "Protect")
        self.assertEqual(moves["Move.Endure"]["Effects"][0]["ConditionId"], "Condition.Endure")
        self.assertEqual(moves["Move.QuickGuard"]["Priority"], 3)
        self.assertEqual(moves["Move.QuickGuard"]["TargetClass"], "UserSide")
        self.assertEqual(moves["Move.WideGuard"]["Priority"], 3)
        self.assertEqual(moves["Move.WideGuard"]["TargetClass"], "UserSide")
        self.assertEqual(moves["Move.LuckyChant"]["TargetClass"], "UserSide")
        self.assertEqual(moves["Move.Charge"]["Effects"][0]["Stat"], "SpecialDefense")
        self.assertEqual(moves["Move.Charge"]["Effects"][1]["ConditionId"], "Condition.Charge")
        self.assertEqual(moves["Move.LaserFocus"]["Effects"][0]["ConditionId"], "Condition.LaserFocus")


if __name__ == "__main__":
    unittest.main()
