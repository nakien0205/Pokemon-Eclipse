"""Batch 5 source facts, retained data, and import preflight."""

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


class DexPart2SingleStatStagesTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial"
        )
        if diagnostics:
            raise AssertionError(diagnostics)
        cls.provenance = json.loads(
            (BATTLE_SOURCE / "dex_051_150_part2_batch5_provenance.json").read_text(
                encoding="utf-8"
            )
        )

    def validate(self, mutate=None, families=validation.DEX_PART2_SINGLE_STAT_STAGES_IMPORT_FAMILIES):
        documents = copy.deepcopy(self.documents)
        if mutate:
            mutate(documents)
        return validation.validate_documents(documents, self.raw, families)

    def test_exact_six_rows_text_retained_baseline_and_gap(self):
        result = self.validate()
        self.assertTrue(result.is_valid, result.diagnostics)
        facts = self.provenance["moves"]
        self.assertEqual(6, len(facts))
        self.assertEqual(set(validation.DEX_PART2_SINGLE_STAT_STAGES),
                         {row["move_id"] for row in facts})
        self.assertEqual((132, 80), (result.counts["moves"], result.counts["move_presentations"]))
        for fact in facts:
            move_id = fact["move_id"]
            move = next(row for row in self.documents["moves"] if row["Name"] == move_id)
            text = next(row for row in self.documents["move_presentations"]
                        if row["Name"] == move_id)
            self.assertEqual((fact["type"], fact["category"], fact["power"],
                              fact["base_pp"], fact["always_hits"], fact["accuracy"],
                              fact["priority"], fact["target_class"]),
                             (move["Type"], move["Category"], move["Power"],
                              move["BasePP"], move["bAlwaysHits"], move["Accuracy"],
                              move["Priority"], move["TargetClass"]))
            self.assertEqual(fact["stat"], move["Effects"][0]["Stat"])
            self.assertEqual(fact["stage_delta"], move["Effects"][0]["MagnitudeNumerator"])
            self.assertEqual(fact["blocked_by_protect"], "BlockedByProtect" in move["Flags"])
            self.assertEqual(fact["display_name"], text["DisplayName"])
            self.assertEqual(fact["description_sha256"],
                             hashlib.sha256(text["ShortDescription"].encode("utf-8")).hexdigest())
        for family in ("moves", "move_presentations"):
            raw = self.raw[family]
            boundary = raw.index(b'  {\n    "Name": "Move.Meditate"')
            retained = raw[:boundary - 2] + b"\n]\n"
            self.assertEqual(self.provenance["retained_baseline_sha256"][family],
                             hashlib.sha256(retained).hexdigest().upper())
            self.assertEqual(self.documents[family][:126 if family == "moves" else 74],
                             json.loads(retained))
            self.assertEqual(self.provenance["result_source_sha256"][family],
                             hashlib.sha256(raw).hexdigest().upper())
        for family in ("move_learnsets", "single_battle_move_exclusions"):
            self.assertEqual(self.provenance["retained_baseline_sha256"][family],
                             hashlib.sha256(self.raw[family]).hexdigest().upper())
        self.assertEqual([{"Name": "Move.AllySwitch",
                           "Reason": validation.ALLY_SWITCH_EXCLUSION_REASON}],
                         self.documents["single_battle_move_exclusions"])
        dex_ids = set(json.loads((BATTLE_SOURCE / "dex_051_150_provenance.json").read_text(
            encoding="utf-8"))["national_dex_species_ids"])
        refs = lambda rows: {entry["MoveId"] for row in rows
                             for family in ("LevelUpMoves", "EvolutionMoves")
                             for entry in row[family]}
        in_range = refs(row for row in self.documents["move_learnsets"]
                        if row["SpeciesFormId"] in dex_ids)
        all_refs = refs(self.documents["move_learnsets"])
        defined = {row["Name"] for row in self.documents["moves"]}
        excluded = {row["Name"] for row in self.documents["single_battle_move_exclusions"]}
        self.assertEqual((403, 285, 284, 331), (len(in_range), len(in_range - defined),
                                                 len(in_range - defined - excluded),
                                                 len(all_refs - defined)))

    def test_wrong_rows_missing_rows_and_third_family_fail_preflight(self):
        changes = (
            ("Move.Meditate", "Effects", lambda row: row["Effects"][0].__setitem__("MagnitudeNumerator", 2)),
            ("Move.Barrier", "Effects", lambda row: row["Effects"].append(copy.deepcopy(row["Effects"][0]))),
            ("Move.RockPolish", "TargetClass", lambda row: row.__setitem__("TargetClass", "SelectedOpponent")),
            ("Move.Kinesis", "Accuracy", lambda row: row.__setitem__("Accuracy", 100)),
            ("Move.Smokescreen", "Priority", lambda row: row.__setitem__("Priority", 1)),
            ("Move.FakeTears", "Effects", lambda row: row["Effects"][0].__setitem__("Stat", "Defense")),
        )
        for move_id, field, change in changes:
            with self.subTest(move_id=move_id, field=field):
                result = self.validate(lambda docs: change(next(
                    row for row in docs["moves"] if row["Name"] == move_id)))
                self.assertTrue(any(item.family == "moves" and item.row == move_id
                                    and item.field == field and item.code == "source.mismatch"
                                    for item in result.diagnostics), result.diagnostics)
        result = self.validate(lambda docs: docs["move_presentations"].pop())
        self.assertTrue(any(item.family == "move_presentations" and
                            item.code == "reference.missing" for item in result.diagnostics))
        result = self.validate(lambda docs: next(row for row in docs["move_presentations"]
            if row["Name"] == "Move.Kinesis").__setitem__("ShortDescription", "Wrong"))
        self.assertTrue(any(item.family == "move_presentations" and
                            item.code == "text.mismatch" for item in result.diagnostics))
        self.assertNotIn("single_battle_move_exclusions",
                         validation.DEX_PART2_SINGLE_STAT_STAGES_IMPORT_FAMILIES)
        result = self.validate(families=("move_presentations", "moves"))
        self.assertTrue(any(item.code == "allowlist.incomplete" for item in result.diagnostics))


if __name__ == "__main__":
    unittest.main()
