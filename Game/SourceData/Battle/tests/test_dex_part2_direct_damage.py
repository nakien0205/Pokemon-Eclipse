"""Batch 9 exact direct-damage rows, retained baseline, and authoring rules."""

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


class DexPart2DirectDamageTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial")
        if diagnostics:
            raise AssertionError(diagnostics)
        cls.provenance = json.loads((BATTLE_SOURCE / "dex_051_150_part2_batch9_provenance.json")
                                    .read_text(encoding="utf-8"))

    def validate(self, mutate=None):
        documents = copy.deepcopy(self.documents)
        if mutate:
            mutate(documents)
        # Mutated documents no longer match the pinned bytes, so hash pins are skipped.
        return validation.validate_documents(
            documents, dict(self.raw), validation.DEX_PART2_DIRECT_DAMAGE_IMPORT_FAMILIES,
            accepted_hashes={} if mutate else validation.ACCEPTED_SOURCE_HASHES)

    @staticmethod
    def row(documents, family, move_id):
        return next(row for row in documents[family] if row["Name"] == move_id)

    def codes(self, mutate):
        return {(item.family, item.code) for item in self.validate(mutate).diagnostics}

    def test_exact_rows_text_and_retained_baseline(self):
        result = self.validate()
        self.assertTrue(result.is_valid, result.diagnostics)
        self.assertEqual((259, 257), (result.counts["moves"], result.counts["move_presentations"]))
        self.assertEqual(("moves", "move_presentations"), result.import_families)
        self.assertEqual(result.import_families, tuple(self.provenance["import_families"]))
        ids = [entry["move_id"] for entry in self.provenance["moves"]]
        self.assertEqual(ids, list(validation.DEX_PART2_DIRECT_DAMAGE))
        self.assertEqual(ids, [row["Name"] for row in self.documents["moves"][144:152]])
        self.assertEqual(ids, [row["Name"] for row in self.documents["move_presentations"][142:150]])
        for entry in self.provenance["moves"]:
            move = self.row(self.documents, "moves", entry["move_id"])
            presentation = self.row(self.documents, "move_presentations", entry["move_id"])
            self.assertEqual(
                (entry["type"], entry["category"], 0, False, entry["accuracy"], entry["base_pp"],
                 "SelectedOpponent", entry["mapped_move_flags"]),
                tuple(move[field] for field in ("Type", "Category", "Power", "bAlwaysHits",
                                                "Accuracy", "BasePP", "TargetClass", "Flags")))
            self.assertEqual(1, len(move["Effects"]))
            effect = move["Effects"][0]
            self.assertEqual(("Damage", "ResolvedTarget", [entry["effect_flag"]]),
                             (effect["Kind"], effect["Target"], effect["Flags"]))
            self.assertEqual(entry["effect_magnitude"],
                             f'{effect["MagnitudeNumerator"]}/{effect["MagnitudeDenominator"]}')
            self.assertEqual(entry["display_name"], presentation["DisplayName"])
            self.assertEqual(entry["description_sha256"], hashlib.sha256(
                presentation["ShortDescription"].encode("utf-8")).hexdigest())
        for family in ("moves", "move_presentations"):
            raw = before_discharge_correction(self.raw[family])
            boundary = raw.index(b'  {\n    "Name": "Move.SonicBoom"')
            self.assertEqual(self.provenance["retained_baseline_sha256"][family],
                             hashlib.sha256(raw[:boundary - 2] + b"\n]\n").hexdigest().upper())
            # Later batches append rows; Batch 9's result ends where Batch 10 begins.
            next_batch = raw.index(b'  {\n    "Name": "Move.AirSlash"')
            self.assertEqual(self.provenance["result_source_sha256"][family],
                             hashlib.sha256(raw[:next_batch - 2] + b"\n]\n").hexdigest().upper())

    def test_import_profile_selects_exactly_two_tables(self):
        self.assertEqual(("moves", "move_presentations"),
                         importer.DEX_PART2_DIRECT_DAMAGE_IMPORT_FAMILIES)
        self.assertIn(importer.DEX_PART2_DIRECT_DAMAGE_IMPORT_FAMILIES,
                      validation.APPROVED_IMPORT_PROFILES)

    def test_direct_damage_authoring_rules_reject_bad_shapes(self):
        def power(documents):
            self.row(documents, "moves", "Move.SonicBoom")["Power"] = 20

        def two_flags(documents):
            self.row(documents, "moves", "Move.SeismicToss")["Effects"][0]["Flags"] = [
                "UserLevelDamage", "OneHitKnockOut"]

        def zero_amount(documents):
            self.row(documents, "moves", "Move.DragonRage")["Effects"][0]["MagnitudeNumerator"] = 0

        def whole_fraction(documents):
            self.row(documents, "moves", "Move.SuperFang")["Effects"][0]["MagnitudeDenominator"] = 1

        def critical(documents):
            self.row(documents, "moves", "Move.Fissure")["Flags"].append("AlwaysCritical")

        def ordinary_without_power(documents):
            self.row(documents, "moves", "Move.Tackle")["Power"] = 0

        self.assertIn(("moves", "range.invalid"), self.codes(power))
        for mutate in (two_flags, zero_amount, whole_fraction, critical):
            self.assertIn(("moves", "effect.incompatible"), self.codes(mutate), mutate.__name__)
        self.assertIn(("moves", "range.invalid"), self.codes(ordinary_without_power))

    def test_changed_text_or_descriptor_fails_the_batch_pin(self):
        def text(documents):
            self.row(documents, "move_presentations", "Move.NightShade")["ShortDescription"] += "!"

        def accuracy(documents):
            self.row(documents, "moves", "Move.Guillotine")["Accuracy"] = 31

        self.assertIn(("move_presentations", "text.mismatch"), self.codes(text))
        self.assertIn(("moves", "source.mismatch"), self.codes(accuracy))


if __name__ == "__main__":
    unittest.main()
