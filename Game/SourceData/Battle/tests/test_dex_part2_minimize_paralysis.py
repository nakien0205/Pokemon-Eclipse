"""Batch 6 exact source rows, retained inputs, and bounded import profile."""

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


class DexPart2MinimizeParalysisTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial")
        if diagnostics:
            raise AssertionError(diagnostics)
        cls.provenance = json.loads((BATTLE_SOURCE / "dex_051_150_part2_batch6_provenance.json")
                                    .read_text(encoding="utf-8"))

    def validate(self, mutate=None, families=validation.DEX_PART2_MINIMIZE_PARALYSIS_IMPORT_FAMILIES):
        documents = copy.deepcopy(self.documents)
        if mutate:
            mutate(documents)
        return validation.validate_documents(documents, self.raw, families)

    def test_exact_rows_descriptions_retained_inputs_and_coverage_gap(self):
        result = self.validate()
        self.assertTrue(result.is_valid, result.diagnostics)
        facts = self.provenance["moves"]
        ids = {fact["move_id"] for fact in facts}
        self.assertEqual(7, len(facts))
        self.assertEqual(ids, set(validation.DEX_PART2_MINIMIZE_PARALYSIS))
        self.assertEqual(ids, {row["Name"] for row in self.documents["moves"][132:139]})
        self.assertEqual(ids, {row["Name"] for row in self.documents["move_presentations"][80:87]})
        self.assertEqual([{"Name": "Condition.Minimize", "Kind": "Volatile"}],
                         self.documents["conditions"][40:41])
        self.assertEqual((314, 312, 42), tuple(result.counts[f] for f in
                         ("moves", "move_presentations", "conditions")))
        for family in ("moves", "move_presentations", "conditions"):
            raw = before_row(before_discharge_correction(self.raw[family]), "Condition.FocusEnergy")
            if family != "conditions":
                boundary = raw.index(b'  {\n    "Name": "Move.DoubleTeam"')
                raw = raw[:boundary - 2] + b"\n]\n"
                self.assertEqual(json.loads(before_discharge_correction(self.raw[family]))[:139 if family == "moves" else 87],
                                 json.loads(raw))
            self.assertEqual(self.provenance["result_source_sha256"][family],
                             hashlib.sha256(raw).hexdigest().upper())
        for family in ("move_learnsets", "single_battle_move_exclusions"):
            self.assertEqual(self.provenance["retained_baseline_sha256"][family],
                             hashlib.sha256(self.raw[family]).hexdigest().upper())
        for fact in facts:
            text = next(row for row in self.documents["move_presentations"]
                        if row["Name"] == fact["move_id"])
            self.assertEqual(fact["description_sha256"],
                             hashlib.sha256(text["ShortDescription"].encode()).hexdigest())
        provenance = json.loads((BATTLE_SOURCE / "dex_051_150_provenance.json")
                                .read_text(encoding="utf-8"))
        in_range = {row["SpeciesFormId"] for row in self.documents["move_learnsets"]
                    if row["SpeciesFormId"] in provenance["national_dex_species_ids"]}
        self.assertEqual(100, len(in_range))
        refs = lambda rows: {fact["MoveId"] for row in rows
                             for family in ("LevelUpMoves", "EvolutionMoves")
                             for fact in row[family]}
        range_refs = refs(row for row in self.documents["move_learnsets"]
                          if row["SpeciesFormId"] in in_range)
        all_refs = refs(self.documents["move_learnsets"])
        defined = {row["Name"] for row in self.documents["moves"]}
        excluded = {row["Name"] for row in self.documents["single_battle_move_exclusions"]}
        self.assertEqual((403, 128, 127, 149),
                         (len(range_refs), len(range_refs - defined),
                          len(range_refs - defined - excluded), len(all_refs - defined)))

    def test_wrong_flags_effects_text_condition_and_extra_family_fail(self):
        cases = (
            lambda d: next(r for r in d["moves"] if r["Name"] == "Move.Minimize")
            ["Effects"][1]["Flags"].clear(),
            lambda d: next(r for r in d["moves"] if r["Name"] == "Move.Minimize")
            ["Effects"].reverse(),
            lambda d: next(r for r in d["moves"] if r["Name"] == "Move.BodySlam")
            ["Flags"].remove("MinimizedTargetHitAndDamage"),
            lambda d: next(r for r in d["moves"] if r["Name"] == "Move.ZapCannon")
            ["Effects"][1].__setitem__("ChanceNumerator", 30),
            lambda d: d["conditions"][-1].__setitem__("Kind", "MajorStatus"),
            lambda d: next(r for r in d["move_presentations"] if r["Name"] == "Move.Minimize")
            .__setitem__("ShortDescription", "Changed"),
        )
        for mutate in cases:
            with self.subTest(mutate=mutate):
                self.assertFalse(self.validate(mutate).is_valid)
        self.assertFalse(self.validate(families=("moves", "move_presentations", "conditions",
                                                 "single_battle_move_exclusions")).is_valid)


if __name__ == "__main__":
    unittest.main()
