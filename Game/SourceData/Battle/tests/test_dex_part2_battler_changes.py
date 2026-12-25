"""Batch 23b moves that change a battler: rows and the authoring rules for their effect kinds."""

from __future__ import annotations

import copy
import sys
import unittest
from pathlib import Path


BATTLE_SOURCE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BATTLE_SOURCE))
import battle_source_validation as validation  # noqa: E402


class DexPart2BattlerChangeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial")
        if diagnostics:
            raise AssertionError(diagnostics)
        cls.moves = {row["Name"]: row for row in cls.documents["moves"]}

    def codes(self, move_name, mutate):
        documents = copy.deepcopy(self.documents)
        mutate(next(row for row in documents["moves"] if row["Name"] == "Move." + move_name))
        result = validation.validate_documents(
            documents, dict(self.raw), validation.DEX_PART2_FOCUS_ENERGY_IMPORT_FAMILIES)
        return {(item.family, item.code) for item in result.diagnostics}

    def test_batch_rows_have_the_gen7_values(self):
        expected = {
            "ClearSmog": ("Poison", "Special", 50, True, 15, ["BlockedByProtect"],
                          "ResetStatStages", "ResolvedTarget"),
            "SmackDown": ("Rock", "Physical", 50, False, 15,
                          ["BlockedByProtect", "ReachesAirborneSemiInvulnerableTarget"],
                          "GroundTarget", "ResolvedTarget"),
            "BurnUp": ("Fire", "Special", 130, False, 5, ["BlockedByProtect", "ThawsUser"],
                       "UserLosesMoveType", "User"),
        }
        for name, shape in expected.items():
            with self.subTest(move=name):
                move = self.moves["Move." + name]
                damage, change = move["Effects"]
                self.assertEqual("Damage", damage["Kind"])
                self.assertEqual(shape, (
                    move["Type"], move["Category"], move["Power"], move["bAlwaysHits"], move["BasePP"],
                    move["Flags"], change["Kind"], change["Target"]))

    def test_marker_conditions_exist(self):
        kinds = {row["Name"]: row["Kind"] for row in self.documents["conditions"]}
        self.assertEqual("Volatile", kinds["Condition.BurnedUp"])
        self.assertEqual("Volatile", kinds["Condition.SmackDown"])

    def test_current_rows_are_valid(self):
        self.assertEqual(set(), self.codes("ClearSmog", lambda move: None))

    def test_bad_shapes_are_rejected(self):
        incompatible = ("moves", "effect.incompatible")
        bad = {
            "a reset of the field by a damaging move": (
                "ClearSmog", lambda m: m["Effects"][1].update(Target="Field")),
            "a reset of one battler by a status move": (
                "Haze", lambda m: (m.update(TargetClass="SelectedOpponent"),
                                   m["Effects"][0].update(Target="ResolvedTarget"))),
            "a chance to reset": (
                "ClearSmog", lambda m: m["Effects"][1].update(ChanceNumerator=30, ChanceDenominator=100)),
            "grounding the user": (
                "SmackDown", lambda m: m["Effects"][1].update(Target="User")),
            "a chance to ground": (
                "SmackDown", lambda m: m["Effects"][1].update(ChanceNumerator=30, ChanceDenominator=100)),
            "a type loss of the target": (
                "BurnUp", lambda m: m["Effects"][1].update(Target="ResolvedTarget")),
            "a loss of a type other than Fire": (
                "BurnUp", lambda m: m.update(Type="Ice")),
        }
        for label, (name, mutate) in bad.items():
            with self.subTest(case=label):
                self.assertIn(incompatible, self.codes(name, mutate))


if __name__ == "__main__":
    unittest.main()
