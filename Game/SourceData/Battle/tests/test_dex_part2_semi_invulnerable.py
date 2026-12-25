"""Batch 19b double-power flags against underground and underwater targets."""

from __future__ import annotations

import copy
import sys
import unittest
from pathlib import Path


BATTLE_SOURCE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BATTLE_SOURCE))
import battle_source_validation as validation  # noqa: E402


class DexPart2SemiInvulnerableTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial")
        if diagnostics:
            raise AssertionError(diagnostics)

    def codes(self, name, mutate):
        documents = copy.deepcopy(self.documents)
        mutate(next(row for row in documents["moves"] if row["Name"] == name))
        result = validation.validate_documents(
            documents, dict(self.raw), validation.DEX_PART2_FOCUS_ENERGY_IMPORT_FAMILIES)
        return {(item.family, item.code) for item in result.diagnostics}

    def test_double_power_flags_need_a_damaging_battler_move(self):
        incompatible = ("moves", "effect.incompatible")
        for flag in ("HitsUndergroundTargetForDoublePower", "HitsUnderwaterTargetForDoublePower"):
            with self.subTest(flag=flag):
                self.assertNotIn(incompatible, self.codes(
                    "Move.Tackle", lambda move: move["Flags"].append(flag)))
                self.assertIn(incompatible, self.codes(
                    "Move.Harden", lambda move: move["Flags"].append(flag)))


if __name__ == "__main__":
    unittest.main()
