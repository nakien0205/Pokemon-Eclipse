"""Gen VII validation tests for Move Batch 30 (type- and Ability-changing moves)."""

from __future__ import annotations

import copy
import sys
import unittest
from pathlib import Path


BATTLE_SOURCE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BATTLE_SOURCE))
import battle_source_validation as validation  # noqa: E402


EXPECTED_MOVES = (
    "Move.Soak",
    "Move.ReflectType",
    "Move.Synchronoise",
    "Move.Conversion",
    "Move.Conversion2",
    "Move.Camouflage",
    "Move.WorrySeed",
    "Move.GastroAcid",
    "Move.RolePlay",
)


class DexPart2TypesAndAbilitiesTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial")
        if diagnostics:
            raise AssertionError(diagnostics)
        cls.moves = {row["Name"]: row for row in cls.documents["moves"]}
        cls.presentations = {row["Name"]: row for row in cls.documents["move_presentations"]}

    def validate_mutated(self, mutator):
        documents = copy.deepcopy(self.documents)
        mutator(documents)
        result = validation.validate_documents(
            documents, dict(self.raw), validation.DEX_PART2_DAMAGE_IMPORT_FAMILIES)
        return {(item.family, item.code) for item in result.diagnostics}

    def test_source_bundle_contains_batch30_rows(self) -> None:
        for name in EXPECTED_MOVES:
            self.assertIn(name, self.moves)
            self.assertIn(name, self.presentations)

    def test_move_shapes_match_gen_vii_facts(self) -> None:
        self.assertEqual(self.moves["Move.Soak"]["Type"], "Water")
        self.assertEqual(self.moves["Move.Soak"]["Effects"][0]["Kind"], "ChangeTargetType")
        self.assertEqual(self.moves["Move.ReflectType"]["Effects"][0]["Kind"], "CopyTargetTypes")
        self.assertEqual(self.moves["Move.Conversion"]["TargetClass"], "Self")
        self.assertEqual(self.moves["Move.Conversion"]["Effects"][0]["Kind"], "ChangeUserTypeToFirstMove")
        self.assertEqual(self.moves["Move.Conversion2"]["Effects"][0]["Kind"], "ChangeUserTypeToResistLastMove")
        self.assertEqual(self.moves["Move.Camouflage"]["TargetClass"], "Self")
        self.assertEqual(self.moves["Move.Camouflage"]["Effects"][0]["Kind"], "ChangeUserTypeByTerrain")
        self.assertEqual(self.moves["Move.WorrySeed"]["Effects"][0]["Kind"], "SetTargetAbilityToInsomnia")
        self.assertEqual(self.moves["Move.GastroAcid"]["Effects"][0]["Kind"], "SuppressTargetAbility")
        self.assertEqual(self.moves["Move.RolePlay"]["Effects"][0]["Kind"], "CopyTargetAbility")
        sync = self.moves["Move.Synchronoise"]
        self.assertEqual(sync["Power"], 120)
        self.assertEqual(sync["TargetClass"], "FixedSpreadSet")
        self.assertEqual(sync["Effects"][0]["Flags"], ["RequiresSharedTypeWithUser"])

    def test_rejects_invalid_batch30_effect_shapes(self) -> None:
        def bad_conversion_target(docs):
            for move in docs["moves"]:
                if move["Name"] == "Move.Conversion":
                    move["TargetClass"] = "SelectedOtherBattler"

        def bad_soak_flags(docs):
            for move in docs["moves"]:
                if move["Name"] == "Move.Soak":
                    move["Effects"][0]["Flags"] = ["MinimumOne"]

        def bad_worry_seed_condition(docs):
            for move in docs["moves"]:
                if move["Name"] == "Move.WorrySeed":
                    move["Effects"][0]["ConditionId"] = "Condition.Sleep"

        def bad_role_play_extra_effect(docs):
            for move in docs["moves"]:
                if move["Name"] == "Move.RolePlay":
                    extra = copy.deepcopy(move["Effects"][0])
                    extra["Order"] = 1
                    extra["Kind"] = "NoEffect"
                    extra["Target"] = "User"
                    move["Effects"].append(extra)

        def bad_synchronoise_flag_on_status(docs):
            for move in docs["moves"]:
                if move["Name"] == "Move.Taunt":
                    move["Effects"][0]["Flags"] = ["RequiresSharedTypeWithUser"]

        for mutator in (
            bad_conversion_target,
            bad_soak_flags,
            bad_worry_seed_condition,
            bad_role_play_extra_effect,
            bad_synchronoise_flag_on_status,
        ):
            with self.subTest(mutator=mutator.__name__):
                codes = self.validate_mutated(mutator)
                self.assertTrue(any(code == "effect.incompatible" or code == "target.incompatible" for _, code in codes), codes)


if __name__ == "__main__":
    unittest.main()
