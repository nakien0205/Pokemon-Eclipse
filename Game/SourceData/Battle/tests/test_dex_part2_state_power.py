"""Shared secondary rolls (SharesPreviousChance) and state-based power rules (PowerRule)."""

from __future__ import annotations

import copy
import sys
import unittest
from pathlib import Path


BATTLE_SOURCE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BATTLE_SOURCE))
import battle_source_validation as validation  # noqa: E402


class DexPart2StatePowerTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial")
        if diagnostics:
            raise AssertionError(diagnostics)

    def findings(self, move_id, mutate):
        """Validate the catalog after one change to one move row."""
        documents = copy.deepcopy(self.documents)
        mutate(next(row for row in documents["moves"] if row["Name"] == move_id))
        result = validation.validate_documents(
            documents, dict(self.raw), validation.DEX_PART2_DIRECT_DAMAGE_IMPORT_FAMILIES)
        return {(item.row, item.field, item.code) for item in result.diagnostics}

    def test_all_stat_moves_roll_once(self):
        for name in ("AncientPower", "SilverWind", "OminousWind"):
            row = next(row for row in self.documents["moves"] if row["Name"] == f"Move.{name}")
            boosts = row["Effects"][1:]
            self.assertEqual(["Attack", "Defense", "SpecialAttack", "SpecialDefense", "Speed"],
                             [effect["Stat"] for effect in boosts], name)
            self.assertEqual([[]] + [["SharesPreviousChance"]] * 4,
                             [effect["Flags"] for effect in boosts], name)

    def test_shared_chance_must_follow_a_matching_self_stat_roll(self):
        field = "Effects.SharesPreviousChance"

        def changed(index, key, value):
            return lambda row: row["Effects"][index].__setitem__(key, value)

        for label, mutate in (
            ("after the Damage effect", changed(1, "Flags", ["SharesPreviousChance"])),
            ("different chance", changed(3, "ChanceNumerator", 20)),
            ("certain chance", lambda row: row["Effects"][2].update(ChanceNumerator=1, ChanceDenominator=1)),
            ("target stat", changed(2, "Target", "ResolvedTarget")),
        ):
            with self.subTest(label):
                self.assertIn(("Move.AncientPower", field, "effect.incompatible"),
                              self.findings("Move.AncientPower", mutate))

    def test_power_rule_authoring(self):
        for label, move_id, mutate, expected in (
            ("unknown rule", "Move.Hex", {"PowerRule": "Mystery"}, ("PowerRule", "enum.unknown")),
            ("rule of the wrong type", "Move.Hex", {"PowerRule": ["SlowerUser"]}, ("PowerRule", "field.type")),
            ("whole-power rule with power", "Move.GyroBall", {"Power": 60}, ("Power", "range.invalid")),
            ("whole-power row without its rule", "Move.Flail", {"PowerRule": "None"}, ("Power", "range.invalid")),
            ("base-power rule without power", "Move.Brine", {"Power": 0}, ("Power", "range.invalid")),
            ("turn-history rule without power", "Move.Payback", {"Power": 0}, ("Power", "range.invalid")),
            ("status move", "Move.Growl", {"PowerRule": "SlowerUser"}, ("PowerRule", "effect.incompatible")),
            ("direct damage", "Move.SeismicToss", {"PowerRule": "SlowerUser"}, ("PowerRule", "effect.incompatible")),
        ):
            with self.subTest(label):
                self.assertIn((move_id, *expected), self.findings(move_id, lambda row: row.update(mutate)))

    def test_power_rule_may_be_left_out_or_named_none(self):
        self.assertEqual(set(), self.findings("Move.Tackle", lambda row: row.update(PowerRule="None")))
        self.assertEqual("None", validation.OPTIONAL_ROW_FIELDS["moves"]["PowerRule"])
        self.assertTrue(any("PowerRule" not in row for row in self.documents["moves"]))


if __name__ == "__main__":
    unittest.main()
