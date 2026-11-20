"""Batch 8 exact self-heal rows, retained baseline, and live coverage."""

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


class DexPart2SelfHealTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial")
        if diagnostics:
            raise AssertionError(diagnostics)
        cls.provenance = json.loads((BATTLE_SOURCE / "dex_051_150_part2_batch8_provenance.json")
                                    .read_text(encoding="utf-8"))

    def validate(self, mutate=None, raw_mutate=None,
                 families=validation.DEX_PART2_SELF_HEAL_IMPORT_FAMILIES):
        documents = copy.deepcopy(self.documents)
        raw = dict(self.raw)
        if mutate:
            mutate(documents)
        if raw_mutate:
            raw_mutate(raw)
        return validation.validate_documents(documents, raw, families)

    @staticmethod
    def row(documents, family, move_id):
        return next(row for row in documents[family] if row["Name"] == move_id)

    def test_exact_rows_text_retained_bytes_and_live_gap(self):
        result = self.validate()
        self.assertTrue(result.is_valid, result.diagnostics)
        self.assertEqual((314, 312, 42), tuple(result.counts[family] for family in
                         ("moves", "move_presentations", "conditions")))
        self.assertEqual(("moves", "move_presentations"), result.import_families)
        self.assertEqual(result.import_families, tuple(self.provenance["import_families"]))
        ids = {entry["move_id"] for entry in self.provenance["moves"]}
        self.assertEqual(ids, set(validation.DEX_PART2_SELF_HEAL))
        self.assertEqual(ids, {row["Name"] for row in self.documents["moves"][142:144]})
        self.assertEqual(ids, {row["Name"] for row in self.documents["move_presentations"][90:92]})
        for entry in self.provenance["moves"]:
            move_id = entry["move_id"]
            move = self.row(self.documents, "moves", move_id)
            presentation = self.row(self.documents, "move_presentations", move_id)
            self.assertEqual(("Normal", "Status", 0, True, 0, True, 10, True, 0,
                              "Self", []),
                             tuple(move[field] for field in ("Type", "Category", "Power",
                                 "bAlwaysHits", "Accuracy", "bUsesPP", "BasePP",
                                 "bAllowsPPBoosts", "Priority", "TargetClass", "Flags")))
            self.assertEqual(1, len(move["Effects"]))
            self.assertEqual(("Heal", "User", 1, 2, ["MinimumOne"]),
                             tuple(move["Effects"][0][field] for field in
                                   ("Kind", "Target", "MagnitudeNumerator",
                                    "MagnitudeDenominator", "Flags")))
            self.assertEqual(entry["display_name"], presentation["DisplayName"])
            self.assertEqual(entry["description_sha256"], hashlib.sha256(
                presentation["ShortDescription"].encode("utf-8")).hexdigest())
        for family in ("moves", "move_presentations"):
            raw = before_discharge_correction(self.raw[family])
            boundary = raw.index(b'  {\n    "Name": "Move.SoftBoiled"')
            retained = raw[:boundary - 2] + b"\n]\n"
            self.assertEqual(self.provenance["retained_baseline_sha256"][family],
                             hashlib.sha256(retained).hexdigest().upper())
            self.assertEqual(json.loads(before_discharge_correction(self.raw[family]))[:142 if family == "moves" else 90],
                             json.loads(retained))
            # Later batches append rows; Batch 8's result ends where the next batch begins.
            next_batch = raw.index(b'  {\n    "Name": "Move.SonicBoom"' if family == "moves"
                                   else b'  {\n    "Name": "Move.SwordsDance"')
            self.assertEqual(self.provenance["result_source_sha256"][family],
                             hashlib.sha256(raw[:next_batch - 2] + b"\n]\n").hexdigest().upper())
        for family in ("move_learnsets", "single_battle_move_exclusions", "conditions"):
            # Batch 17 appended Condition.FocusEnergy after this batch.
            self.assertEqual(self.provenance["retained_baseline_sha256"][family],
                             hashlib.sha256(before_row(self.raw[family], "Condition.FocusEnergy"))
                             .hexdigest().upper())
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
        self.assertEqual({"Move.AllySwitch"}, excluded)
        self.assertEqual((100, 403, 275, 128, 127, 149),
                         (len(dex_ids), len(in_range), len(in_range & defined),
                          len(in_range - defined), len(in_range - defined - excluded),
                          len(all_refs - defined)))
        self.assertTrue(ids <= in_range)

    def test_wrong_descriptor_text_hash_and_extra_family_fail_preflight(self):
        for move_id in validation.DEX_PART2_SELF_HEAL:
            for field, change in (
                ("BasePP", lambda row: row.__setitem__("BasePP", 5)),
                ("TargetClass", lambda row: row.__setitem__("TargetClass", "SelectedOpponent")),
                ("Flags", lambda row: row["Flags"].append("BlockedByProtect")),
                ("Effects", lambda row: row["Effects"][0].__setitem__("MagnitudeDenominator", 4)),
                ("Effects", lambda row: row["Effects"][0]["Flags"].clear()),
            ):
                with self.subTest(move_id=move_id, field=field, change=change):
                    result = self.validate(lambda docs: change(self.row(docs, "moves", move_id)))
                    self.assertTrue(any(item.family == "moves" and item.row == move_id
                                        and item.code == "source.mismatch"
                                        for item in result.diagnostics), result.diagnostics)
            result = self.validate(lambda docs: self.row(docs, "move_presentations", move_id)
                                   .__setitem__("ShortDescription", "Changed."))
            self.assertTrue(any(item.family == "move_presentations" and item.row == move_id
                                and item.code == "text.mismatch" for item in result.diagnostics),
                            result.diagnostics)
        result = self.validate(raw_mutate=lambda raw: raw.__setitem__(
            "moves", raw["moves"] + b" "))
        self.assertTrue(any(item.family == "moves" and item.code == "hash.mismatch"
                            for item in result.diagnostics), result.diagnostics)
        self.assertTrue(any(item.code == "allowlist.incomplete" for item in self.validate(
            families=("moves", "move_presentations", "abilities")).diagnostics))


if __name__ == "__main__":
    unittest.main()
