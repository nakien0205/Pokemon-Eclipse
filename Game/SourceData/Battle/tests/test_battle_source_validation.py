from __future__ import annotations

import copy
import hashlib
import json
import sys
import unittest
from pathlib import Path


BATTLE_SOURCE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BATTLE_SOURCE))

import battle_source_validation as validation  # noqa: E402


class BattleSourceValidationTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        documents, raw_documents, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial"
        )
        if diagnostics:
            raise AssertionError(diagnostics)
        cls.valid_documents = documents
        cls.valid_raw_documents = raw_documents

    def validate(
        self,
        mutate=None,
        *,
        raw_mutate=None,
        families=validation.MUTABLE_FAMILIES,
        manifest=validation.ACCEPTED_PINNED_MANIFEST_SHA256,
    ):
        documents = copy.deepcopy(self.valid_documents)
        raw_documents = dict(self.valid_raw_documents)
        if mutate:
            mutate(documents)
        if raw_mutate:
            raw_mutate(raw_documents)
        before = copy.deepcopy(documents)
        result = validation.validate_documents(
            documents,
            raw_documents,
            families,
            pinned_manifest_sha256=manifest,
        )
        self.assertEqual(before, documents, "validation mutated an input document")
        return result

    @staticmethod
    def codes(result):
        return {item.code for item in result.diagnostics}

    def assert_diagnostic(
        self, result, *, family, row, field, code
    ):
        matches = [
            item
            for item in result.diagnostics
            if item.family == family
            and item.row == row
            and item.field == field
            and item.code == code
        ]
        self.assertEqual(
            1,
            len(matches),
            f"Missing precise diagnostic in {result.diagnostics}",
        )
        self.assertTrue(matches[0].message)
        self.assertEqual(tuple(sorted(result.diagnostics)), result.diagnostics)

    @staticmethod
    def move(docs, name):
        return next(row for row in docs["moves"] if row["Name"] == name)

    def test_complete_bundle_succeeds_without_mutation(self):
        result = self.validate()
        self.assertTrue(result.is_valid, result.diagnostics)
        self.assertEqual(
            324,
            sum(
                len(row["Entries"])
                for row in self.valid_documents["type_chart"]
            ),
        )
        self.assertEqual(validation.EXPECTED_COUNTS, result.counts)

    def test_step1_import_profile_is_valid(self):
        result = self.validate(families=validation.STEP1_IMPORT_FAMILIES)
        self.assertTrue(result.is_valid, result.diagnostics)
        self.assertEqual(
            validation.STEP1_IMPORT_FAMILIES,
            result.import_families,
        )

    def test_step3_import_profile_and_medicine_text_are_exact(self):
        result = self.validate(families=validation.STEP3_IMPORT_FAMILIES)
        self.assertTrue(result.is_valid, result.diagnostics)
        self.assertEqual(validation.STEP3_IMPORT_FAMILIES, result.import_families)

        changed = self.validate(
            lambda docs: docs["item_presentations"][0].__setitem__(
                "Description", "Restores HP"
            ),
            families=validation.STEP3_IMPORT_FAMILIES,
        )
        self.assert_diagnostic(
            changed,
            family="item_presentations",
            row="Item.HyperPotion",
            field="Description",
            code="text.mismatch",
        )

    def test_step3_player_bag_is_exact(self):
        def mutate(docs):
            docs["runtime_scenario"][0]["Trainers"][0]["Bag"].pop()

        result = self.validate(
            mutate,
            families=validation.STEP3_IMPORT_FAMILIES,
        )
        self.assert_diagnostic(
            result,
            family="runtime_scenario",
            row="InitialBattle",
            field="Trainers.Player.Bag",
            code="loadout.mismatch",
        )

    def test_step4_profile_and_switching_scenario_are_exact(self):
        result = self.validate(families=validation.STEP4_IMPORT_FAMILIES)
        self.assertTrue(result.is_valid, result.diagnostics)
        self.assertEqual(validation.STEP4_IMPORT_FAMILIES, result.import_families)

        scenario = self.valid_documents["runtime_scenario"][0]
        self.assertEqual("Trainer", scenario["EncounterKind"])
        self.assertFalse(scenario["Policies"]["bRunAllowed"])
        self.assertEqual(6, len(scenario["PartyEntries"]))
        self.assertEqual(
            ["Species.Charizard", "Species.Venusaur", "Species.Blastoise"],
            [entry["SpeciesFormId"] for entry in scenario["PartyEntries"][:3]],
        )
        self.assertEqual(
            ["Species.Venusaur", "Species.Gyarados", "Species.Ninetales"],
            [entry["SpeciesFormId"] for entry in scenario["PartyEntries"][3:]],
        )

        changed = self.validate(
            lambda docs: docs["runtime_scenario"][0]["PartyEntries"][0].__setitem__("Level", 49),
            families=validation.STEP4_IMPORT_FAMILIES,
        )
        self.assert_diagnostic(
            changed,
            family="runtime_scenario",
            row="InitialBattle",
            field="PartyEntries",
            code="scenario.mismatch",
        )

    def test_move_presentation_text_is_exact_and_nonempty(self):
        result = self.validate(
            lambda docs: docs["move_presentations"][0].__setitem__(
                "ShortDescription", ""
            )
        )
        self.assert_diagnostic(
            result,
            family="move_presentations",
            row="Move.Swift",
            field="ShortDescription",
            code="text.mismatch",
        )

    def test_assigned_move_requires_presentation_data(self):
        def mutate(docs):
            self.move({"moves": docs["move_presentations"]}, "Move.Scratch")["Name"] = "Move.Swift"

        result = self.validate(mutate)
        self.assertTrue(
            any(
                item.family == "runtime_scenario"
                and item.field.endswith("MoveId")
                and item.code == "reference.missing"
                and "presentation" in item.message
                for item in result.diagnostics
            ),
            result.diagnostics,
        )

    def test_step5_loadout_is_exact(self):
        def mutate(docs):
            docs["runtime_scenario"][0]["PartyEntries"][0]["Moves"][0][
                "MoveId"
            ] = "Move.QuickAttack"

        result = self.validate(mutate)
        self.assertTrue(
            any(
                item.family == "runtime_scenario"
                and item.field == "PartyEntries[0].Moves"
                and item.code == "loadout.mismatch"
                for item in result.diagnostics
            ),
            result.diagnostics,
        )

    def test_step5_profile_counts_and_learnset_facts(self):
        result = self.validate(families=validation.STEP5_IMPORT_FAMILIES)
        self.assertTrue(result.is_valid, result.diagnostics)
        self.assertEqual(("species_forms", "moves", "display_names", "move_presentations", "runtime_scenario"), result.import_families)
        docs = self.valid_documents
        self.assertEqual((153, 72, 20, 153), tuple(len(docs[f]) for f in ("species_forms", "moves", "move_presentations", "move_learnsets")))
        learnsets = docs["move_learnsets"]
        self.assertEqual(2380, sum(len(r["LevelUpMoves"]) for r in learnsets))
        self.assertEqual(40, sum(len(r["EvolutionMoves"]) for r in learnsets))
        facts = {e["MoveId"] for r in learnsets for f in ("LevelUpMoves", "EvolutionMoves") for e in r[f]}
        self.assertEqual(453, len(facts))
        original_moves = {r["Name"] for r in docs["moves"][:62]}
        self.assertEqual(401, len(facts - original_moves))
        self.assertEqual(391, len(facts - {r["Name"] for r in docs["moves"]}))
        for family in validation.ACCEPTED_SOURCE_HASHES:
            digest = validation.ACCEPTED_SOURCE_HASHES[family]
            self.assertEqual(digest, hashlib.sha256(self.valid_raw_documents[family]).hexdigest().upper())

    def test_dex_part1_range_regular_abilities_and_evolution_facts(self):
        result = self.validate(families=validation.DEX_PART1_IMPORT_FAMILIES)
        self.assertTrue(result.is_valid, result.diagnostics)
        self.assertEqual(validation.DEX_PART1_IMPORT_FAMILIES, result.import_families)
        docs = self.valid_documents
        provenance_path = BATTLE_SOURCE / "dex_051_150_provenance.json"
        provenance = json.loads(provenance_path.read_text(encoding="utf-8"))
        range_ids = provenance["national_dex_species_ids"]
        self.assertEqual(100, len(range_ids))
        self.assertEqual(100, len(set(range_ids)))
        self.assertEqual("Species.Dugtrio", range_ids[0])
        self.assertEqual("Species.Mewtwo", range_ids[-1])
        species = {row["Name"]: row for row in docs["species_forms"]}
        learnsets = {row["SpeciesFormId"]: row for row in docs["move_learnsets"]}
        self.assertTrue(set(range_ids).issubset(species))
        self.assertTrue(set(range_ids).issubset(learnsets))
        self.assertEqual(99, len(set(range_ids) - {row["Name"] for row in docs["species_forms"][:54]}))
        for name in ("Species.Koffing", "Species.Weezing"):
            self.assertEqual(["Ability.Levitate"], species[name]["AbilityIds"])
        self.assertEqual([{"Order": 0, "MoveId": "Move.SandTomb"}], learnsets["Species.Dugtrio"]["EvolutionMoves"])
        self.assertEqual([], learnsets["Species.Ditto"]["EvolutionMoves"])

    def test_learnset_schema_and_identity_fail_with_precise_diagnostics(self):
        cases = [
            (lambda r: r.pop("EvolutionMoves"), "EvolutionMoves", "field.missing"),
            (lambda r: r.update(MachineMoves=[]), "MachineMoves", "field.extra"),
            (lambda r: r.update(Name="Learnset.Wrong.USUM"), "Name", "identity.invalid"),
            (lambda r: r.update(RulesetId="Ruleset.SV"), "RulesetId", "ruleset.mismatch"),
            (lambda r: r.update(SpeciesFormId="Species.Missing"), "SpeciesFormId", "reference.missing"),
            (lambda r: r.update(LevelUpMoves=None), "LevelUpMoves", "field.type"),
            (lambda r: r["LevelUpMoves"][0].update(Level=0), "LevelUpMoves[0].Level", "range.invalid"),
            (lambda r: r["LevelUpMoves"][0].update(Level=True), "LevelUpMoves[0].Level", "field.type"),
            (lambda r: r["LevelUpMoves"][0].update(Order=1), "LevelUpMoves[0].Order", "order.invalid"),
            (lambda r: r["LevelUpMoves"][0].update(MoveId="Move.Bad.Id"), "LevelUpMoves[0].MoveId", "identity.invalid"),
            (lambda r: r["LevelUpMoves"][0].update(MoveId="Item.Potion"), "LevelUpMoves[0].MoveId", "family.mismatch"),
            (lambda r: r["LevelUpMoves"][0].update(Extra=0), "LevelUpMoves[0].Extra", "field.extra"),
        ]
        for mutate_row, field, code in cases:
            with self.subTest(field=field, code=code):
                result = self.validate(lambda docs: mutate_row(docs["move_learnsets"][0]))
                self.assertTrue(any(d.family == "move_learnsets" and d.field == field and d.code == code for d in result.diagnostics), result.diagnostics)

    def test_learnset_order_duplicates_and_species_coverage(self):
        def descending(docs):
            docs["move_learnsets"][0]["LevelUpMoves"][0]["Level"] = 100
        self.assertIn("order.invalid", self.codes(self.validate(descending)))
        def duplicate(docs):
            docs["move_learnsets"][1] = copy.deepcopy(docs["move_learnsets"][0])
        self.assertIn("identity.duplicate", self.codes(self.validate(duplicate)))
        self.assertIn("reference.mismatch", self.codes(self.validate(duplicate)))
        self.assertIn("reference.mismatch", self.codes(self.validate(lambda d: d["move_learnsets"].pop())))
        def evolution_order(docs):
            row = next(r for r in docs["move_learnsets"] if r["EvolutionMoves"])
            row["EvolutionMoves"][0]["Order"] = 1
        self.assertIn("order.invalid", self.codes(self.validate(evolution_order)))

    def test_future_move_facts_and_repeated_levels_remain_valid(self):
        def mutate(docs):
            entries = docs["move_learnsets"][0]["LevelUpMoves"]
            entries[0]["MoveId"] = "Move.FutureFact"
            entries[-1]["MoveId"] = "Move.FutureFact"
        result = self.validate(mutate)
        self.assertTrue(result.is_valid, result.diagnostics)

    def test_each_battler_requires_exact_executable_learnset_backed_loadout(self):
        for index in range(6):
            with self.subTest(battler=index):
                def wrong_pp(docs):
                    docs["runtime_scenario"][0]["PartyEntries"][index]["Moves"][0]["PPUps"] = 1
                self.assertIn("loadout.mismatch", self.codes(self.validate(wrong_pp)))
                def swap(docs):
                    moves = docs["runtime_scenario"][0]["PartyEntries"][index]["Moves"]
                    moves[0], moves[1] = moves[1], moves[0]
                self.assertIn("loadout.mismatch", self.codes(self.validate(swap)))
        def missing_fact(docs):
            for row in docs["move_learnsets"]:
                if row["SpeciesFormId"] == "Species.Charizard":
                    for family in ("LevelUpMoves", "EvolutionMoves"):
                        for entry in row[family]:
                            if entry["MoveId"] == "Move.Scratch": entry["MoveId"] = "Move.FutureFact"
        self.assertIn("learnset.missing", self.codes(self.validate(missing_fact)))
        result = self.validate(lambda d: self.move(d, "Move.Scratch").update(Name="Move.FutureFact"))
        self.assertIn("reference.missing", self.codes(result))

    def test_all_step5_descriptions_and_names_are_exact(self):
        for index in range(3, 20):
            for field in ("ShortDescription", "DisplayName"):
                with self.subTest(row=index, field=field):
                    result = self.validate(lambda d: d["move_presentations"][index].__setitem__(field, "Wrong"))
                    self.assertIn("text.mismatch", self.codes(result))

    def test_learnsets_require_their_own_import_profile_and_step5_order_is_fixed(self):
        result = self.validate(families=validation.STEP5_IMPORT_FAMILIES + ("move_learnsets",))
        self.assertIn("allowlist.incomplete", self.codes(result))
        self.assertIn("allowlist.incomplete", self.codes(self.validate(families=tuple(reversed(validation.STEP5_IMPORT_FAMILIES)))))
        result = self.validate(raw_mutate=lambda raw: raw.__setitem__("move_learnsets", raw["move_learnsets"] + b" "))
        self.assertIn("hash.mismatch", self.codes(result))

    def test_debug_learnsets_profile_is_the_only_learnset_import(self):
        profile = validation.DEBUG_LEARNSETS_IMPORT_FAMILIES
        self.assertEqual(("move_learnsets",), profile)
        self.assertTrue(self.validate(families=profile).is_valid)
        self.assertNotIn("move_learnsets", validation.STEP5_IMPORT_FAMILIES)
        self.assertNotIn("move_learnsets", validation.DEX_PART1_IMPORT_FAMILIES)

    def test_case_folded_duplicate_is_rejected(self):
        result = self.validate(
            lambda docs: docs["abilities"].__setitem__(
                1, {"Name": docs["abilities"][0]["Name"].swapcase()}
            )
        )
        duplicate = self.valid_documents["abilities"][0]["Name"].swapcase()
        self.assert_diagnostic(
            result,
            family="abilities",
            row=duplicate,
            field="Name",
            code="identity.duplicate",
        )

    def test_missing_and_extra_fields_are_rejected(self):
        def mutate(docs):
            docs["items"][0].pop("Kind")
            docs["items"][0]["Unexpected"] = 1

        result = self.validate(mutate)
        row = self.valid_documents["items"][0]["Name"]
        self.assert_diagnostic(
            result, family="items", row=row, field="Kind", code="field.missing"
        )
        self.assert_diagnostic(
            result, family="items", row=row, field="Unexpected", code="field.extra"
        )

    def test_wrong_identity_family_is_rejected(self):
        result = self.validate(
            lambda docs: docs["species_forms"][0].__setitem__(
                "Name", "Move.Charizard"
            )
        )
        self.assert_diagnostic(
            result,
            family="species_forms",
            row="Move.Charizard",
            field="Name",
            code="family.mismatch",
        )

    def test_missing_reference_is_rejected(self):
        result = self.validate(
            lambda docs: docs["species_forms"][0].__setitem__(
                "AbilityIds", ["Ability.Missing"]
            )
        )
        row = self.valid_documents["species_forms"][0]["Name"]
        self.assert_diagnostic(
            result,
            family="species_forms",
            row=row,
            field="AbilityIds[0]",
            code="reference.missing",
        )

    def test_unknown_enum_and_flag_are_rejected(self):
        def mutate(docs):
            docs["moves"][0]["Type"] = "Light"
            docs["moves"][0]["Flags"].append("NotAFlag")

        result = self.validate(mutate)
        row = self.valid_documents["moves"][0]["Name"]
        flag_index = len(self.valid_documents["moves"][0]["Flags"])
        self.assert_diagnostic(
            result, family="moves", row=row, field="Type", code="enum.unknown"
        )
        self.assert_diagnostic(
            result,
            family="moves",
            row=row,
            field=f"Flags[{flag_index}]",
            code="flag.unknown",
        )

    def test_bad_numeric_range_is_rejected(self):
        result = self.validate(
            lambda docs: docs["moves"][0].__setitem__("Accuracy", 101)
        )
        self.assert_diagnostic(
            result,
            family="moves",
            row=self.valid_documents["moves"][0]["Name"],
            field="Accuracy",
            code="range.invalid",
        )

    def test_bad_target_is_rejected(self):
        result = self.validate(
            lambda docs: docs["moves"][0]["Effects"][0].__setitem__(
                "Target", "User"
            )
        )
        self.assert_diagnostic(
            result,
            family="moves",
            row=self.valid_documents["moves"][0]["Name"],
            field="Effects[0].Target",
            code="target.incompatible",
        )

    def test_malformed_effect_and_order_are_rejected(self):
        def mutate(docs):
            effects = docs["moves"][0]["Effects"]
            effects[0].pop("ChanceDenominator")
            effects[1]["Order"] = effects[0]["Order"]

        result = self.validate(mutate)
        row = self.valid_documents["moves"][0]["Name"]
        self.assert_diagnostic(
            result,
            family="moves",
            row=row,
            field="Effects[0].ChanceDenominator",
            code="field.missing",
        )
        self.assert_diagnostic(
            result,
            family="moves",
            row=row,
            field="Effects.Order",
            code="effect.order",
        )

    def test_wrong_document_and_type_pair_counts_are_rejected(self):
        def mutate(docs):
            docs["species_forms"].pop()
            docs["type_chart"][0]["Entries"].pop()

        result = self.validate(mutate)
        self.assert_diagnostic(
            result,
            family="species_forms",
            row="document",
            field="count",
            code="count.mismatch",
        )
        self.assert_diagnostic(
            result,
            family="type_chart",
            row="document",
            field="Entries",
            code="count.mismatch",
        )

    def test_accepted_hash_and_manifest_identity_are_enforced(self):
        result = self.validate(
            raw_mutate=lambda raws: raws.__setitem__(
                "moves", raws["moves"] + b" "
            ),
            manifest="0" * 64,
        )
        self.assert_diagnostic(
            result,
            family="moves",
            row="document",
            field="sha256",
            code="hash.mismatch",
        )
        self.assert_diagnostic(
            result,
            family="manifest",
            row="pinned",
            field="sha256",
            code="manifest.mismatch",
        )

    def test_step1_source_hashes_are_enforced(self):
        result = self.validate(
            raw_mutate=lambda raws: raws.__setitem__(
                "move_presentations", raws["move_presentations"] + b" "
            )
        )
        self.assert_diagnostic(
            result,
            family="move_presentations",
            row="document",
            field="sha256",
            code="hash.mismatch",
        )

    def test_allowlist_rejects_unknown_duplicate_validate_only_and_incomplete(self):
        result = self.validate(
            families=(
                "species_forms",
                "species_forms",
                "type_chart",
                "unknown",
            )
        )
        codes = self.codes(result)
        self.assertIn("allowlist.duplicate", codes)
        self.assertIn("allowlist.validate_only", codes)
        self.assertIn("allowlist.unknown", codes)
        self.assertIn("allowlist.incomplete", codes)
        self.assert_diagnostic(
            result,
            family="import",
            row="1",
            field="family",
            code="allowlist.duplicate",
        )
        self.assert_diagnostic(
            result,
            family="import",
            row="2",
            field="family",
            code="allowlist.validate_only",
        )
        self.assert_diagnostic(
            result,
            family="import",
            row="allowlist",
            field="families",
            code="allowlist.incomplete",
        )

    def test_catalog_semantic_rules_fail_before_import(self):
        cases = (
            (
                "per-hit damage",
                lambda docs: self.move(docs, "Move.Flamethrower")["Effects"][0]["Flags"].append("PerHit"),
                "Move.Flamethrower",
                "Effects[0].Flags",
            ),
            (
                "removal target family",
                lambda docs: self.move(docs, "Move.RapidSpin")["Effects"][1].__setitem__("Target", "Field"),
                "Move.RapidSpin",
                "Effects[1].Target",
            ),
            (
                "field target class",
                lambda docs: self.move(docs, "Move.SunnyDay").__setitem__("TargetClass", "SelectedOpponent"),
                "Move.SunnyDay",
                "Effects[0].Target",
            ),
            (
                "held-item operation shape",
                lambda docs: self.move(docs, "Move.KnockOff")["Effects"][-1].__setitem__("HeldItemOperation", "ExchangeCurrent"),
                "Move.KnockOff",
                "Effects.HeldItemOperation",
            ),
            (
                "hit rule flag",
                lambda docs: self.move(docs, "Move.Flamethrower")["Flags"].append("RespectsTypeImmunity"),
                "Move.Flamethrower",
                "Flags",
            ),
            (
                "weather accuracy flag",
                lambda docs: self.move(docs, "Move.Flamethrower")["Flags"].append("RainAlwaysHitsSunAccuracyFifty"),
                "Move.Flamethrower",
                "Flags",
            ),
            (
                "registration payload",
                lambda docs: self.move(docs, "Move.FollowMe")["Effects"][0].__setitem__("MagnitudeNumerator", 1),
                "Move.FollowMe",
                "Effects.RegisterTargetRedirection",
            ),
            (
                "charge primary chance",
                lambda docs: self.move(docs, "Move.SolarBeam")["Effects"][0].__setitem__("ChanceNumerator", 50),
                "Move.SolarBeam",
                "Effects.Charge",
            ),
        )
        for label, mutate, row, field in cases:
            with self.subTest(label=label):
                result = self.validate(mutate)
                self.assert_diagnostic(
                    result,
                    family="moves",
                    row=row,
                    field=field,
                    code=(
                        "target.incompatible"
                        if "target" in label
                        else "effect.incompatible"
                    ),
                )


if __name__ == "__main__":
    unittest.main()
