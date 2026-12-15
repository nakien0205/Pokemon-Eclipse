"""Batch 18b rampage shapes (Thrash, Petal Dance, Outrage) and RampageLock validation."""

from __future__ import annotations

import copy
import sys
import unittest
from pathlib import Path


BATTLE_SOURCE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BATTLE_SOURCE))
import battle_source_validation as validation  # noqa: E402
import import_initial_battle_data as importer  # noqa: E402


class DexPart2RampageTests(unittest.TestCase):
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
            documents, dict(self.raw), validation.DEX_PART2_RAMPAGE_IMPORT_FAMILIES)
        return {(item.family, item.code) for item in result.diagnostics}

    def row(self, name, family="moves", documents=None):
        documents = self.documents if documents is None else documents
        return next(row for row in documents[family] if row["Name"] == name)

    def test_rampage_rows_share_one_shape(self):
        for move_id, move_type, category in (("Move.Thrash", "Normal", "Physical"),
                                             ("Move.PetalDance", "Grass", "Special"),
                                             ("Move.Outrage", "Dragon", "Physical")):
            row = self.row(move_id)
            self.assertEqual((move_type, category, 120, False, 100, 10, 0, "RandomLegalOpponent"),
                             (row["Type"], row["Category"], row["Power"], row["bAlwaysHits"],
                              row["Accuracy"], row["BasePP"], row["Priority"], row["TargetClass"]),
                             move_id)
            self.assertEqual(["MakesContact", "BlockedByProtect", "RampageLock"], row["Flags"], move_id)
            self.assertEqual(self.row("Move.Tackle")["Effects"], row["Effects"], move_id)

    def test_import_profile_selects_moves_presentations_and_conditions(self):
        self.assertEqual(("moves", "move_presentations", "conditions"),
                         importer.DEX_PART2_RAMPAGE_IMPORT_FAMILIES)
        self.assertIn(importer.DEX_PART2_RAMPAGE_IMPORT_FAMILIES, validation.APPROVED_IMPORT_PROFILES)

    def test_rampage_lock_needs_a_damaging_move_and_its_condition(self):
        def status_rampage(documents):
            self.row("Move.Growl", documents=documents)["Flags"].append("RampageLock")

        def self_ko_rampage(documents):
            self.row("Move.Outrage", documents=documents)["Flags"].append("UserFaintsOnUse")

        def no_condition(documents):
            documents["conditions"] = [row for row in documents["conditions"]
                                       if row["Name"] != "Condition.Rampage"]

        for mutate in (status_rampage, self_ko_rampage, no_condition):
            with self.subTest(mutate.__name__):
                self.assertIn(("moves", "effect.incompatible"), self.codes(mutate))


if __name__ == "__main__":
    unittest.main()
