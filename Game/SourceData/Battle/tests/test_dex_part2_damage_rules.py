"""Batch 23a damage rules: rows and the authoring rules for their flags and effect kinds."""

from __future__ import annotations

import copy
import sys
import unittest
from pathlib import Path


BATTLE_SOURCE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BATTLE_SOURCE))
import battle_source_validation as validation  # noqa: E402


class DexPart2DamageRuleTests(unittest.TestCase):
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
        return {(item.family, item.code) for item in result.diagnostics}

    def test_batch_rows_have_the_gen7_values(self):
        expected = {
            "ChipAway": ("Normal", "Physical", 70, 100, 20, ["IgnoresTargetStages"]),
            "Magnitude": ("Ground", "Physical", 0, 100, 30, []),
            "FlameBurst": ("Fire", "Special", 70, 100, 15, []),
            "FalseSwipe": ("Normal", "Physical", 40, 100, 40, ["LeavesTargetAtOneHP"]),
            "TriAttack": ("Normal", "Special", 80, 100, 10, []),
            "Psyshock": ("Psychic", "Special", 80, 100, 10, ["UsesTargetDefense"]),
            "Psystrike": ("Psychic", "Special", 100, 100, 10, ["UsesTargetDefense"]),
            "DreamEater": ("Psychic", "Special", 100, 100, 15, ["RequiresSleepingTarget"]),
            "SheerCold": ("Ice", "Special", 0, 30, 5, ["OneHitKnockOut", "OneHitKnockOutFavorsOwnType"]),
            "FreezeDry": ("Ice", "Special", 70, 100, 20, ["SuperEffectiveAgainstWater"]),
            "Twineedle": ("Bug", "Physical", 25, 100, 20, []),
            "FellStinger": ("Bug", "Physical", 50, 100, 25, []),
        }
        for name, shape in expected.items():
            with self.subTest(move=name):
                move = self.moves["Move." + name]
                damage = next(effect for effect in move["Effects"] if effect["Kind"] == "Damage")
                self.assertEqual(shape, (
                    move["Type"], move["Category"], move["Power"], move["Accuracy"], move["BasePP"],
                    damage["Flags"]))

    def test_added_effects(self):
        def effect(name, kind):
            return next(e for e in self.moves["Move." + name]["Effects"] if e["Kind"] == kind)

        splash = effect("FlameBurst", "SplashTargetAllies")
        self.assertEqual((1, 16), (splash["MagnitudeNumerator"], splash["MagnitudeDenominator"]))
        self.assertEqual(20, effect("TriAttack", "RandomMajorStatus")["ChanceNumerator"])
        self.assertEqual(["PerHit"], effect("Twineedle", "ApplyCondition")["Flags"])
        boost = effect("FellStinger", "ModifyStatStage")
        self.assertEqual(("User", "Attack", 3, ["OnlyIfTargetFainted"]),
                         (boost["Target"], boost["Stat"], boost["MagnitudeNumerator"], boost["Flags"]))
        self.assertEqual("RandomMagnitude", self.moves["Move.Magnitude"]["PowerRule"])
        self.assertEqual(self.moves["Move.Earthquake"]["Flags"], self.moves["Move.Magnitude"]["Flags"])

    def test_current_rows_are_valid(self):
        self.assertEqual(set(), self.codes("ChipAway", lambda move: None))

    def test_bad_shapes_are_rejected(self):
        incompatible = ("moves", "effect.incompatible")
        bad = {
            "a damage flag on another effect": (
                "FlameBurst", lambda m: m["Effects"][1]["Flags"].append("LeavesTargetAtOneHP")),
            "target Defense on a physical move": (
                "Tackle", lambda m: m["Effects"][0]["Flags"].append("UsesTargetDefense")),
            "own-type rule without a one-hit knockout": (
                "IceBeam", lambda m: m["Effects"][0]["Flags"].append("OneHitKnockOutFavorsOwnType")),
            "a formula flag on direct damage": (
                "SonicBoom", lambda m: m["Effects"][0]["Flags"].append("SuperEffectiveAgainstWater")),
            "a knockout reward on the target": (
                "FellStinger", lambda m: m["Effects"][1].update(Target="ResolvedTarget")),
            "a splash without a fraction": (
                "FlameBurst", lambda m: m["Effects"][1].update(MagnitudeNumerator=0)),
            "a certain random status": (
                "TriAttack", lambda m: m["Effects"][1].update(ChanceNumerator=1, ChanceDenominator=1)),
        }
        for label, (name, mutate) in bad.items():
            with self.subTest(case=label):
                self.assertIn(incompatible, self.codes(name, mutate))
        self.assertIn(("moves", "range.invalid"),
                      self.codes("Magnitude", lambda m: m.update(Power=70)))


if __name__ == "__main__":
    unittest.main()
