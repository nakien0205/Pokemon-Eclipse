"""Batch 14 move shapes built from existing descriptors."""

from __future__ import annotations

import copy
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

    def codes(self, mutate):
        documents = copy.deepcopy(self.documents)
        mutate(documents)
        result = validation.validate_documents(
            documents, dict(self.raw), validation.DEX_PART2_DESCRIPTOR_REUSE_IMPORT_FAMILIES)
        return {(item.family, item.code) for item in result.diagnostics}

    def row(self, move_id, family="moves", documents=None):
        documents = self.documents if documents is None else documents
        return next(row for row in documents[family] if row["Name"] == move_id)

    def kinds(self, move_id):
        return [(effect["Kind"], effect["Target"], effect["ConditionId"])
                for effect in self.row(move_id)["Effects"]]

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

    def test_import_profile_selects_exactly_two_tables(self):
        self.assertEqual(("moves", "move_presentations"),
                         importer.DEX_PART2_DESCRIPTOR_REUSE_IMPORT_FAMILIES)
        self.assertIn(importer.DEX_PART2_DESCRIPTOR_REUSE_IMPORT_FAMILIES,
                      validation.APPROVED_IMPORT_PROFILES)


if __name__ == "__main__":
    unittest.main()
