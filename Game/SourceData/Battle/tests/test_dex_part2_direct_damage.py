"""Direct-damage authoring rules (fixed, user-level, HP-fraction, one-hit KO)."""

from __future__ import annotations

import copy
import sys
import unittest
from pathlib import Path


BATTLE_SOURCE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BATTLE_SOURCE))
import battle_source_validation as validation  # noqa: E402


class DexPart2DirectDamageTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial")
        if diagnostics:
            raise AssertionError(diagnostics)

    def validate(self, mutate=None):
        documents = copy.deepcopy(self.documents)
        if mutate:
            mutate(documents)
        return validation.validate_documents(
            documents, dict(self.raw), validation.DEX_PART2_DIRECT_DAMAGE_IMPORT_FAMILIES)

    @staticmethod
    def row(documents, family, move_id):
        return next(row for row in documents[family] if row["Name"] == move_id)

    def codes(self, mutate):
        return {(item.family, item.code) for item in self.validate(mutate).diagnostics}

    def test_current_direct_damage_rows_are_valid(self):
        result = self.validate()
        self.assertTrue(result.is_valid, result.diagnostics)

    def test_direct_damage_authoring_rules_reject_bad_shapes(self):
        def power(documents):
            self.row(documents, "moves", "Move.SonicBoom")["Power"] = 20

        def two_flags(documents):
            self.row(documents, "moves", "Move.SeismicToss")["Effects"][0]["Flags"] = [
                "UserLevelDamage", "OneHitKnockOut"]

        def zero_amount(documents):
            self.row(documents, "moves", "Move.DragonRage")["Effects"][0]["MagnitudeNumerator"] = 0

        def whole_fraction(documents):
            self.row(documents, "moves", "Move.SuperFang")["Effects"][0]["MagnitudeDenominator"] = 1

        def critical(documents):
            self.row(documents, "moves", "Move.Fissure")["Flags"].append("AlwaysCritical")

        def ordinary_without_power(documents):
            self.row(documents, "moves", "Move.Tackle")["Power"] = 0

        self.assertIn(("moves", "range.invalid"), self.codes(power))
        for mutate in (two_flags, zero_amount, whole_fraction, critical):
            self.assertIn(("moves", "effect.incompatible"), self.codes(mutate), mutate.__name__)
        self.assertIn(("moves", "range.invalid"), self.codes(ordinary_without_power))


if __name__ == "__main__":
    unittest.main()
