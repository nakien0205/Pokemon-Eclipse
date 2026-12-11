"""Batch 17 Focus Energy move and volatile-condition shape."""

from __future__ import annotations

import copy
import sys
import unittest
from pathlib import Path


BATTLE_SOURCE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BATTLE_SOURCE))
import battle_source_validation as validation  # noqa: E402
import import_initial_battle_data as importer  # noqa: E402


class DexPart2FocusEnergyTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial")
        if diagnostics:
            raise AssertionError(diagnostics)

    def codes(self, mutate):
        documents = copy.deepcopy(self.documents)
        mutate(documents)
        result = validation.validate_documents(
            documents, dict(self.raw), validation.DEX_PART2_FOCUS_ENERGY_IMPORT_FAMILIES)
        return {(item.family, item.code) for item in result.diagnostics}

    def row(self, name, family="moves", documents=None):
        documents = self.documents if documents is None else documents
        return next(row for row in documents[family] if row["Name"] == name)

    def test_focus_energy_reuses_the_substitute_shape(self):
        move, substitute = self.row("Move.FocusEnergy"), self.row("Move.Substitute")
        self.assertEqual(("Status", "Self", True, 0, 30, []),
                         (move["Category"], move["TargetClass"], move["bAlwaysHits"], move["Accuracy"],
                          move["BasePP"], move["Flags"]))
        self.assertEqual([{**substitute["Effects"][0], "ConditionId": "Condition.FocusEnergy"}],
                         move["Effects"])

    def test_import_profile_selects_exactly_three_tables(self):
        self.assertEqual(("moves", "move_presentations", "conditions"),
                         importer.DEX_PART2_FOCUS_ENERGY_IMPORT_FAMILIES)
        self.assertIn(importer.DEX_PART2_FOCUS_ENERGY_IMPORT_FAMILIES,
                      validation.APPROVED_IMPORT_PROFILES)


if __name__ == "__main__":
    unittest.main()
