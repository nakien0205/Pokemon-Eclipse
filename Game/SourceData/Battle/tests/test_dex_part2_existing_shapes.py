"""Batch 15 exact rows built from existing move shapes, and their pins."""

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


class DexPart2ExistingShapesTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial")
        if diagnostics:
            raise AssertionError(diagnostics)
        cls.provenance = json.loads((BATTLE_SOURCE / "dex_051_150_part2_batch15_provenance.json")
                                    .read_text(encoding="utf-8"))

    def codes(self, mutate):
        documents = copy.deepcopy(self.documents)
        mutate(documents)
        # Mutated documents no longer match the pinned bytes, so hash pins are skipped.
        result = validation.validate_documents(
            documents, dict(self.raw), validation.DEX_PART2_EXISTING_SHAPES_IMPORT_FAMILIES,
            accepted_hashes={})
        return {(item.family, item.code) for item in result.diagnostics}

    def row(self, move_id, family="moves", documents=None):
        documents = self.documents if documents is None else documents
        return next(row for row in documents[family] if row["Name"] == move_id)

    def effect_facts(self, move_id):
        return [(effect["Kind"], effect["Target"], effect["ConditionId"], effect["Stat"],
                 effect["ChanceNumerator"], effect["ChanceDenominator"], effect["MagnitudeNumerator"])
                for effect in self.row(move_id)["Effects"]]

    def test_exact_rows_text_and_retained_baseline(self):
        result = validation.validate_documents(
            self.documents, self.raw, validation.DEX_PART2_EXISTING_SHAPES_IMPORT_FAMILIES)
        self.assertTrue(result.is_valid, result.diagnostics)
        self.assertEqual(tuple(self.provenance["import_families"]), result.import_families)
        self.assertEqual((314, 312), (result.counts["moves"], result.counts["move_presentations"]))
        entries = self.provenance["moves"]
        ids = [entry["move_id"] for entry in entries]
        self.assertEqual(26, len(ids))
        self.assertEqual(ids, list(validation.DEX_PART2_EXISTING_SHAPES))
        self.assertEqual(ids, [row["Name"] for row in self.documents["moves"][279:305]])
        self.assertEqual(ids, [row["Name"] for row in self.documents["move_presentations"][277:303]])
        for entry in entries:
            self.assertEqual(entry["row"], self.row(entry["move_id"]))
            presentation = self.row(entry["move_id"], "move_presentations")
            self.assertEqual(entry["display_name"], presentation["DisplayName"])
            self.assertEqual(entry["description_sha256"], hashlib.sha256(
                presentation["ShortDescription"].encode("utf-8")).hexdigest())
        for family in ("moves", "move_presentations"):
            raw = self.raw[family]
            boundary = raw.index(b'  {\n    "Name": "Move.FireFang"')
            self.assertEqual(self.provenance["retained_baseline_sha256"][family],
                             hashlib.sha256(raw[:boundary - 2] + b"\n]\n").hexdigest().upper())
            # Later batches append rows; Batch 15's result ends where Batch 16 begins.
            next_batch = raw.index(b'  {\n    "Name": "Move.PetalBlizzard"')
            self.assertEqual(self.provenance["result_source_sha256"][family], hashlib.sha256(
                raw[:next_batch - 2] + b"\n]\n").hexdigest().upper())

    def test_fang_moves_roll_status_and_flinch_separately(self):
        for move_id, condition in (("Move.FireFang", "Condition.Burn"),
                                   ("Move.IceFang", "Condition.Freeze"),
                                   ("Move.ThunderFang", "Condition.Paralysis")):
            self.assertEqual([
                ("Damage", "ResolvedTarget", "None", "None", 1, 1, 0),
                ("ApplyCondition", "ResolvedTarget", condition, "None", 10, 100, 0),
                ("ApplyCondition", "ResolvedTarget", "Condition.Flinch", "None", 10, 100, 0),
            ], self.effect_facts(move_id), move_id)
            self.assertEqual((65, 95), (self.row(move_id)["Power"], self.row(move_id)["Accuracy"]))

    def test_secondaries_and_certain_self_drops(self):
        self.assertIn("ThawsUser", self.row("Move.FlameWheel")["Flags"])
        self.assertEqual(("Condition.Paralysis", 100), (
            self.row("Move.Nuzzle")["Effects"][1]["ConditionId"],
            self.row("Move.Nuzzle")["Effects"][1]["ChanceNumerator"]))
        self.assertEqual(self.row("Move.MudShot")["Effects"][1], self.row("Move.LowSweep")["Effects"][1])
        self.assertEqual(("ModifyStatStage", "ResolvedTarget", "None", "SpecialAttack", 30, 100, -1),
                         self.effect_facts("Move.Moonblast")[1])
        expected = {"Move.Superpower": [("Attack", -1), ("Defense", -1)],
                    "Move.HammerArm": [("Speed", -1)],
                    "Move.LeafStorm": [("SpecialAttack", -2)]}
        for move_id, drops in expected.items():
            facts = self.effect_facts(move_id)[1:]
            self.assertEqual([("ModifyStatStage", "User", "None", stat, 1, 1, change)
                              for stat, change in drops], facts, move_id)

    def test_spread_reach_recharge_trap_and_switch(self):
        for move_id in ("Move.HyperVoice", "Move.PowderSnow", "Move.StringShot"):
            self.assertEqual("FixedOpponentSpreadSet", self.row(move_id)["TargetClass"], move_id)
            self.assertEqual({"AllResolvedTargets"},
                             {effect["Target"] for effect in self.row(move_id)["Effects"]}, move_id)
        self.assertIn("BypassesSubstitute", self.row("Move.HyperVoice")["Flags"])
        twister = self.row("Move.Twister")["Flags"]
        self.assertEqual(twister[1:], self.row("Move.Gust")["Flags"][1:])
        self.assertEqual(["MakesContact", "BlockedByProtect", "ReachesAirborneSemiInvulnerableTarget"],
                         self.row("Move.SkyUppercut")["Flags"])
        self.assertEqual(self.row("Move.Thunder")["Flags"], self.row("Move.Hurricane")["Flags"])
        self.assertEqual(70, self.row("Move.Hurricane")["Accuracy"])
        self.assertEqual(self.row("Move.HyperBeam")["Effects"], self.row("Move.GigaImpact")["Effects"])
        self.assertEqual(self.row("Move.Wrap")["Effects"][1], self.row("Move.Whirlpool")["Effects"][1])
        roar, whirlwind = self.row("Move.Roar"), self.row("Move.Whirlwind")
        for field in ("Effects", "Flags", "Priority", "bAlwaysHits", "TargetClass"):
            self.assertEqual(roar[field], whirlwind[field], field)

    def test_status_stat_moves(self):
        play_nice = self.row("Move.PlayNice")
        self.assertEqual((True, 0), (play_nice["bAlwaysHits"], play_nice["Accuracy"]))
        self.assertNotIn("BlockedByProtect", play_nice["Flags"])
        expected = {"Move.EerieImpulse": ("ResolvedTarget", [("SpecialAttack", -2)]),
                    "Move.PlayNice": ("ResolvedTarget", [("Attack", -1)]),
                    "Move.Tickle": ("ResolvedTarget", [("Attack", -1), ("Defense", -1)]),
                    "Move.StringShot": ("AllResolvedTargets", [("Speed", -2)]),
                    "Move.HoneClaws": ("User", [("Attack", 1), ("Accuracy", 1)]),
                    "Move.QuiverDance": ("User", [("SpecialAttack", 1), ("SpecialDefense", 1), ("Speed", 1)]),
                    "Move.WorkUp": ("User", [("Attack", 1), ("SpecialAttack", 1)]),
                    "Move.ShellSmash": ("User", [("Defense", -1), ("SpecialDefense", -1), ("Attack", 2),
                                                 ("SpecialAttack", 2), ("Speed", 2)])}
        for move_id, (target, changes) in expected.items():
            self.assertEqual([("ModifyStatStage", target, "None", stat, 1, 1, change)
                              for stat, change in changes], self.effect_facts(move_id), move_id)

    def test_learnset_gap_after_batch(self):
        dex_ids = set(json.loads((BATTLE_SOURCE / "dex_051_150_provenance.json")
                                 .read_text(encoding="utf-8"))["national_dex_species_ids"])
        defined = {row["Name"] for row in self.documents["moves"]}

        def referenced(rows):
            return {entry["MoveId"] for row in rows
                    for family in ("LevelUpMoves", "EvolutionMoves") for entry in row[family]}

        learnsets = self.documents["move_learnsets"]
        in_range = referenced(row for row in learnsets if row["SpeciesFormId"] in dex_ids)
        # Live gap after Batch 16; the provenance keeps the gap Batch 15 left.
        self.assertEqual((128, 149), (len(in_range - defined), len(referenced(learnsets) - defined)))
        expected = self.provenance["expected_counts"]
        self.assertEqual((expected["range_undefined_move_ids"], expected["all_undefined_move_ids"]),
                         (135, 158))

    def test_import_profile_selects_exactly_two_tables(self):
        self.assertEqual(("moves", "move_presentations"),
                         importer.DEX_PART2_EXISTING_SHAPES_IMPORT_FAMILIES)
        self.assertIn(importer.DEX_PART2_EXISTING_SHAPES_IMPORT_FAMILIES,
                      validation.APPROVED_IMPORT_PROFILES)

    def test_changed_facts_or_text_fail_the_batch_pin(self):
        def flinch_chance(documents):
            self.row("Move.FireFang", documents=documents)["Effects"][2]["ChanceNumerator"] = 30

        def secondary_drop(documents):
            self.row("Move.Superpower", documents=documents)["Effects"][1]["ChanceDenominator"] = 100

        def no_reach(documents):
            self.row("Move.SkyUppercut", documents=documents)["Flags"].pop()

        def no_recharge(documents):
            self.row("Move.GigaImpact", documents=documents)["Effects"].pop()

        def text(documents):
            self.row("Move.Whirlwind", "move_presentations", documents)["DisplayName"] = "Roar"

        for mutate in (flinch_chance, secondary_drop, no_reach, no_recharge):
            self.assertIn(("moves", "source.mismatch"), self.codes(mutate), mutate.__name__)
        self.assertIn(("move_presentations", "text.mismatch"), self.codes(text))


if __name__ == "__main__":
    unittest.main()
