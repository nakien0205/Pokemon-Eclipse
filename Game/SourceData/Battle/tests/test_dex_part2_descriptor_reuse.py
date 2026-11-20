"""Batch 14 exact rows built from existing descriptors, and their pins."""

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


class DexPart2DescriptorReuseTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial")
        if diagnostics:
            raise AssertionError(diagnostics)
        cls.provenance = json.loads((BATTLE_SOURCE / "dex_051_150_part2_batch14_provenance.json")
                                    .read_text(encoding="utf-8"))

    def codes(self, mutate):
        documents = copy.deepcopy(self.documents)
        mutate(documents)
        # Mutated documents no longer match the pinned bytes, so hash pins are skipped.
        result = validation.validate_documents(
            documents, dict(self.raw), validation.DEX_PART2_DESCRIPTOR_REUSE_IMPORT_FAMILIES,
            accepted_hashes={})
        return {(item.family, item.code) for item in result.diagnostics}

    def row(self, move_id, family="moves", documents=None):
        documents = self.documents if documents is None else documents
        return next(row for row in documents[family] if row["Name"] == move_id)

    def kinds(self, move_id):
        return [(effect["Kind"], effect["Target"], effect["ConditionId"])
                for effect in self.row(move_id)["Effects"]]

    def test_exact_rows_text_and_retained_baseline(self):
        result = validation.validate_documents(
            self.documents, self.raw, validation.DEX_PART2_DESCRIPTOR_REUSE_IMPORT_FAMILIES)
        self.assertTrue(result.is_valid, result.diagnostics)
        self.assertEqual(tuple(self.provenance["import_families"]), result.import_families)
        self.assertEqual((314, 312), (result.counts["moves"], result.counts["move_presentations"]))
        entries = self.provenance["moves"]
        ids = [entry["move_id"] for entry in entries]
        self.assertEqual(20, len(ids))
        self.assertEqual(ids, list(validation.DEX_PART2_DESCRIPTOR_REUSE))
        self.assertEqual(ids, [row["Name"] for row in self.documents["moves"][259:279]])
        self.assertEqual(ids, [row["Name"] for row in self.documents["move_presentations"][257:277]])
        for entry in entries:
            self.assertEqual(entry["row"], self.row(entry["move_id"]))
            presentation = self.row(entry["move_id"], "move_presentations")
            self.assertEqual(entry["display_name"], presentation["DisplayName"])
            self.assertEqual(entry["description_sha256"], hashlib.sha256(
                presentation["ShortDescription"].encode("utf-8")).hexdigest())
        for family in ("moves", "move_presentations"):
            raw = self.raw[family]
            boundary = raw.index(b'  {\n    "Name": "Move.BraveBird"')
            self.assertEqual(self.provenance["retained_baseline_sha256"][family],
                             hashlib.sha256(raw[:boundary - 2] + b"\n]\n").hexdigest().upper())
            # Later batches append rows; Batch 14's result ends where Batch 15 begins.
            next_batch = raw.index(b'  {\n    "Name": "Move.FireFang"')
            self.assertEqual(self.provenance["result_source_sha256"][family], hashlib.sha256(
                raw[:next_batch - 2] + b"\n]\n").hexdigest().upper())

    def test_recoil_drain_and_thaw(self):
        for move_id in ("Move.BraveBird", "Move.WoodHammer", "Move.FlareBlitz"):
            recoil = self.row(move_id)["Effects"][1]
            self.assertEqual(("Recoil", "User", 1, 3), (recoil["Kind"], recoil["Target"],
                             recoil["MagnitudeNumerator"], recoil["MagnitudeDenominator"]), move_id)
        self.assertIn("ThawsUser", self.row("Move.FlareBlitz")["Flags"])
        burn = self.row("Move.FlareBlitz")["Effects"][2]
        self.assertEqual(("Condition.Burn", 10, 100),
                         (burn["ConditionId"], burn["ChanceNumerator"], burn["ChanceDenominator"]))
        drain = self.row("Move.DrainingKiss")["Effects"][1]
        self.assertEqual(("Drain", 3, 4), (drain["Kind"], drain["MagnitudeNumerator"],
                                           drain["MagnitudeDenominator"]))

    def test_trap_protect_and_self_stat_shapes(self):
        wrap = self.row("Move.Wrap")["Effects"][1]
        for move_id in ("Move.Bind", "Move.Clamp", "Move.FireSpin", "Move.SandTomb"):
            self.assertEqual(wrap, self.row(move_id)["Effects"][1], move_id)
        self.assertEqual(self.row("Move.Protect")["Effects"], self.row("Move.Detect")["Effects"])
        self.assertEqual((4, "Self"), (self.row("Move.Detect")["Priority"],
                                       self.row("Move.Detect")["TargetClass"]))
        expected = {"Move.BulkUp": ["Attack", "Defense"],
                    "Move.CalmMind": ["SpecialAttack", "SpecialDefense"],
                    "Move.Coil": ["Attack", "Defense", "Accuracy"],
                    "Move.CosmicPower": ["Defense", "SpecialDefense"]}
        for move_id, stats in expected.items():
            effects = self.row(move_id)["Effects"]
            self.assertEqual(stats, [effect["Stat"] for effect in effects], move_id)
            self.assertEqual({("User", 1, 1, 1)}, {(effect["Target"], effect["ChanceNumerator"],
                             effect["ChanceDenominator"], effect["MagnitudeNumerator"])
                             for effect in effects}, move_id)
        for move_id, stat, chance in (("Move.FlameCharge", "Speed", 100),
                                      ("Move.ChargeBeam", "SpecialAttack", 70)):
            boost = self.row(move_id)["Effects"][1]
            self.assertEqual(("User", stat, chance, 100), (boost["Target"], boost["Stat"],
                             boost["ChanceNumerator"], boost["ChanceDenominator"]), move_id)

    def test_two_turn_and_spread_shapes(self):
        charge = ("Charge", "User", "Condition.Charging")
        self.assertEqual([charge, ("Damage", "AllResolvedTargets", "None")], self.kinds("Move.RazorWind"))
        self.assertEqual([charge, ("Damage", "ResolvedTarget", "None"),
                          ("ApplyCondition", "ResolvedTarget", "Condition.Flinch")],
                         self.kinds("Move.SkyAttack"))
        self.assertEqual([charge, ("SemiInvulnerability", "User", "Condition.FlySemiInvulnerable"),
                          ("Damage", "ResolvedTarget", "None"),
                          ("ApplyCondition", "ResolvedTarget", "Condition.Paralysis")],
                         self.kinds("Move.Bounce"))
        self.assertEqual(self.row("Move.Fly")["TargetClass"], self.row("Move.Bounce")["TargetClass"])
        for move_id in ("Move.RazorWind", "Move.SkyAttack"):
            self.assertIn("HighCriticalRatio", self.row(move_id)["Flags"])
        for move_id in ("Move.RazorWind", "Move.DisarmingVoice", "Move.Blizzard"):
            self.assertEqual("FixedOpponentSpreadSet", self.row(move_id)["TargetClass"], move_id)
        voice = self.row("Move.DisarmingVoice")
        self.assertEqual((True, 0), (voice["bAlwaysHits"], voice["Accuracy"]))
        self.assertIn("BypassesSubstitute", voice["Flags"])
        freeze = self.row("Move.Blizzard")["Effects"][1]
        self.assertEqual(("AllResolvedTargets", "Condition.Freeze", 10), (
            freeze["Target"], freeze["ConditionId"], freeze["ChanceNumerator"]))

    def test_learnset_gap_after_batch(self):
        dex_ids = set(json.loads((BATTLE_SOURCE / "dex_051_150_provenance.json")
                                 .read_text(encoding="utf-8"))["national_dex_species_ids"])
        defined = {row["Name"] for row in self.documents["moves"]}

        def referenced(rows):
            return {entry["MoveId"] for row in rows
                    for family in ("LevelUpMoves", "EvolutionMoves") for entry in row[family]}

        learnsets = self.documents["move_learnsets"]
        in_range = referenced(row for row in learnsets if row["SpeciesFormId"] in dex_ids)
        # Live gap after Batch 16; the provenance keeps the gap Batch 14 left.
        self.assertEqual((128, 149), (len(in_range - defined), len(referenced(learnsets) - defined)))
        expected = self.provenance["expected_counts"]
        self.assertEqual((expected["range_undefined_move_ids"], expected["all_undefined_move_ids"]),
                         (153, 184))

    def test_import_profile_selects_exactly_two_tables(self):
        self.assertEqual(("moves", "move_presentations"),
                         importer.DEX_PART2_DESCRIPTOR_REUSE_IMPORT_FAMILIES)
        self.assertIn(importer.DEX_PART2_DESCRIPTOR_REUSE_IMPORT_FAMILIES,
                      validation.APPROVED_IMPORT_PROFILES)

    def test_changed_facts_or_text_fail_the_batch_pin(self):
        def recoil(documents):
            self.row("Move.BraveBird", documents=documents)["Effects"][1]["MagnitudeDenominator"] = 4

        def no_charge(documents):
            effects = self.row("Move.SkyAttack", documents=documents)["Effects"]
            del effects[0]
            for index, effect in enumerate(effects):
                effect["Order"] = index

        def detect_priority(documents):
            self.row("Move.Detect", documents=documents)["Priority"] = 3

        def text(documents):
            self.row("Move.Bounce", "move_presentations", documents)["DisplayName"] = "Fly"

        for mutate in (recoil, no_charge, detect_priority):
            self.assertIn(("moves", "source.mismatch"), self.codes(mutate), mutate.__name__)
        self.assertIn(("move_presentations", "text.mismatch"), self.codes(text))


if __name__ == "__main__":
    unittest.main()
