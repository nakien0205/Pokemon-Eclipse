"""Batch 10 exact flinch and multi-hit rows, retained baseline, and pins."""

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


class DexPart2FlinchMultiHitTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial")
        if diagnostics:
            raise AssertionError(diagnostics)
        cls.provenance = json.loads((BATTLE_SOURCE / "dex_051_150_part2_batch10_provenance.json")
                                    .read_text(encoding="utf-8"))

    def codes(self, mutate):
        documents = copy.deepcopy(self.documents)
        mutate(documents)
        # Mutated documents no longer match the pinned bytes, so hash pins are skipped.
        result = validation.validate_documents(
            documents, dict(self.raw), validation.DEX_PART2_FLINCH_MULTI_HIT_IMPORT_FAMILIES,
            accepted_hashes={})
        return {(item.family, item.code) for item in result.diagnostics}

    @staticmethod
    def row(documents, family, move_id):
        return next(row for row in documents[family] if row["Name"] == move_id)

    def test_exact_rows_text_and_retained_baseline(self):
        result = validation.validate_documents(
            self.documents, self.raw, validation.DEX_PART2_FLINCH_MULTI_HIT_IMPORT_FAMILIES)
        self.assertTrue(result.is_valid, result.diagnostics)
        self.assertEqual(tuple(self.provenance["import_families"]), result.import_families)
        ids = [entry["move_id"] for entry in self.provenance["moves"]]
        self.assertEqual(30, len(ids))
        self.assertEqual(ids, list(validation.DEX_PART2_FLINCH_MULTI_HIT))
        self.assertEqual(ids, [row["Name"] for row in self.documents["moves"][152:182]])
        self.assertEqual(ids, [row["Name"] for row in self.documents["move_presentations"][150:180]])
        for entry in self.provenance["moves"]:
            move = self.row(self.documents, "moves", entry["move_id"])
            presentation = self.row(self.documents, "move_presentations", entry["move_id"])
            self.assertEqual(
                (entry["type"], entry["category"], entry["power"], entry["accuracy"],
                 entry["base_pp"], entry["mapped_move_flags"]),
                tuple(move[field] for field in ("Type", "Category", "Power", "Accuracy",
                                                "BasePP", "Flags")))
            kinds = [effect["Kind"] for effect in move["Effects"]]
            if entry["effect_shape"][0] == "Flinch":
                self.assertEqual(["Damage", "ApplyCondition"], kinds)
                self.assertEqual(("Condition.Flinch", entry["effect_shape"][1], 100),
                                 tuple(move["Effects"][1][field] for field in
                                       ("ConditionId", "ChanceNumerator", "ChanceDenominator")))
            else:
                self.assertEqual(["MultiHit", "Damage"], kinds)
                self.assertEqual(tuple(entry["effect_shape"][1:]),
                                 (move["Effects"][0]["MinimumCount"],
                                  move["Effects"][0]["MaximumCount"]))
            self.assertEqual(entry["display_name"], presentation["DisplayName"])
            self.assertEqual(entry["description_sha256"], hashlib.sha256(
                presentation["ShortDescription"].encode("utf-8")).hexdigest())
        for family in ("moves", "move_presentations"):
            raw = before_discharge_correction(self.raw[family])
            boundary = raw.index(b'  {\n    "Name": "Move.AirSlash"')
            self.assertEqual(self.provenance["retained_baseline_sha256"][family],
                             hashlib.sha256(raw[:boundary - 2] + b"\n]\n").hexdigest().upper())
            # Later batches append rows; Batch 10's result ends where Batch 11 begins.
            next_batch = raw.index(b'  {\n    "Name": "Move.BubbleBeam"')
            self.assertEqual(self.provenance["result_source_sha256"][family],
                             hashlib.sha256(raw[:next_batch - 2] + b"\n]\n").hexdigest().upper())

    def test_import_profile_selects_exactly_two_tables(self):
        self.assertEqual(("moves", "move_presentations"),
                         importer.DEX_PART2_FLINCH_MULTI_HIT_IMPORT_FAMILIES)
        self.assertIn(importer.DEX_PART2_FLINCH_MULTI_HIT_IMPORT_FAMILIES,
                      validation.APPROVED_IMPORT_PROFILES)

    def test_changed_facts_or_text_fail_the_batch_pin(self):
        def chance(documents):
            self.row(documents, "moves", "Move.AirSlash")["Effects"][1]["ChanceNumerator"] = 20

        def hits(documents):
            self.row(documents, "moves", "Move.DoubleKick")["Effects"][0]["MaximumCount"] = 3

        def minimize(documents):
            self.row(documents, "moves", "Move.DragonRush")["Flags"].remove(
                "MinimizedTargetHitAndDamage")

        def text(documents):
            self.row(documents, "move_presentations", "Move.Waterfall")["ShortDescription"] += "!"

        for mutate in (chance, hits, minimize):
            self.assertIn(("moves", "source.mismatch"), self.codes(mutate), mutate.__name__)
        self.assertIn(("move_presentations", "text.mismatch"), self.codes(text))


if __name__ == "__main__":
    unittest.main()
