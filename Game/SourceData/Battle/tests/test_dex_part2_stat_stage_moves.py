"""Batch 26: stat-stage transfers, Belly Drum, Acupressure, Rototiller, Venom Drench, and Stockpile."""

from __future__ import annotations

import copy
import sys
import unittest
from pathlib import Path


BATTLE_SOURCE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BATTLE_SOURCE))
import battle_source_validation as validation  # noqa: E402


class DexPart2StatStageMoveTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial")
        if diagnostics:
            raise AssertionError(diagnostics)
        cls.moves = {row["Name"]: row for row in cls.documents["moves"]}
        cls.conditions = {row["Name"]: row for row in cls.documents["conditions"]}

    def codes(self, move_name, mutate, *, drop_stockpile=False):
        documents = copy.deepcopy(self.documents)
        if drop_stockpile:
            documents["conditions"] = [
                row for row in documents["conditions"] if row["Name"] != "Condition.Stockpile"
            ]
        mutate(next(row for row in documents["moves"] if row["Name"] == "Move." + move_name))
        result = validation.validate_documents(
            documents, dict(self.raw), validation.DEX_PART2_FOCUS_ENERGY_IMPORT_FAMILIES)
        return {(item.field, item.code) for item in result.diagnostics}

    def test_condition_stockpile_exists_as_volatile(self):
        self.assertEqual("Volatile", self.conditions["Condition.Stockpile"]["Kind"])

    def test_batch_rows_have_the_gen7_values(self):
        protect, bypass_protect, bypass_sub = (
            "BlockedByProtect", "BypassesProtect", "BypassesSubstitute"
        )
        expected = {
            "PsychUp": ("Normal", "Status", 0, 0, 10, "SelectedOtherBattler", [bypass_protect, bypass_sub]),
            "BellyDrum": ("Normal", "Status", 0, 0, 10, "Self", []),
            "Acupressure": ("Normal", "Status", 0, 0, 30, "Self", []),
            "Rototiller": ("Ground", "Status", 0, 0, 10, "Field", []),
            "PowerSwap": ("Psychic", "Status", 0, 0, 10, "SelectedOtherBattler", [protect, bypass_sub]),
            "GuardSwap": ("Psychic", "Status", 0, 0, 10, "SelectedOtherBattler", [protect, bypass_sub]),
            "VenomDrench": ("Poison", "Status", 0, 100, 20, "FixedOpponentSpreadSet", [protect]),
            "Stockpile": ("Normal", "Status", 0, 0, 20, "Self", []),
            "SpitUp": ("Normal", "Special", 0, 100, 10, "SelectedOpponent", [protect]),
            "Swallow": ("Normal", "Status", 0, 0, 10, "Self", []),
        }
        for name, shape in expected.items():
            with self.subTest(move=name):
                move = self.moves["Move." + name]
                self.assertEqual(shape, (
                    move["Type"], move["Category"], move["Power"], move["Accuracy"], move["BasePP"],
                    move["TargetClass"], move["Flags"]))
                self.assertEqual(0, move["Priority"])
                self.assertEqual(shape[3] == 0, move["bAlwaysHits"])

    def test_effects_and_rules_match_batch_contract(self):
        spit_up = self.moves["Move.SpitUp"]
        self.assertEqual("StockpileLayers", spit_up["PowerRule"])
        self.assertEqual("HasStockpile", spit_up["UseRule"])
        self.assertEqual(
            [("ModifyStatStage", "AllResolvedTargets", stat, -1, ["RequiresPoisonedTarget"])
             for stat in ("Attack", "SpecialAttack", "Speed")],
            [(e["Kind"], e["Target"], e["Stat"], e["MagnitudeNumerator"], e["Flags"])
             for e in self.moves["Move.VenomDrench"]["Effects"]],
        )
        expected = {
            "PsychUp": [("CopyStatStages", "ResolvedTarget", "None", 0, 1)],
            "BellyDrum": [("SetStatStageWithHPCost", "User", "Attack", 1, 2)],
            "Acupressure": [("ModifyRandomStatStage", "User", "None", 2, 1)],
            "Rototiller": [("BoostGroundedGrassTypes", "Field", "None", 1, 1)],
            "PowerSwap": [("SwapOffensiveStatStages", "ResolvedTarget", "None", 0, 1)],
            "GuardSwap": [("SwapDefensiveStatStages", "ResolvedTarget", "None", 0, 1)],
            "Stockpile": [("Stockpile", "User", "None", 0, 1)],
            "SpitUp": [("Damage", "ResolvedTarget", "None", 0, 1)],
            "Swallow": [("StockpileHeal", "User", "None", 0, 1)],
        }
        for name, shape in expected.items():
            with self.subTest(move=name):
                self.assertEqual(
                    shape,
                    [(e["Kind"], e["Target"], e["Stat"], e["MagnitudeNumerator"], e["MagnitudeDenominator"])
                     for e in self.moves["Move." + name]["Effects"]],
                )

    def test_new_shapes_reject_invalid_authoring(self):
        def set_effect(index, **values):
            return lambda move: move["Effects"][index].update(values)

        incompatible = "effect.incompatible"
        cases = (
            ("PsychUp", lambda move: move.update(TargetClass="Self"), "Effects.StatStageMove"),
            ("BellyDrum", set_effect(0, MagnitudeNumerator=2, MagnitudeDenominator=2), "Effects.StatStageMove"),
            ("BellyDrum", set_effect(0, Stat="None"), "Effects.StatStageMove"),
            ("Acupressure", set_effect(0, Stat="Attack"), "Effects[0].Stat"),
            ("Acupressure", set_effect(0, MagnitudeNumerator=0), "Effects.StatStageMove"),
            ("Rototiller", lambda move: move.update(TargetClass="Self"), "Effects.StatStageMove"),
            ("VenomDrench", set_effect(0, Flags=["RequiresPoisonedTarget", "BypassesSubstitute"]), "Effects.StatStageMove"),
            ("SpitUp", lambda move: move.pop("UseRule"), "Effects.StatStageMove"),
            ("SpitUp", lambda move: move.update(Power=100), "Power"),
            ("SpitUp", lambda move: move.update(TargetClass="FixedOpponentSpreadSet"), "PowerRule"),
        )
        for index, (name, mutate, field) in enumerate(cases):
            with self.subTest(case=index, move=name):
                codes = self.codes(name, mutate)
                self.assertTrue(any(f == field for f, _ in codes), codes)
        self.assertIn(("PowerRule", incompatible), self.codes("SpitUp", lambda _: None, drop_stockpile=True))
        self.assertIn(("UseRule", incompatible), self.codes("SpitUp", lambda _: None, drop_stockpile=True))
        self.assertIn(("Effects.StatStageMove", incompatible), self.codes("Stockpile", lambda _: None, drop_stockpile=True))
        self.assertIn(("Effects.StatStageMove", incompatible), self.codes("Swallow", lambda _: None, drop_stockpile=True))


if __name__ == "__main__":
    unittest.main()
