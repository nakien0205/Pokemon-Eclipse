"""Batch 19a Hail weather and Blizzard's hail accuracy flag."""

from __future__ import annotations

import copy
import sys
import unittest
from pathlib import Path


BATTLE_SOURCE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BATTLE_SOURCE))
import battle_source_validation as validation  # noqa: E402


class DexPart2HailTests(unittest.TestCase):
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

    def test_always_hits_in_hail_needs_an_accuracy_checked_damaging_move(self):
        incompatible = ("moves", "effect.incompatible")
        self.assertNotIn(incompatible, self.codes("Move.Blizzard", lambda move: None))
        self.assertIn(incompatible, self.codes(
            "Move.Blizzard", lambda move: move.update(bAlwaysHits=True, Accuracy=0)))
        self.assertIn(incompatible, self.codes(
            "Move.Hail", lambda move: move["Flags"].append("AlwaysHitsInHail")))


if __name__ == "__main__":
    unittest.main()
