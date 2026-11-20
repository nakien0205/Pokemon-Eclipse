"""Batch 17 Focus Energy: exact move, presentation, and volatile condition rows and pins."""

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


class DexPart2FocusEnergyTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial")
        if diagnostics:
            raise AssertionError(diagnostics)
        cls.provenance = json.loads((BATTLE_SOURCE / "dex_051_150_part2_batch17_provenance.json")
                                    .read_text(encoding="utf-8"))

    def codes(self, mutate):
        documents = copy.deepcopy(self.documents)
        mutate(documents)
        # Mutated documents no longer match the pinned bytes, so hash pins are skipped.
        result = validation.validate_documents(
            documents, dict(self.raw), validation.DEX_PART2_FOCUS_ENERGY_IMPORT_FAMILIES,
            accepted_hashes={})
        return {(item.family, item.code) for item in result.diagnostics}

    def row(self, name, family="moves", documents=None):
        documents = self.documents if documents is None else documents
        return next(row for row in documents[family] if row["Name"] == name)

    def test_exact_rows_text_and_retained_baseline(self):
        result = validation.validate_documents(
            self.documents, self.raw, validation.DEX_PART2_FOCUS_ENERGY_IMPORT_FAMILIES)
        self.assertTrue(result.is_valid, result.diagnostics)
        self.assertEqual(tuple(self.provenance["import_families"]), result.import_families)
        self.assertEqual((314, 312, 42), tuple(result.counts[family] for family in
                                               ("moves", "move_presentations", "conditions")))
        entry, = self.provenance["moves"]
        self.assertEqual(["Move.FocusEnergy"], list(validation.DEX_PART2_FOCUS_ENERGY))
        self.assertEqual("Move.FocusEnergy", self.documents["moves"][-1]["Name"])
        self.assertEqual("Move.FocusEnergy", self.documents["move_presentations"][-1]["Name"])
        self.assertEqual(self.provenance["condition"], self.documents["conditions"][-1])
        self.assertEqual(entry["row"], self.row("Move.FocusEnergy"))
        presentation = self.row("Move.FocusEnergy", "move_presentations")
        self.assertEqual(entry["display_name"], presentation["DisplayName"])
        self.assertEqual(entry["description_sha256"], hashlib.sha256(
            presentation["ShortDescription"].encode("utf-8")).hexdigest())
        for family, first in (("moves", "Move.FocusEnergy"), ("move_presentations", "Move.FocusEnergy"),
                              ("conditions", "Condition.FocusEnergy")):
            raw = self.raw[family]
            boundary = raw.index(b'  {\n    "Name": "' + first.encode() + b'"')
            self.assertEqual(self.provenance["retained_baseline_sha256"][family],
                             hashlib.sha256(raw[:boundary - 2] + b"\n]\n").hexdigest().upper())
            self.assertEqual(self.provenance["result_source_sha256"][family],
                             hashlib.sha256(raw).hexdigest().upper())

    def test_focus_energy_reuses_the_substitute_shape(self):
        move, substitute = self.row("Move.FocusEnergy"), self.row("Move.Substitute")
        self.assertEqual(("Status", "Self", True, 0, 30, []),
                         (move["Category"], move["TargetClass"], move["bAlwaysHits"], move["Accuracy"],
                          move["BasePP"], move["Flags"]))
        self.assertEqual([{**substitute["Effects"][0], "ConditionId": "Condition.FocusEnergy"}],
                         move["Effects"])

    def test_learnset_gap_after_batch(self):
        dex_ids = set(json.loads((BATTLE_SOURCE / "dex_051_150_provenance.json")
                                 .read_text(encoding="utf-8"))["national_dex_species_ids"])
        defined = {row["Name"] for row in self.documents["moves"]}

        def referenced(rows):
            return {entry["MoveId"] for row in rows
                    for family in ("LevelUpMoves", "EvolutionMoves") for entry in row[family]}

        learnsets = self.documents["move_learnsets"]
        in_range = referenced(row for row in learnsets if row["SpeciesFormId"] in dex_ids)
        self.assertEqual((128, 149), (len(in_range - defined), len(referenced(learnsets) - defined)))
        expected = self.provenance["expected_counts"]
        self.assertEqual((expected["range_undefined_move_ids"], expected["all_undefined_move_ids"]),
                         (128, 149))
        self.assertIn("Move.LaserFocus", referenced(learnsets) - defined)

    def test_import_profile_selects_exactly_three_tables(self):
        self.assertEqual(("moves", "move_presentations", "conditions"),
                         importer.DEX_PART2_FOCUS_ENERGY_IMPORT_FAMILIES)
        self.assertIn(importer.DEX_PART2_FOCUS_ENERGY_IMPORT_FAMILIES,
                      validation.APPROVED_IMPORT_PROFILES)

    def test_changed_facts_text_or_condition_fail_the_batch_pin(self):
        def other_condition(documents):
            self.row("Move.FocusEnergy", documents=documents)["Effects"][0]["ConditionId"] = "Condition.Minimize"

        def pp(documents):
            self.row("Move.FocusEnergy", documents=documents)["BasePP"] = 20

        def text(documents):
            self.row("Move.FocusEnergy", "move_presentations", documents)["DisplayName"] = "Focus"

        def condition_kind(documents):
            self.row("Condition.FocusEnergy", "conditions", documents)["Kind"] = "MajorStatus"

        for mutate in (other_condition, pp):
            self.assertIn(("moves", "source.mismatch"), self.codes(mutate), mutate.__name__)
        self.assertIn(("move_presentations", "text.mismatch"), self.codes(text))
        self.assertIn(("conditions", "source.mismatch"), self.codes(condition_kind))


if __name__ == "__main__":
    unittest.main()
