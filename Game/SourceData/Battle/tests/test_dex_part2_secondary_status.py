"""Batch 11 exact secondary-effect, status, drain, and recoil rows and pins."""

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


class DexPart2SecondaryStatusTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial")
        if diagnostics:
            raise AssertionError(diagnostics)
        cls.provenance = json.loads((BATTLE_SOURCE / "dex_051_150_part2_batch11_provenance.json")
                                    .read_text(encoding="utf-8"))

    def codes(self, mutate):
        documents = copy.deepcopy(self.documents)
        mutate(documents)
        # Mutated documents no longer match the pinned bytes, so hash pins are skipped.
        result = validation.validate_documents(
            documents, dict(self.raw), validation.DEX_PART2_SECONDARY_STATUS_IMPORT_FAMILIES,
            accepted_hashes={})
        return {(item.family, item.code) for item in result.diagnostics}

    @staticmethod
    def row(documents, family, move_id):
        return next(row for row in documents[family] if row["Name"] == move_id)

    def test_exact_rows_text_and_retained_baseline(self):
        result = validation.validate_documents(
            self.documents, self.raw, validation.DEX_PART2_SECONDARY_STATUS_IMPORT_FAMILIES)
        self.assertTrue(result.is_valid, result.diagnostics)
        self.assertEqual(tuple(self.provenance["import_families"]), result.import_families)
        entries = self.provenance["moves"]
        ids = [entry["move_id"] for entry in entries]
        self.assertEqual(51, len(ids))
        self.assertEqual(ids, list(validation.DEX_PART2_SECONDARY_STATUS))
        self.assertEqual(ids, [row["Name"] for row in self.documents["moves"][182:233]])
        self.assertEqual(ids, [row["Name"] for row in self.documents["move_presentations"][180:231]])
        for entry in entries:
            self.assertEqual(entry["row"], self.row(self.documents, "moves", entry["move_id"]))
            presentation = self.row(self.documents, "move_presentations", entry["move_id"])
            self.assertEqual(entry["display_name"], presentation["DisplayName"])
            self.assertEqual(entry["description_sha256"], hashlib.sha256(
                presentation["ShortDescription"].encode("utf-8")).hexdigest())
        for family in ("moves", "move_presentations"):
            raw = before_discharge_correction(self.raw[family])
            boundary = raw.index(b'  {\n    "Name": "Move.BubbleBeam"')
            self.assertEqual(self.provenance["retained_baseline_sha256"][family],
                             hashlib.sha256(raw[:boundary - 2] + b"\n]\n").hexdigest().upper())
            # Later batches append rows; Batch 11's result ends where Batch 12 begins.
            next_batch = raw.index(b'  {\n    "Name": "Move.Slash"')
            self.assertEqual(self.provenance["result_source_sha256"][family],
                             hashlib.sha256(raw[:next_batch - 2] + b"\n]\n").hexdigest().upper())

    def test_deferred_moves_stay_undefined(self):
        defined = {row["Name"].casefold() for row in self.documents["moves"]}
        # Batch 13 defined the spread moves Batch 11 skipped; anything else stays undefined.
        batch13 = {move_id.casefold() for move_id in validation.DEX_PART2_SPREAD_SECONDARY}
        for identifier in self.provenance["skipped"]:
            move_id = "move." + identifier.replace("-", "")
            if move_id in batch13:
                continue
            self.assertNotIn(move_id, defined, identifier)

    def test_import_profile_selects_exactly_two_tables(self):
        self.assertEqual(("moves", "move_presentations"),
                         importer.DEX_PART2_SECONDARY_STATUS_IMPORT_FAMILIES)
        self.assertIn(importer.DEX_PART2_SECONDARY_STATUS_IMPORT_FAMILIES,
                      validation.APPROVED_IMPORT_PROFILES)

    def test_changed_facts_or_text_fail_the_batch_pin(self):
        def chance(documents):
            self.row(documents, "moves", "Move.ShadowBall")["Effects"][1]["ChanceNumerator"] = 10

        def condition(documents):
            self.row(documents, "moves", "Move.PoisonFang")["Effects"][1]["ConditionId"] = "Condition.Poison"

        def recoil(documents):
            self.row(documents, "moves", "Move.TakeDown")["Effects"][1]["MagnitudeDenominator"] = 3

        def text(documents):
            self.row(documents, "move_presentations", "Move.Spore")["DisplayName"] = "Spores"

        for mutate in (chance, condition, recoil):
            self.assertIn(("moves", "source.mismatch"), self.codes(mutate), mutate.__name__)
        self.assertIn(("move_presentations", "text.mismatch"), self.codes(text))


if __name__ == "__main__":
    unittest.main()
