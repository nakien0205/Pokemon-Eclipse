"""Batch 16 shapes whose effects land on the target through existing descriptors."""

from __future__ import annotations

import copy
import sys
import unittest
from pathlib import Path


BATTLE_SOURCE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BATTLE_SOURCE))
import battle_source_validation as validation  # noqa: E402
import import_initial_battle_data as importer  # noqa: E402


class DexPart2TargetEffectsTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial")
        if diagnostics:
            raise AssertionError(diagnostics)

    def codes(self, mutate):
        documents = copy.deepcopy(self.documents)
        mutate(documents)
        result = validation.validate_documents(
            documents, dict(self.raw), validation.DEX_PART2_TARGET_EFFECTS_IMPORT_FAMILIES)
        return {(item.family, item.code) for item in result.diagnostics}

    def row(self, move_id, family="moves", documents=None):
        documents = self.documents if documents is None else documents
        return next(row for row in documents[family] if row["Name"] == move_id)

    def effect_facts(self, move_id):
        return [(effect["Kind"], effect["Target"], effect["ConditionId"], effect["Stat"],
                 effect["ChanceNumerator"], effect["ChanceDenominator"],
                 effect["MagnitudeNumerator"], effect["MagnitudeDenominator"])
                for effect in self.row(move_id)["Effects"]]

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

    def test_import_profile_selects_exactly_two_tables(self):
        self.assertEqual(("moves", "move_presentations"),
                         importer.DEX_PART2_TARGET_EFFECTS_IMPORT_FAMILIES)
        self.assertIn(importer.DEX_PART2_TARGET_EFFECTS_IMPORT_FAMILIES,
                      validation.APPROVED_IMPORT_PROFILES)


if __name__ == "__main__":
    unittest.main()
