"""Batch 15 move shapes built from existing move shapes."""

from __future__ import annotations

import copy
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

    def codes(self, mutate):
        documents = copy.deepcopy(self.documents)
        mutate(documents)
        result = validation.validate_documents(
            documents, dict(self.raw), validation.DEX_PART2_EXISTING_SHAPES_IMPORT_FAMILIES)
        return {(item.family, item.code) for item in result.diagnostics}

    def row(self, move_id, family="moves", documents=None):
        documents = self.documents if documents is None else documents
        return next(row for row in documents[family] if row["Name"] == move_id)

    def effect_facts(self, move_id):
        return [(effect["Kind"], effect["Target"], effect["ConditionId"], effect["Stat"],
                 effect["ChanceNumerator"], effect["ChanceDenominator"], effect["MagnitudeNumerator"])
                for effect in self.row(move_id)["Effects"]]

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
        self.assertEqual(["MakesContact", "BlockedByProtect", "ReachesAirborneSemiInvulnerableTarget", "Punch"],
                         self.row("Move.SkyUppercut")["Flags"])
        self.assertEqual(self.row("Move.Thunder")["Flags"], self.row("Move.Hurricane")["Flags"])
        self.assertEqual(70, self.row("Move.Hurricane")["Accuracy"])
        self.assertEqual(self.row("Move.HyperBeam")["Effects"], self.row("Move.GigaImpact")["Effects"])
        self.assertEqual(self.row("Move.Wrap")["Effects"][1], self.row("Move.Whirlpool")["Effects"][1])
        roar, whirlwind = self.row("Move.Roar"), self.row("Move.Whirlwind")
        self.assertEqual(roar["Flags"], whirlwind["Flags"] + ["Sound"])
        for field in ("Effects", "Priority", "bAlwaysHits", "TargetClass"):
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

    def test_import_profile_selects_exactly_two_tables(self):
        self.assertEqual(("moves", "move_presentations"),
                         importer.DEX_PART2_EXISTING_SHAPES_IMPORT_FAMILIES)
        self.assertIn(importer.DEX_PART2_EXISTING_SHAPES_IMPORT_FAMILIES,
                      validation.APPROVED_IMPORT_PROFILES)


if __name__ == "__main__":
    unittest.main()
