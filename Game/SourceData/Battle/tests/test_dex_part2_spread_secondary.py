"""Batch 13 exact spread-secondary rows, the Discharge correction, and their pins."""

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


ALL_OPPONENTS = ("Move.RockSlide", "Move.Twister", "Move.IcyWind", "Move.HeatWave",
                 "Move.MuddyWater", "Move.Acid", "Move.Bubble", "Move.PoisonGas")
ALL_ADJACENT = ("Move.Bulldoze", "Move.LavaPlume", "Move.SludgeWave", "Move.Discharge")


class DexPart2SpreadSecondaryTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial")
        if diagnostics:
            raise AssertionError(diagnostics)
        cls.provenance = json.loads((BATTLE_SOURCE / "dex_051_150_part2_batch13_provenance.json")
                                    .read_text(encoding="utf-8"))

    def codes(self, mutate):
        documents = copy.deepcopy(self.documents)
        mutate(documents)
        # Mutated documents no longer match the pinned bytes, so hash pins are skipped.
        result = validation.validate_documents(
            documents, dict(self.raw), validation.DEX_PART2_SPREAD_SECONDARY_IMPORT_FAMILIES,
            accepted_hashes={})
        return {(item.family, item.code) for item in result.diagnostics}

    @staticmethod
    def row(documents, family, move_id):
        return next(row for row in documents[family] if row["Name"] == move_id)

    def test_exact_rows_text_and_retained_baseline(self):
        result = validation.validate_documents(
            self.documents, self.raw, validation.DEX_PART2_SPREAD_SECONDARY_IMPORT_FAMILIES)
        self.assertTrue(result.is_valid, result.diagnostics)
        self.assertEqual(tuple(self.provenance["import_families"]), result.import_families)
        self.assertEqual((279, 277), (result.counts["moves"], result.counts["move_presentations"]))
        entries = self.provenance["moves"]
        ids = [entry["move_id"] for entry in entries]
        self.assertEqual(12, len(ids))
        self.assertEqual(ids, list(validation.DEX_PART2_SPREAD_SECONDARY))
        appended = ids[:-1]
        self.assertEqual(appended, [row["Name"] for row in self.documents["moves"][248:259]])
        self.assertEqual(appended, [row["Name"] for row in self.documents["move_presentations"][246:257]])
        for entry in entries:
            self.assertEqual(entry["row"], self.row(self.documents, "moves", entry["move_id"]))
            presentation = self.row(self.documents, "move_presentations", entry["move_id"])
            self.assertEqual(entry["display_name"], presentation["DisplayName"])
            self.assertEqual(entry["description_sha256"], hashlib.sha256(
                presentation["ShortDescription"].encode("utf-8")).hexdigest())
        for family in ("moves", "move_presentations"):
            raw = before_discharge_correction(self.raw[family])
            boundary = raw.index(b'  {\n    "Name": "Move.RockSlide"')
            self.assertEqual(self.provenance["retained_baseline_sha256"][family],
                             hashlib.sha256(raw[:boundary - 2] + b"\n]\n").hexdigest().upper())
            # Later batches append rows; Batch 13's result ends where Batch 14 begins.
            next_batch = self.raw[family].index(b'  {\n    "Name": "Move.BraveBird"')
            self.assertEqual(self.provenance["result_source_sha256"][family], hashlib.sha256(
                self.raw[family][:next_batch - 2] + b"\n]\n").hexdigest().upper())

    def test_spread_shapes_and_secondaries(self):
        for move_id in ALL_OPPONENTS + ALL_ADJACENT:
            move = self.row(self.documents, "moves", move_id)
            expected = "FixedOpponentSpreadSet" if move_id in ALL_OPPONENTS else "FixedSpreadSet"
            self.assertEqual(expected, move["TargetClass"], move_id)
            self.assertEqual({"AllResolvedTargets"}, {effect["Target"] for effect in move["Effects"]}, move_id)
        flinch = {move_id: self.row(self.documents, "moves", move_id)["Effects"][1]
                  for move_id in ("Move.RockSlide", "Move.Twister")}
        self.assertEqual({"Move.RockSlide": 30, "Move.Twister": 20},
                         {move_id: effect["ChanceNumerator"] for move_id, effect in flinch.items()})
        self.assertEqual({"Condition.Flinch"}, {effect["ConditionId"] for effect in flinch.values()})
        twister_flags = self.row(self.documents, "moves", "Move.Twister")["Flags"]
        for flag in ("ReachesAirborneSemiInvulnerableTarget",
                     "DoublesPowerAgainstAirborneSemiInvulnerableTarget"):
            self.assertIn(flag, twister_flags)
        self.assertIn("ReducedByGrassyTerrain", self.row(self.documents, "moves", "Move.Bulldoze")["Flags"])
        gas = self.row(self.documents, "moves", "Move.PoisonGas")
        self.assertEqual(("Status", 90, 1, 1), (gas["Category"], gas["Accuracy"],
                         gas["Effects"][0]["ChanceNumerator"], gas["Effects"][0]["ChanceDenominator"]))

    def test_discharge_correction_keeps_batch6_facts_and_text(self):
        corrected = self.row(self.documents, "moves", "Move.Discharge")
        original = json.loads(before_discharge_correction(self.raw["moves"]))
        batch6 = next(row for row in original if row["Name"] == "Move.Discharge")
        self.assertEqual("SelectedOpponent", batch6["TargetClass"])
        for key in corrected:
            if key not in ("TargetClass", "Effects"):
                self.assertEqual(batch6[key], corrected[key], key)
        for before, after in zip(batch6["Effects"], corrected["Effects"], strict=True):
            self.assertEqual({**before, "Target": "AllResolvedTargets"}, after)

    def test_learnset_gap_after_batch(self):
        dex_ids = set(json.loads((BATTLE_SOURCE / "dex_051_150_provenance.json")
                                 .read_text(encoding="utf-8"))["national_dex_species_ids"])
        defined = {row["Name"] for row in self.documents["moves"]}

        def referenced(rows):
            return {entry["MoveId"] for row in rows
                    for family in ("LevelUpMoves", "EvolutionMoves") for entry in row[family]}

        learnsets = self.documents["move_learnsets"]
        in_range = referenced(row for row in learnsets if row["SpeciesFormId"] in dex_ids)
        self.assertEqual((153, 184), (len(in_range - defined), len(referenced(learnsets) - defined)))
        expected = self.provenance["expected_counts"]
        self.assertEqual((expected["range_undefined_move_ids"], expected["all_undefined_move_ids"]),
                         (171, 204))

    def test_import_profile_selects_exactly_two_tables(self):
        self.assertEqual(("moves", "move_presentations"),
                         importer.DEX_PART2_SPREAD_SECONDARY_IMPORT_FAMILIES)
        self.assertIn(importer.DEX_PART2_SPREAD_SECONDARY_IMPORT_FAMILIES,
                      validation.APPROVED_IMPORT_PROFILES)

    def test_airborne_doubling_needs_the_reach_flag(self):
        def doubling_alone(documents):
            self.row(documents, "moves", "Move.Twister")["Flags"].remove(
                "ReachesAirborneSemiInvulnerableTarget")

        self.assertIn(("moves", "effect.incompatible"), self.codes(doubling_alone))

    def test_changed_facts_or_text_fail_the_batch_pin(self):
        def single_target(documents):
            self.row(documents, "moves", "Move.HeatWave")["TargetClass"] = "SelectedOpponent"

        def chance(documents):
            self.row(documents, "moves", "Move.LavaPlume")["Effects"][1]["ChanceNumerator"] = 10

        def discharge_reverted(documents):
            discharge = self.row(documents, "moves", "Move.Discharge")
            discharge["TargetClass"] = "SelectedOpponent"
            for effect in discharge["Effects"]:
                effect["Target"] = "ResolvedTarget"

        def text(documents):
            self.row(documents, "move_presentations", "Move.RockSlide")["DisplayName"] = "Rock Throw"

        for mutate in (single_target, chance, discharge_reverted):
            self.assertIn(("moves", "source.mismatch"), self.codes(mutate), mutate.__name__)
        self.assertIn(("move_presentations", "text.mismatch"), self.codes(text))


if __name__ == "__main__":
    unittest.main()
