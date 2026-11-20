"""Batch 7 exact source, retained history, coverage, and two-table boundary."""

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
from source_history import before_discharge_correction, before_row  # noqa: E402


class DexPart2EvasionSpreadStatStagesTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial")
        if diagnostics:
            raise AssertionError(diagnostics)
        cls.provenance = json.loads(
            (BATTLE_SOURCE / "dex_051_150_part2_batch7_provenance.json")
            .read_text(encoding="utf-8"))

    def validate(self, mutate=None, raw_mutate=None,
                 families=validation.DEX_PART2_EVASION_SPREAD_STAT_STAGES_IMPORT_FAMILIES):
        documents = copy.deepcopy(self.documents)
        raw = dict(self.raw)
        if mutate:
            mutate(documents)
        if raw_mutate:
            raw_mutate(raw)
        return validation.validate_documents(documents, raw, families)

    @staticmethod
    def move(documents, move_id):
        return next(row for row in documents["moves"] if row["Name"] == move_id)

    @staticmethod
    def text(documents, move_id):
        return next(row for row in documents["move_presentations"]
                    if row["Name"] == move_id)

    def test_exact_facts_text_retained_inputs_and_gap(self):
        result = self.validate()
        self.assertTrue(result.is_valid, result.diagnostics)
        self.assertEqual((314, 312, 42), tuple(result.counts[family] for family in
                         ("moves", "move_presentations", "conditions")))
        self.assertEqual(("moves", "move_presentations"), result.import_families)
        self.assertEqual(result.import_families,
                         tuple(self.provenance["import_families"]))
        facts = self.provenance["moves"]
        ids = {entry["move_id"] for entry in facts}
        self.assertEqual(3, len(ids))
        self.assertEqual(ids, set(validation.DEX_PART2_EVASION_SPREAD_STAT_STAGES))
        self.assertEqual(ids, {row["Name"] for row in self.documents["moves"][139:142]})
        self.assertEqual(ids, {row["Name"] for row in self.documents["move_presentations"][87:90]})
        for entry in facts:
            move_id = entry["move_id"]
            move = self.move(self.documents, move_id)
            text = self.text(self.documents, move_id)
            effect = move["Effects"][0]
            self.assertEqual((entry["type"], entry["category"], entry["power"],
                              entry["base_pp"], entry["accuracy"], entry["priority"],
                              entry["target_class"], entry["mapped_move_flags"]),
                             (move["Type"], move["Category"], move["Power"],
                              move["BasePP"], move["Accuracy"], move["Priority"],
                              move["TargetClass"], move["Flags"]))
            self.assertEqual((entry["effect_target"], entry["stat"], entry["stage_delta"]),
                             (effect["Target"], effect["Stat"], effect["MagnitudeNumerator"]))
            self.assertEqual(entry["description_sha256"], hashlib.sha256(
                text["ShortDescription"].encode("utf-8")).hexdigest())
            self.assertEqual(validation.DEX_PART2_EVASION_SPREAD_STAT_STAGES[move_id][8],
                             text["DisplayName"])
        for family in ("moves", "move_presentations"):
            raw = before_discharge_correction(self.raw[family])
            batch8_boundary = raw.index(b'  {\n    "Name": "Move.SoftBoiled"')
            batch7_result = raw[:batch8_boundary - 2] + b"\n]\n"
            boundary = batch7_result.index(b'  {\n    "Name": "Move.DoubleTeam"')
            retained = batch7_result[:boundary - 2] + b"\n]\n"
            self.assertEqual(self.provenance["retained_baseline_sha256"][family],
                             hashlib.sha256(retained).hexdigest().upper())
            self.assertEqual(json.loads(before_discharge_correction(self.raw[family]))[:139 if family == "moves" else 87],
                             json.loads(retained))
            self.assertEqual(self.provenance["result_source_sha256"][family],
                             hashlib.sha256(batch7_result).hexdigest().upper())
        for family in ("move_learnsets", "single_battle_move_exclusions", "conditions"):
            # Batch 17 appended Condition.FocusEnergy after this batch.
            self.assertEqual(self.provenance["retained_baseline_sha256"][family],
                             hashlib.sha256(before_row(self.raw[family], "Condition.FocusEnergy"))
                             .hexdigest().upper())
        self.assertEqual([{"Name": "Move.AllySwitch",
                           "Reason": validation.ALLY_SWITCH_EXCLUSION_REASON}],
                         self.documents["single_battle_move_exclusions"])
        dex_ids = set(json.loads((BATTLE_SOURCE / "dex_051_150_provenance.json")
                                 .read_text(encoding="utf-8"))["national_dex_species_ids"])
        refs = lambda rows: {entry["MoveId"] for row in rows
                             for family in ("LevelUpMoves", "EvolutionMoves")
                             for entry in row[family]}
        in_range = refs(row for row in self.documents["move_learnsets"]
                        if row["SpeciesFormId"] in dex_ids)
        all_refs = refs(self.documents["move_learnsets"])
        defined = {row["Name"] for row in self.documents["moves"]}
        excluded = {row["Name"] for row in self.documents["single_battle_move_exclusions"]}
        self.assertTrue(ids <= in_range)
        self.assertEqual((100, 403, 275, 128, 127, 149),
                         (len(dex_ids), len(in_range), len(in_range & defined),
                          len(in_range - defined), len(in_range - defined - excluded),
                          len(all_refs - defined)))

    def test_wrong_rows_text_and_unapproved_union_fail_preflight(self):
        cases = (
            ("Move.DoubleTeam", "TargetClass", lambda row: row.__setitem__("TargetClass", "SelectedOpponent")),
            ("Move.Growl", "TargetClass", lambda row: row.__setitem__("TargetClass", "SelectedOpponent")),
            ("Move.Growl", "Flags", lambda row: row["Flags"].remove("BypassesSubstitute")),
            ("Move.SweetScent", "Flags", lambda row: row["Flags"].append("BypassesSubstitute")),
            ("Move.SweetScent", "Accuracy", lambda row: row.__setitem__("Accuracy", 0)),
            ("Move.SweetScent", "Effects", lambda row: row["Effects"][0].__setitem__("MagnitudeNumerator", -1)),
            ("Move.DoubleTeam", "Effects", lambda row: row["Effects"].append(copy.deepcopy(row["Effects"][0]))),
        )
        for move_id, field, change in cases:
            with self.subTest(move_id=move_id, field=field):
                result = self.validate(lambda docs: change(self.move(docs, move_id)))
                self.assertTrue(any(item.family == "moves" and item.row == move_id
                                    and item.field == field and item.code == "source.mismatch"
                                    for item in result.diagnostics), result.diagnostics)
        for move_id in ("Move.Growl", "Move.SweetScent"):
            result = self.validate(lambda docs: self.text(docs, move_id).__setitem__(
                "ShortDescription", self.text(docs, move_id)["ShortDescription"]
                .replace("Pokémon", "Pok\ufffdmon")))
            self.assertTrue(any(item.family == "move_presentations" and item.row == move_id
                                and item.field == "ShortDescription" and item.code == "text.mismatch"
                                for item in result.diagnostics), result.diagnostics)
        result = self.validate(lambda docs: docs["moves"].append(
            copy.deepcopy(self.move(docs, "Move.DoubleTeam"))))
        self.assertFalse(result.is_valid)
        result = self.validate(lambda docs: docs["move_presentations"].pop())
        self.assertFalse(result.is_valid)
        result = self.validate(families=("moves", "move_presentations", "conditions",
                                         "single_battle_move_exclusions"))
        self.assertTrue(any(item.code == "allowlist.incomplete"
                            for item in result.diagnostics))

    def test_source_hash_mismatch_rejected(self):
        result = self.validate(raw_mutate=lambda raw: raw.__setitem__(
            "moves", raw["moves"] + b" "))
        self.assertTrue(any(item.family == "moves" and item.code == "hash.mismatch"
                            for item in result.diagnostics), result.diagnostics)


if __name__ == "__main__":
    unittest.main()
