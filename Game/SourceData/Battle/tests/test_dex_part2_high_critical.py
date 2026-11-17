"""Batch 12 exact high-critical-hit rows, pins, and HighCriticalRatio validation."""

from __future__ import annotations

import copy
import hashlib
import json
import sys
import unittest
from pathlib import Path


BATTLE_SOURCE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BATTLE_SOURCE))
import battle_source_validation as validation  # noqa: E402
import import_initial_battle_data as importer  # noqa: E402
from source_history import before_discharge_correction  # noqa: E402


class DexPart2HighCriticalTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial")
        if diagnostics:
            raise AssertionError(diagnostics)
        cls.provenance = json.loads((BATTLE_SOURCE / "dex_051_150_part2_batch12_provenance.json")
                                    .read_text(encoding="utf-8"))

    def codes(self, mutate):
        documents = copy.deepcopy(self.documents)
        mutate(documents)
        # Mutated documents no longer match the pinned bytes, so hash pins are skipped.
        result = validation.validate_documents(
            documents, dict(self.raw), validation.DEX_PART2_HIGH_CRITICAL_IMPORT_FAMILIES,
            accepted_hashes={})
        return {(item.family, item.code) for item in result.diagnostics}

    @staticmethod
    def row(documents, family, move_id):
        return next(row for row in documents[family] if row["Name"] == move_id)

    def test_exact_rows_text_and_retained_baseline(self):
        result = validation.validate_documents(
            self.documents, self.raw, validation.DEX_PART2_HIGH_CRITICAL_IMPORT_FAMILIES)
        self.assertTrue(result.is_valid, result.diagnostics)
        self.assertEqual(tuple(self.provenance["import_families"]), result.import_families)
        self.assertEqual((279, 277), (result.counts["moves"], result.counts["move_presentations"]))
        entries = self.provenance["moves"]
        ids = [entry["move_id"] for entry in entries]
        self.assertEqual(15, len(ids))
        self.assertEqual(ids, list(validation.DEX_PART2_HIGH_CRITICAL))
        self.assertEqual(ids, [row["Name"] for row in self.documents["moves"][233:248]])
        self.assertEqual(ids, [row["Name"] for row in self.documents["move_presentations"][231:246]])
        for entry in entries:
            self.assertEqual(entry["row"], self.row(self.documents, "moves", entry["move_id"]))
            presentation = self.row(self.documents, "move_presentations", entry["move_id"])
            self.assertEqual(entry["display_name"], presentation["DisplayName"])
            self.assertEqual(entry["description_sha256"], hashlib.sha256(
                presentation["ShortDescription"].encode("utf-8")).hexdigest())
        for family in ("moves", "move_presentations"):
            raw = before_discharge_correction(self.raw[family])
            boundary = raw.index(b'  {\n    "Name": "Move.Slash"')
            self.assertEqual(self.provenance["retained_baseline_sha256"][family],
                             hashlib.sha256(raw[:boundary - 2] + b"\n]\n").hexdigest().upper())
            # Later batches append rows; Batch 12's result ends where Batch 13 begins.
            next_batch = raw.index(b'  {\n    "Name": "Move.RockSlide"')
            self.assertEqual(self.provenance["result_source_sha256"][family],
                             hashlib.sha256(raw[:next_batch - 2] + b"\n]\n").hexdigest().upper())

    def test_critical_flags_and_spread_shape(self):
        for move_id in validation.DEX_PART2_HIGH_CRITICAL:
            flags = self.row(self.documents, "moves", move_id)["Flags"]
            expected = "AlwaysCritical" if move_id == "Move.StormThrow" else "HighCriticalRatio"
            self.assertIn(expected, flags, move_id)
        for move_id in ("Move.RazorLeaf", "Move.AirCutter"):
            move = self.row(self.documents, "moves", move_id)
            self.assertEqual("FixedOpponentSpreadSet", move["TargetClass"])
            self.assertEqual(["AllResolvedTargets"], [effect["Target"] for effect in move["Effects"]])

    def test_learnset_gap_after_batch(self):
        dex_ids = set(json.loads((BATTLE_SOURCE / "dex_051_150_provenance.json")
                                 .read_text(encoding="utf-8"))["national_dex_species_ids"])
        defined = {row["Name"] for row in self.documents["moves"]}

        def referenced(rows):
            return {entry["MoveId"] for row in rows
                    for family in ("LevelUpMoves", "EvolutionMoves") for entry in row[family]}

        learnsets = self.documents["move_learnsets"]
        in_range = referenced(row for row in learnsets if row["SpeciesFormId"] in dex_ids)
        # Live gap after Batch 14; the provenance keeps the gap Batch 12 left.
        self.assertEqual((153, 184), (len(in_range - defined), len(referenced(learnsets) - defined)))
        expected = self.provenance["expected_counts"]
        self.assertEqual((expected["range_undefined_move_ids"], expected["all_undefined_move_ids"]),
                         (182, 215))

    def test_deferred_moves_are_owned_by_a_later_batch(self):
        # Batch 12 deferred its two-turn moves; Batch 14 defines them with a charge turn.
        for move_id in self.provenance["deferred"]:
            self.assertIn(move_id, validation.DEX_PART2_DESCRIPTOR_REUSE, move_id)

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

    def test_changed_facts_or_text_fail_the_batch_pin(self):
        def dropped_flag(documents):
            self.row(documents, "moves", "Move.NightSlash")["Flags"].remove("HighCriticalRatio")

        def chance(documents):
            self.row(documents, "moves", "Move.BlazeKick")["Effects"][1]["ChanceNumerator"] = 30

        def text(documents):
            self.row(documents, "move_presentations", "Move.StoneEdge")["DisplayName"] = "Stone Blade"

        for mutate in (dropped_flag, chance):
            self.assertIn(("moves", "source.mismatch"), self.codes(mutate), mutate.__name__)
        self.assertIn(("move_presentations", "text.mismatch"), self.codes(text))


if __name__ == "__main__":
    unittest.main()
