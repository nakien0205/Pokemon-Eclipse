"""Batch 16 exact rows whose effects land on the target through existing descriptors, and their pins."""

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
from source_history import before_row  # noqa: E402


class DexPart2TargetEffectsTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial")
        if diagnostics:
            raise AssertionError(diagnostics)
        cls.provenance = json.loads((BATTLE_SOURCE / "dex_051_150_part2_batch16_provenance.json")
                                    .read_text(encoding="utf-8"))

    def codes(self, mutate):
        documents = copy.deepcopy(self.documents)
        mutate(documents)
        # Mutated documents no longer match the pinned bytes, so hash pins are skipped.
        result = validation.validate_documents(
            documents, dict(self.raw), validation.DEX_PART2_TARGET_EFFECTS_IMPORT_FAMILIES,
            accepted_hashes={})
        return {(item.family, item.code) for item in result.diagnostics}

    def row(self, move_id, family="moves", documents=None):
        documents = self.documents if documents is None else documents
        return next(row for row in documents[family] if row["Name"] == move_id)

    def effect_facts(self, move_id):
        return [(effect["Kind"], effect["Target"], effect["ConditionId"], effect["Stat"],
                 effect["ChanceNumerator"], effect["ChanceDenominator"],
                 effect["MagnitudeNumerator"], effect["MagnitudeDenominator"])
                for effect in self.row(move_id)["Effects"]]

    def test_exact_rows_text_and_retained_baseline(self):
        result = validation.validate_documents(
            self.documents, self.raw, validation.DEX_PART2_TARGET_EFFECTS_IMPORT_FAMILIES)
        self.assertTrue(result.is_valid, result.diagnostics)
        self.assertEqual(tuple(self.provenance["import_families"]), result.import_families)
        self.assertEqual((314, 312), (result.counts["moves"], result.counts["move_presentations"]))
        entries = self.provenance["moves"]
        ids = [entry["move_id"] for entry in entries]
        self.assertEqual(8, len(ids))
        self.assertEqual(ids, list(validation.DEX_PART2_TARGET_EFFECTS))
        self.assertEqual(ids, [row["Name"] for row in self.documents["moves"][305:313]])
        self.assertEqual(ids, [row["Name"] for row in self.documents["move_presentations"][303:311]])
        for entry in entries:
            self.assertEqual(entry["row"], self.row(entry["move_id"]))
            presentation = self.row(entry["move_id"], "move_presentations")
            self.assertEqual(entry["display_name"], presentation["DisplayName"])
            self.assertEqual(entry["description_sha256"], hashlib.sha256(
                presentation["ShortDescription"].encode("utf-8")).hexdigest())
        for family in ("moves", "move_presentations"):
            raw = self.raw[family]
            boundary = raw.index(b'  {\n    "Name": "Move.PetalBlizzard"')
            self.assertEqual(self.provenance["retained_baseline_sha256"][family],
                             hashlib.sha256(raw[:boundary - 2] + b"\n]\n").hexdigest().upper())
            # Batch 17 appends after this batch, so the result ends where Focus Energy begins.
            self.assertEqual(self.provenance["result_source_sha256"][family],
                             hashlib.sha256(before_row(raw, "Move.FocusEnergy")).hexdigest().upper())

    def test_trap_and_protection_breaking(self):
        mean_look, block = self.row("Move.MeanLook"), self.row("Move.Block")
        for field in ("Effects", "Flags", "bAlwaysHits", "Accuracy", "TargetClass", "BasePP"):
            self.assertEqual(mean_look[field], block[field], field)
        feint = self.row("Move.Feint")
        self.assertEqual(["BreaksProtection"], feint["Flags"])
        self.assertEqual((30, 100, 2), (feint["Power"], feint["Accuracy"], feint["Priority"]))
        self.assertEqual([("Damage", "ResolvedTarget", "None", "None", 1, 1, 0, 1)],
                         self.effect_facts("Move.Feint"))

    def test_heal_on_target(self):
        heal_pulse = self.row("Move.HealPulse")
        self.assertEqual(("SelectedOtherBattler", True, 0, ["BlockedByProtect"]),
                         (heal_pulse["TargetClass"], heal_pulse["bAlwaysHits"], heal_pulse["Accuracy"],
                          heal_pulse["Flags"]))
        recover = self.row("Move.Recover")["Effects"][0]
        heal = heal_pulse["Effects"][0]
        self.assertEqual("ResolvedTarget", heal["Target"])
        self.assertEqual({**recover, "Target": "ResolvedTarget"}, heal)

    def test_stat_raise_then_confusion(self):
        for move_id, stat, change, accuracy in (("Move.Swagger", "Attack", 2, 85),
                                                ("Move.Flatter", "SpecialAttack", 1, 100)):
            self.assertEqual([
                ("ModifyStatStage", "ResolvedTarget", "None", stat, 1, 1, change, 1),
                ("ApplyCondition", "ResolvedTarget", "Condition.Confusion", "None", 1, 1, 0, 1),
            ], self.effect_facts(move_id), move_id)
            self.assertEqual((accuracy, ["BlockedByProtect"]),
                             (self.row(move_id)["Accuracy"], self.row(move_id)["Flags"]), move_id)

    def test_forced_switch_after_hit_and_spread(self):
        roar_switch = self.row("Move.Roar")["Effects"][0]
        for move_id in ("Move.DragonTail", "Move.CircleThrow"):
            row = self.row(move_id)
            self.assertEqual((60, 90, -6, ["MakesContact", "BlockedByProtect"]),
                             (row["Power"], row["Accuracy"], row["Priority"], row["Flags"]), move_id)
            self.assertEqual("Damage", row["Effects"][0]["Kind"], move_id)
            self.assertEqual({**roar_switch, "Order": 1}, row["Effects"][1], move_id)
        petal, bulldoze = self.row("Move.PetalBlizzard"), self.row("Move.Bulldoze")
        self.assertEqual(bulldoze["TargetClass"], petal["TargetClass"])
        self.assertEqual(bulldoze["Effects"][:1], petal["Effects"])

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
                         (129, 150))

    def test_import_profile_selects_exactly_two_tables(self):
        self.assertEqual(("moves", "move_presentations"),
                         importer.DEX_PART2_TARGET_EFFECTS_IMPORT_FAMILIES)
        self.assertIn(importer.DEX_PART2_TARGET_EFFECTS_IMPORT_FAMILIES,
                      validation.APPROVED_IMPORT_PROFILES)

    def test_changed_facts_or_text_fail_the_batch_pin(self):
        def no_trap(documents):
            self.row("Move.Block", documents=documents)["Effects"][0]["ConditionId"] = "Condition.Confusion"

        def blocked_feint(documents):
            self.row("Move.Feint", documents=documents)["Flags"] = ["BlockedByProtect"]

        def self_heal(documents):
            self.row("Move.HealPulse", documents=documents)["Effects"][0]["Target"] = "User"

        def no_confusion(documents):
            self.row("Move.Swagger", documents=documents)["Effects"].pop()

        def no_switch(documents):
            self.row("Move.DragonTail", documents=documents)["Effects"].pop()

        def text(documents):
            self.row("Move.CircleThrow", "move_presentations", documents)["DisplayName"] = "Dragon Tail"

        for mutate in (no_trap, blocked_feint, self_heal, no_confusion, no_switch):
            self.assertIn(("moves", "source.mismatch"), self.codes(mutate), mutate.__name__)
        self.assertIn(("move_presentations", "text.mismatch"), self.codes(text))


if __name__ == "__main__":
    unittest.main()
