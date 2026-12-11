"""Batch 12 high-critical-hit shapes and HighCriticalRatio validation."""

from __future__ import annotations

import copy
import json
import sys
import unittest
from pathlib import Path


BATTLE_SOURCE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BATTLE_SOURCE))
import battle_source_validation as validation  # noqa: E402
import import_initial_battle_data as importer  # noqa: E402


class DexPart2HighCriticalTests(unittest.TestCase):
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
            documents, dict(self.raw), validation.DEX_PART2_HIGH_CRITICAL_IMPORT_FAMILIES)
        return {(item.family, item.code) for item in result.diagnostics}

    @staticmethod
    def row(documents, family, move_id):
        return next(row for row in documents[family] if row["Name"] == move_id)

    def test_critical_flags_and_spread_shape(self):
        provenance = json.loads((BATTLE_SOURCE / "dex_051_150_part2_batch12_provenance.json")
                                .read_text(encoding="utf-8"))
        for move_id in (entry["move_id"] for entry in provenance["moves"]):
            flags = self.row(self.documents, "moves", move_id)["Flags"]
            expected = "AlwaysCritical" if move_id == "Move.StormThrow" else "HighCriticalRatio"
            self.assertIn(expected, flags, move_id)
        for move_id in ("Move.RazorLeaf", "Move.AirCutter"):
            move = self.row(self.documents, "moves", move_id)
            self.assertEqual("FixedOpponentSpreadSet", move["TargetClass"])
            self.assertEqual(["AllResolvedTargets"], [effect["Target"] for effect in move["Effects"]])

    def test_import_profile_selects_exactly_two_tables(self):
        self.assertEqual(("moves", "move_presentations"),
                         importer.DEX_PART2_HIGH_CRITICAL_IMPORT_FAMILIES)
        self.assertIn(importer.DEX_PART2_HIGH_CRITICAL_IMPORT_FAMILIES,
                      validation.APPROVED_IMPORT_PROFILES)

    def test_high_critical_ratio_rejects_fixed_critical_and_status_moves(self):
        def with_always_critical(documents):
            self.row(documents, "moves", "Move.Slash")["Flags"].append("AlwaysCritical")

        def on_status_move(documents):
            self.row(documents, "moves", "Move.Growl")["Flags"].append("HighCriticalRatio")

        for mutate in (with_always_critical, on_status_move):
            self.assertIn(("moves", "effect.incompatible"), self.codes(mutate), mutate.__name__)


if __name__ == "__main__":
    unittest.main()
