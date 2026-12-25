"""Batch 25: Teleport, Splash, the HP-based attacks, the moves that cost the user, Skull Bash, and item moves."""

from __future__ import annotations

import copy
import sys
import unittest
from pathlib import Path


BATTLE_SOURCE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BATTLE_SOURCE))
import battle_source_validation as validation  # noqa: E402


class DexPart2OneTurnMoveTests(unittest.TestCase):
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
            documents, dict(self.raw), validation.DEX_PART2_DAMAGE_IMPORT_FAMILIES)
        return {(item.field, item.code) for item in result.diagnostics}

    def test_batch_rows_have_the_gen7_values(self):
        contact, protect, faints = "MakesContact", "BlockedByProtect", "UserFaintsOnHit"
        expected = {
            "Teleport": ("Psychic", "Status", 0, 0, 20, "Self", []),
            "Splash": ("Normal", "Status", 0, 0, 40, "Self", []),
            "Endeavor": ("Normal", "Physical", 0, 100, 5, "SelectedOpponent", [contact, protect]),
            "Psywave": ("Psychic", "Special", 0, 100, 15, "SelectedOpponent", [protect]),
            "FinalGambit": ("Fighting", "Special", 0, 100, 5, "SelectedOpponent", [protect, faints]),
            "Memento": ("Dark", "Status", 0, 100, 10, "SelectedOpponent", [protect, faints]),
            "SkullBash": ("Normal", "Physical", 130, 100, 10, "SelectedOpponent", [contact, protect]),
            "PayDay": ("Normal", "Physical", 40, 100, 20, "SelectedOpponent", [protect]),
            "Covet": ("Normal", "Physical", 60, 100, 25, "SelectedOpponent", [contact, protect]),
            "Switcheroo": ("Dark", "Status", 0, 100, 10, "SelectedOpponent", [protect]),
        }
        for name, shape in expected.items():
            with self.subTest(move=name):
                move = self.moves["Move." + name]
                self.assertEqual(shape, (
                    move["Type"], move["Category"], move["Power"], move["Accuracy"], move["BasePP"],
                    move["TargetClass"], move["Flags"]))
                self.assertEqual(0, move["Priority"])
                self.assertEqual(shape[3] == 0, move["bAlwaysHits"])

    def test_effects_name_the_rule_each_move_uses(self):
        expected = {
            "Teleport": [("EndWildBattle", [])],
            "Splash": [("NoEffect", [])],
            "Endeavor": [("Damage", ["HPDifferenceDamage"])],
            "Psywave": [("Damage", ["RandomUserLevelDamage"])],
            "FinalGambit": [("Damage", ["UserCurrentHPDamage"])],
            "SkullBash": [("Charge", []), ("ModifyStatStage", ["OnChargeTurn"]), ("Damage", [])],
        }
        for name, shape in expected.items():
            with self.subTest(move=name):
                self.assertEqual(
                    shape, [(e["Kind"], e["Flags"]) for e in self.moves["Move." + name]["Effects"]])

    def test_item_moves_share_the_effects_of_thief_and_trick(self):
        for name, model in (("Covet", "Thief"), ("Switcheroo", "Trick")):
            with self.subTest(move=name):
                self.assertEqual(self.moves["Move." + model]["Effects"], self.moves["Move." + name]["Effects"])

    def test_new_shapes_reject_moves_that_cannot_use_them(self):
        def set_effect(index, **values):
            return lambda move: move["Effects"][index].update(values)

        def add_flag(flag):
            return lambda move: move["Flags"].append(flag)

        def swap_charge(move):
            first, second = move["Effects"][0], move["Effects"][1]
            first["Order"], second["Order"] = 1, 0
            move["Effects"][:2] = [second, first]

        incompatible = "effect.incompatible"
        cases = (
            ("Endeavor", set_effect(0, MagnitudeNumerator=1), "Effects.DirectDamage"),
            ("Psywave", set_effect(0, Flags=["RandomUserLevelDamage", "UserLevelDamage"]), "Effects.DirectDamage"),
            ("FinalGambit", add_flag("UserFaintsOnUse"), "Flags"),
            ("Memento", lambda move: move.update(TargetClass="FixedOpponentSpreadSet"), "Flags"),
            ("SkullBash", swap_charge, "Effects.OnChargeTurn"),
            ("SkullBash", set_effect(1, ChanceNumerator=50, ChanceDenominator=100), "Effects.OnChargeTurn"),
            ("SkullBash", add_flag("SkipsChargeInSun"), "Effects.OnChargeTurn"),
            ("Splash", lambda move: move.update(TargetClass="SelectedOpponent"), "Effects.AddedEffect"),
            ("Teleport", lambda move: move["Effects"].append(
                dict(self.moves["Move.Splash"]["Effects"][0], Order=1)), "Effects.AddedEffect"),
        )
        for index, (name, mutate, field) in enumerate(cases):
            with self.subTest(case=index, move=name):
                self.assertIn((field, incompatible), self.codes(name, mutate))


if __name__ == "__main__":
    unittest.main()
