"""Batch 27: Foresight, Odor Sleuth, Miracle Eye, Lock-On, Mind Reader, Magnet Rise, Telekinesis, and Gravity."""

from __future__ import annotations

import copy
import sys
import unittest
from pathlib import Path


BATTLE_SOURCE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BATTLE_SOURCE))
import battle_source_validation as validation  # noqa: E402


class DexPart2HitControlTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial")
        if diagnostics:
            raise AssertionError(diagnostics)
        cls.moves = {row["Name"]: row for row in cls.documents["moves"]}
        cls.conditions = {row["Name"]: row for row in cls.documents["conditions"]}
        cls.presentations = {row["Name"]: row for row in cls.documents["move_presentations"]}

    def codes(self, move_name, mutate, *, drop_lockon=False):
        documents = copy.deepcopy(self.documents)
        if drop_lockon:
            documents["conditions"] = [
                row for row in documents["conditions"] if row["Name"] != "Condition.LockOn"
            ]
        mutate(next(row for row in documents["moves"] if row["Name"] == "Move." + move_name))
        result = validation.validate_documents(
            documents, dict(self.raw), validation.DEX_PART2_FOCUS_ENERGY_IMPORT_FAMILIES)
        return {(item.field, item.code) for item in result.diagnostics}

    def test_conditions_exist_with_expected_kinds(self):
        expected = {
            "Condition.Foresight": "Volatile",
            "Condition.MiracleEye": "Volatile",
            "Condition.LockOn": "Volatile",
            "Condition.MagnetRise": "Volatile",
            "Condition.Telekinesis": "Volatile",
            "Condition.Gravity": "FieldEffect",
        }
        for name, kind in expected.items():
            with self.subTest(condition=name):
                self.assertEqual(kind, self.conditions[name]["Kind"])

    def test_batch_rows_and_presentations_match_gen7(self):
        protect, bypass_sub = "BlockedByProtect", "BypassesSubstitute"
        expected = {
            "Foresight": ("Normal", 40, "SelectedOpponent", [protect, bypass_sub], None,
                          ("ApplyCondition", "ResolvedTarget", "Condition.Foresight")),
            "OdorSleuth": ("Normal", 40, "SelectedOpponent", [protect, bypass_sub], None,
                           ("ApplyCondition", "ResolvedTarget", "Condition.Foresight")),
            "MiracleEye": ("Psychic", 40, "SelectedOpponent", [protect, bypass_sub], None,
                           ("ApplyCondition", "ResolvedTarget", "Condition.MiracleEye")),
            "LockOn": ("Normal", 5, "SelectedOpponent", [protect], None,
                       ("LockOnTarget", "ResolvedTarget", "None")),
            "MindReader": ("Normal", 5, "SelectedOpponent", [protect], None,
                           ("LockOnTarget", "ResolvedTarget", "None")),
            "MagnetRise": ("Electric", 10, "Self", [], ["GravityBanned"],
                           ("ApplyCondition", "User", "Condition.MagnetRise")),
            "Telekinesis": ("Psychic", 15, "SelectedOpponent", [protect], ["GravityBanned"],
                            ("ApplyCondition", "ResolvedTarget", "Condition.Telekinesis")),
            "Gravity": ("Psychic", 5, "Field", [], None,
                        ("SetFieldCondition", "Field", "Condition.Gravity")),
        }
        for name, (mtype, pp, target_class, flags, traits, effect) in expected.items():
            with self.subTest(move=name):
                move = self.moves["Move." + name]
                self.assertEqual("Status", move["Category"])
                self.assertEqual(0, move["Power"])
                self.assertTrue(move["bAlwaysHits"])
                self.assertEqual(0, move["Accuracy"])
                self.assertEqual(0, move["Priority"])
                self.assertEqual((mtype, pp, target_class, flags),
                                 (move["Type"], move["BasePP"], move["TargetClass"], move["Flags"]))
                self.assertEqual(traits, move.get("Traits"))
                self.assertEqual(1, len(move["Effects"]))
                e = move["Effects"][0]
                self.assertEqual(effect, (e["Kind"], e["Target"], e["ConditionId"]))
                self.assertIn("Move." + name, self.presentations)

    def test_gravity_banned_traits_exact_set(self):
        expected_banned = {
            "Move.Fly", "Move.Bounce", "Move.Splash",
            "Move.JumpKick", "Move.HighJumpKick",
            "Move.MagnetRise", "Move.Telekinesis",
        }
        actual_banned = {
            name for name, row in self.moves.items()
            if "GravityBanned" in row.get("Traits", [])
        }
        self.assertEqual(expected_banned, actual_banned)
        self.assertNotIn("GravityBanned", self.moves["Move.SkyAttack"].get("Traits", []))

    def test_validation_rejects_invalid_traits(self):
        self.assertIn(
            ("Traits[0]", "flag.unknown"),
            self.codes("MagnetRise", lambda m: m.__setitem__("Traits", ["NotATrait"])),
        )
        self.assertIn(
            ("Traits[1]", "flag.duplicate"),
            self.codes("MagnetRise", lambda m: m.__setitem__("Traits", ["GravityBanned", "GravityBanned"])),
        )
        self.assertIn(
            ("Traits", "field.type"),
            self.codes("MagnetRise", lambda m: m.__setitem__("Traits", "GravityBanned")),
        )

    def test_validation_rejects_malformed_lock_on_target(self):
        self.assertIn(
            ("Effects", "effect.incompatible"),
            self.codes("LockOn", lambda m: m["Effects"][0].__setitem__("ConditionId", "Condition.LockOn")),
        )
        self.assertIn(
            ("Effects", "effect.incompatible"),
            self.codes("LockOn", lambda m: m.__setitem__("TargetClass", "Self")),
        )
        self.assertIn(
            ("Effects", "effect.incompatible"),
            self.codes("LockOn", lambda m: None, drop_lockon=True),
        )


if __name__ == "__main__":
    unittest.main()
