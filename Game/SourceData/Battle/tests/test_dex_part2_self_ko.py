"""Batch 18a self-KO shapes (Self-Destruct, Explosion) and UserFaintsOnUse validation."""

from __future__ import annotations

import copy
import sys
import unittest
from pathlib import Path


BATTLE_SOURCE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BATTLE_SOURCE))
import battle_source_validation as validation  # noqa: E402
import import_initial_battle_data as importer  # noqa: E402


class DexPart2SelfKOTests(unittest.TestCase):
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
            documents, dict(self.raw), validation.DEX_PART2_SELF_KO_IMPORT_FAMILIES)
        return {(item.family, item.code) for item in result.diagnostics}

    def row(self, move_id, family="moves", documents=None):
        documents = self.documents if documents is None else documents
        return next(row for row in documents[family] if row["Name"] == move_id)

    def test_self_ko_rows_share_discharge_spread_shape(self):
        discharge = self.row("Move.Discharge")
        for move_id, power in (("Move.SelfDestruct", 200), ("Move.Explosion", 250)):
            row = self.row(move_id)
            self.assertEqual(("Normal", "Physical", power, False, 100, 5, 0),
                             (row["Type"], row["Category"], row["Power"], row["bAlwaysHits"],
                              row["Accuracy"], row["BasePP"], row["Priority"]), move_id)
            self.assertEqual(["BlockedByProtect", "UserFaintsOnUse"], row["Flags"], move_id)
            self.assertEqual(discharge["TargetClass"], row["TargetClass"], move_id)
            self.assertEqual(discharge["Effects"][:1], row["Effects"], move_id)

    def test_import_profile_selects_exactly_two_tables(self):
        self.assertEqual(("moves", "move_presentations"), importer.DEX_PART2_SELF_KO_IMPORT_FAMILIES)
        self.assertIn(importer.DEX_PART2_SELF_KO_IMPORT_FAMILIES, validation.APPROVED_IMPORT_PROFILES)

    def test_user_faints_on_use_needs_a_damaging_move(self):
        def status_self_ko(documents):
            self.row("Move.Growl", documents=documents)["Flags"].append("UserFaintsOnUse")

        self.assertIn(("moves", "effect.incompatible"), self.codes(status_self_ko))


if __name__ == "__main__":
    unittest.main()
