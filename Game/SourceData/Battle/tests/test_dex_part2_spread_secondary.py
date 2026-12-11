"""Batch 13 spread-secondary shapes and the airborne-doubling rule."""

from __future__ import annotations

import copy
import sys
import unittest
from pathlib import Path


BATTLE_SOURCE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BATTLE_SOURCE))
import battle_source_validation as validation  # noqa: E402
import import_initial_battle_data as importer  # noqa: E402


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

    def codes(self, mutate):
        documents = copy.deepcopy(self.documents)
        mutate(documents)
        result = validation.validate_documents(
            documents, dict(self.raw), validation.DEX_PART2_SPREAD_SECONDARY_IMPORT_FAMILIES)
        return {(item.family, item.code) for item in result.diagnostics}

    @staticmethod
    def row(documents, family, move_id):
        return next(row for row in documents[family] if row["Name"] == move_id)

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


if __name__ == "__main__":
    unittest.main()
