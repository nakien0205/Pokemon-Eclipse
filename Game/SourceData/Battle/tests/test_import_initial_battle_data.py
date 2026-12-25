from __future__ import annotations

import json
import shutil
import sys
import tempfile
import unittest
from unittest import mock
from pathlib import Path
from types import SimpleNamespace


BATTLE_SOURCE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BATTLE_SOURCE))

import import_initial_battle_data as importer  # noqa: E402

_SOURCE_DOCUMENTS, _, _ = importer.validation.load_source_documents(BATTLE_SOURCE / "Initial")
# Expected saved-table sizes come from the source JSON, so adding rows needs no test edits.
SOURCE_COUNTS = {family: len(rows) for family, rows in _SOURCE_DOCUMENTS.items()}


class FakeTable:
    def __init__(self, *, production=False, family="", row_struct=None):
        self.production = production
        self.family = family
        self.row_struct = row_struct
        self.rows = [{"Name": f"Baseline.{family}"}]
        self.settings = (
            {
                "import_key_field": f"Original.{family}",
                "ignore_extra_fields": True,
                "ignore_missing_fields": True,
                "preserve_existing_values": True,
            }
            if production
            else {}
        )


class FakeTableService:
    def __init__(
        self,
        *,
        transient_failure=None,
        live_failure=None,
        save_failure=False,
        post_save_corruption=None,
    ):
        self.transient_failure = transient_failure
        self.live_failure = live_failure
        self.live_failure_used = False
        self.save_failure = save_failure
        self.post_save_corruption = post_save_corruption
        self.production_loads = []
        self.live_fills = []
        self.restore_fills = []
        self.save_calls = []
        self.tables = {}
        for family in importer.IMPORTABLE_FAMILIES:
            spec = importer.TABLE_SPECS[family]
            self.tables[spec.asset_path] = FakeTable(
                production=True,
                family=family,
                row_struct=spec.struct_path,
            )
        self.original_rows = {
            path: list(table.rows) for path, table in self.tables.items()
        }
        self.original_settings = {
            path: dict(table.settings)
            for path, table in self.tables.items()
        }

    def resolve_row_struct(self, object_path):
        return object_path

    def create_transient_table(self):
        return FakeTable()

    def load_production_table(self, asset_path):
        self.production_loads.append(asset_path)
        return self.tables[asset_path]

    def fill_from_json(self, table, text, row_struct):
        rows = json.loads(text)
        family = next(
            (
                family
                for family, spec in importer.TABLE_SPECS.items()
                if spec.struct_path == row_struct
            ),
            "unknown",
        )
        if not table.production and family == self.transient_failure:
            return False
        is_restore = (
            table.production
            and rows
            and str(rows[0].get("Name", "")).startswith("Baseline.")
        )
        if is_restore:
            self.restore_fills.append(table.family)
        elif table.production:
            self.live_fills.append(table.family)
        if (
            table.production
            and family == self.live_failure
            and not self.live_failure_used
            and not is_restore
        ):
            self.live_failure_used = True
            return False
        table.row_struct = row_struct
        table.rows = rows
        return True

    def export_to_json(self, table):
        return json.dumps(table.rows)

    def get_row_names(self, table):
        return {str(row["Name"]).casefold() for row in table.rows}

    def get_row_struct(self, table):
        return table.row_struct

    def get_import_settings(self, table):
        return dict(table.settings)

    def set_import_settings(self, table, settings):
        table.settings = dict(settings)

    def save_loaded_assets(self, tables):
        self.save_calls.append(list(tables))
        if self.save_failure:
            return False
        for table in tables:
            if table.family == self.post_save_corruption:
                table.rows = [{"Name": f"Corrupted.{table.family}"}]
                break
        return True


class FakeEvidenceTableService(FakeTableService):
    def __init__(self, **kwargs):
        super().__init__(**kwargs)
        self.created_optional = []
        self.deleted_optional = []
        self.unreal = SimpleNamespace(
            EditorAssetLibrary=SimpleNamespace(
                does_asset_exist=lambda path: path in self.tables,
                delete_asset=self.delete_asset,
            )
        )

    def ensure_optional_table(self, family, row_struct):
        if family not in {"move_learnsets", "single_battle_move_exclusions"}:
            raise RuntimeError("unapproved optional table")
        spec = importer.TABLE_SPECS[family]
        if spec.asset_path in self.tables:
            if self.tables[spec.asset_path].row_struct != row_struct:
                raise RuntimeError("wrong row struct")
            return
        self.tables[spec.asset_path] = FakeTable(
            production=True, family=family, row_struct=row_struct)
        spec.asset_file.write_bytes(b"new blank table")
        self.created_optional.append(family)

    def delete_asset(self, path):
        family = next(f for f, spec in importer.TABLE_SPECS.items()
                      if spec.asset_path == path)
        self.deleted_optional.append(family)
        del self.tables[path]
        importer.TABLE_SPECS[family].asset_file.unlink()
        return True

    def save_loaded_assets(self, tables):
        if self.save_failure or self.post_save_corruption:
            for table in tables:
                importer.TABLE_SPECS[table.family].asset_file.write_bytes(
                    f"partial:{table.family}".encode())
        return super().save_loaded_assets(tables)


class ImportInitialBattleDataTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.source_directory = Path(self.temporary.name)
        for file_name in importer.validation.SOURCE_FILES.values():
            shutil.copy2(
                BATTLE_SOURCE / "Initial" / file_name,
                self.source_directory / file_name,
            )

    def tearDown(self):
        self.temporary.cleanup()

    def run_import(self, service, families=None):
        return importer.import_approved_tables(
            service,
            self.source_directory,
            families or importer.APPROVED_IMPORT_FAMILIES,
        )

    def test_preflight_failure_performs_no_unreal_work(self):
        moves_path = self.source_directory / "moves.json"
        moves = json.loads(moves_path.read_text(encoding="utf-8"))
        moves[0]["UnknownField"] = True
        moves_path.write_text(json.dumps(moves), encoding="utf-8")
        service = FakeTableService()
        with self.assertRaises(importer.ImportFailure) as raised:
            self.run_import(service)
        self.assertIn("preflight", str(raised.exception))
        self.assertEqual("moves", raised.exception.family)
        self.assertEqual(
            "DT_InitialBattleMoves", raised.exception.table
        )
        self.assertIn("field.extra", str(raised.exception))
        self.assertEqual([], service.production_loads)
        self.assertEqual([], service.live_fills)
        self.assertEqual([], service.save_calls)

    def test_transient_failure_performs_no_live_mutation(self):
        service = FakeTableService(transient_failure="moves")
        with self.assertRaises(importer.ImportFailure) as raised:
            self.run_import(service)
        self.assertIn("family=moves", str(raised.exception))
        self.assertIn("DT_InitialBattleMoves", str(raised.exception))
        self.assertEqual([], service.production_loads)
        self.assertEqual([], service.live_fills)
        self.assertEqual([], service.save_calls)

    def test_import_profiles_are_bounded_and_exclude_validate_only(self):
        self.assertEqual(
            (
                "species_forms",
                "natures",
                "moves",
                "abilities",
                "items",
                "conditions",
                "display_names",
            ),
            importer.APPROVED_IMPORT_FAMILIES,
        )
        self.assertEqual(
            ("move_presentations", "runtime_scenario"),
            importer.STEP1_IMPORT_FAMILIES,
        )
        self.assertEqual(
            ("type_chart",),
            importer.VALIDATE_ONLY_FAMILIES,
        )
        self.assertTrue(
            set(importer.APPROVED_IMPORT_FAMILIES).isdisjoint(
                importer.VALIDATE_ONLY_FAMILIES
            )
        )

    def test_live_fill_failure_restores_all_tables_and_saves_nothing(self):
        service = FakeTableService(live_failure="abilities")
        with self.assertRaises(importer.ImportFailure) as raised:
            self.run_import(service)
        self.assertIn("family=abilities", str(raised.exception))
        self.assertIn("DT_InitialBattleAbilities", str(raised.exception))
        self.assertEqual(
            list(importer.APPROVED_IMPORT_FAMILIES),
            service.restore_fills,
        )
        self.assertEqual([], service.save_calls)
        for path, rows in service.original_rows.items():
            self.assertEqual(rows, service.tables[path].rows)
            self.assertEqual(
                service.original_settings[path],
                service.tables[path].settings,
            )

    def test_save_failure_is_typed_and_saves_only_the_seven_tables(self):
        service = FakeTableService(save_failure=True)
        with self.assertRaises(importer.SaveFailure) as raised:
            self.run_import(service)
        self.assertEqual("bundle", raised.exception.family)
        self.assertEqual("approved-tables", raised.exception.table)
        self.assertEqual(1, len(service.save_calls))
        self.assertEqual(
            list(importer.APPROVED_IMPORT_FAMILIES),
            [table.family for table in service.save_calls[0]],
        )

    def test_post_save_mismatch_is_typed_and_identifies_the_table(self):
        service = FakeTableService(post_save_corruption="conditions")
        with self.assertRaises(importer.SaveFailure) as raised:
            self.run_import(service)
        self.assertEqual("conditions", raised.exception.family)
        self.assertEqual(
            "DT_InitialBattleConditions",
            raised.exception.table,
        )
        self.assertIn("post-save-verify", str(raised.exception))
        self.assertEqual(1, len(service.save_calls))
        self.assertEqual(
            list(importer.APPROVED_IMPORT_FAMILIES),
            [table.family for table in service.save_calls[0]],
        )

    def test_binary_restore_verifies_then_restores_exactly_seven_files(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            backup_directory = root / "asset-backups"
            backup_directory.mkdir()
            expected = {}
            targets = {}
            for index, family in enumerate(
                importer.APPROVED_IMPORT_FAMILIES
            ):
                target = root / f"{index}-{family}.uasset"
                backup = backup_directory / target.name
                baseline = f"baseline:{family}".encode("utf-8")
                target.write_bytes(baseline)
                backup.write_bytes(baseline)
                expected[family] = {"sha256": importer._sha256(backup)}
                targets[family] = target
                target.write_bytes(f"changed:{family}".encode("utf-8"))

            validate_only = root / "validate-only.uasset"
            validate_only.write_bytes(b"unchanged")
            importer._restore_verified_binary_files(
                backup_directory,
                expected,
                targets,
                importer.APPROVED_IMPORT_FAMILIES,
            )

            for family, target in targets.items():
                self.assertEqual(
                    expected[family]["sha256"],
                    importer._sha256(target),
                )
            self.assertEqual(b"unchanged", validate_only.read_bytes())

    def test_binary_restore_removes_only_a_new_debug_learnset_table(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            backups = root / "asset-backups"
            backups.mkdir()
            created = root / "DT_BattleMoveLearnsets.uasset"
            retained = root / "DT_InitialBattleSpeciesForms.uasset"
            created.write_bytes(b"partial import")
            retained.write_bytes(b"modified existing table")
            (backups / created.name).write_bytes(b"blank new table")
            (backups / retained.name).write_bytes(b"original existing table")
            families = ("move_learnsets", "species_forms")
            targets = {"move_learnsets": created, "species_forms": retained}
            expected = {
                family: {"sha256": importer._sha256(backups / target.name)}
                for family, target in targets.items()
            }
            importer._restore_verified_binary_files(
                backups, expected, targets, families, ("move_learnsets",)
            )
            self.assertFalse(created.exists())
            self.assertEqual(b"original existing table", retained.read_bytes())

    def test_success_saves_exactly_the_seven_approved_tables(self):
        service = FakeTableService()
        outcome = self.run_import(service)
        self.assertEqual(
            list(importer.APPROVED_IMPORT_FAMILIES),
            [item.spec.family for item in outcome.prepared_tables],
        )
        self.assertTrue(outcome.validation_result.is_valid)
        self.assertEqual(1, len(service.save_calls))
        saved = service.save_calls[0]
        self.assertEqual(7, len(saved))
        self.assertEqual(
            list(importer.APPROVED_IMPORT_FAMILIES),
            [table.family for table in saved],
        )
        self.assertNotIn("type_chart", service.live_fills)
        self.assertNotIn("runtime_scenario", service.live_fills)

    def test_step1_profile_saves_only_presentations_and_runtime_scenario(self):
        service = FakeTableService()
        outcome = self.run_import(service, importer.STEP1_IMPORT_FAMILIES)
        self.assertEqual(
            list(importer.STEP1_IMPORT_FAMILIES),
            [item.spec.family for item in outcome.prepared_tables],
        )
        self.assertTrue(outcome.validation_result.is_valid)
        self.assertEqual(1, len(service.save_calls))
        self.assertEqual(
            list(importer.STEP1_IMPORT_FAMILIES),
            [table.family for table in service.save_calls[0]],
        )
        self.assertEqual(
            list(importer.STEP1_IMPORT_FAMILIES),
            service.live_fills,
        )

    def test_step3_profile_saves_only_item_presentation_and_runtime_scenario(self):
        service = FakeTableService()
        outcome = self.run_import(service, importer.STEP3_IMPORT_FAMILIES)
        self.assertEqual(
            list(importer.STEP3_IMPORT_FAMILIES),
            [item.spec.family for item in outcome.prepared_tables],
        )
        self.assertTrue(outcome.validation_result.is_valid)
        self.assertEqual(
            list(importer.STEP3_IMPORT_FAMILIES),
            [table.family for table in service.save_calls[0]],
        )

    def test_step4_profile_saves_only_catalog_expansion_and_runtime_scenario(self):
        service = FakeTableService()
        outcome = self.run_import(service, importer.STEP4_IMPORT_FAMILIES)
        self.assertEqual(
            list(importer.STEP4_IMPORT_FAMILIES),
            [item.spec.family for item in outcome.prepared_tables],
        )
        self.assertTrue(outcome.validation_result.is_valid)
        self.assertEqual(
            list(importer.STEP4_IMPORT_FAMILIES),
            [table.family for table in service.save_calls[0]],
        )
        self.assertEqual(
            list(importer.STEP4_IMPORT_FAMILIES),
            service.live_fills,
        )


    def test_step5_profile_saves_exactly_five_tables_and_excludes_learnsets(self):
        expected = ("species_forms", "moves", "display_names", "move_presentations", "runtime_scenario")
        self.assertEqual(expected, importer.STEP5_IMPORT_FAMILIES)
        self.assertIn("move_learnsets", importer.TABLE_SPECS)
        self.assertNotIn("move_learnsets", expected)
        with mock.patch.dict(importer.os.environ, {"C10B_IMPORT_PROFILE": "step5"}):
            self.assertEqual(expected, importer.selected_import_families())
        service = FakeTableService()
        outcome = self.run_import(service, expected)
        self.assertTrue(outcome.validation_result.is_valid)
        self.assertEqual(list(expected), service.live_fills)
        self.assertEqual(1, len(service.save_calls))
        self.assertEqual(list(expected), [table.family for table in service.save_calls[0]])
        for family in ("species_forms", "display_names"):
            names = service.get_row_names(service.tables[importer.TABLE_SPECS[family].asset_path])
            self.assertEqual(SOURCE_COUNTS[family], len(names))
            self.assertNotIn("species.espathra", names)

    def test_dex_part1_profile_saves_only_three_catalog_tables(self):
        expected = ("species_forms", "abilities", "display_names")
        self.assertEqual(expected, importer.DEX_PART1_IMPORT_FAMILIES)
        with mock.patch.dict(importer.os.environ, {"C10B_IMPORT_PROFILE": "dex_part1"}):
            self.assertEqual(expected, importer.selected_import_families())
        service = FakeTableService()
        outcome = self.run_import(service, expected)
        self.assertTrue(outcome.validation_result.is_valid)
        self.assertEqual(list(expected), service.live_fills)
        self.assertEqual(1, len(service.save_calls))
        self.assertEqual(list(expected), [table.family for table in service.save_calls[0]])
        for family, count in (("species_forms", SOURCE_COUNTS["species_forms"]), ("abilities", SOURCE_COUNTS["abilities"]), ("display_names", SOURCE_COUNTS["display_names"])):
            path = importer.TABLE_SPECS[family].asset_path
            self.assertEqual(count, len(service.get_row_names(service.tables[path])))

    def test_dex_part2_damage_profile_writes_only_two_tables(self):
        expected = ("moves", "move_presentations")
        self.assertEqual(expected, importer.DEX_PART2_DAMAGE_IMPORT_FAMILIES)
        with mock.patch.dict(importer.os.environ, {"C10B_IMPORT_PROFILE": "dex_part2_damage"}):
            self.assertEqual(expected, importer.selected_import_families())
        service = FakeTableService()
        outcome = self.run_import(service, expected)
        self.assertTrue(outcome.validation_result.is_valid)
        self.assertEqual(list(expected), service.live_fills)
        self.assertEqual(1, len(service.save_calls))
        self.assertEqual(list(expected), [table.family for table in service.save_calls[0]])
        for family, count in (("moves", SOURCE_COUNTS["moves"]), ("move_presentations", SOURCE_COUNTS["move_presentations"])):
            path = importer.TABLE_SPECS[family].asset_path
            self.assertEqual(count, len(service.get_row_names(service.tables[path])))
        for family in set(importer.IMPORTABLE_FAMILIES) - set(expected):
            path = importer.TABLE_SPECS[family].asset_path
            self.assertEqual(service.original_rows[path], service.tables[path].rows)

    def test_saved_presentation_text_decodes_exact_source_text(self):
        source = "The user’s mouth.\r\nA second line."
        encoded = json.dumps(source.replace("\r", "\\r").replace("\n", "\\n"), ensure_ascii=False)
        exported = f'NSLOCTEXT("DT_InitialBattleMovePresentations [GUID]", "Move.DragonPulse_ShortDescription", {encoded})'
        self.assertEqual(source, importer._decode_exported_text(exported))
        owner_text = "The user's Speed."
        encoded_owner_text = json.dumps(owner_text).replace("'", "\\'")
        exported_owner_text = (
            'NSLOCTEXT("DT_InitialBattleMovePresentations [GUID]", '
            f'"Move.RapidSpin_ShortDescription", {encoded_owner_text})'
        )
        self.assertEqual(owner_text, importer._decode_exported_text(exported_owner_text))
        with self.assertRaisesRegex(RuntimeError, "unexpected export format"):
            importer._decode_exported_text("Dragon Pulse")

    def test_dex_part2_major_status_secondary_profile_writes_only_two_tables(self):
        families = ("moves", "move_presentations")
        self.assertEqual(families, importer.DEX_PART2_MAJOR_STATUS_SECONDARY_IMPORT_FAMILIES)
        with mock.patch.dict(importer.os.environ, {
            "C10B_IMPORT_PROFILE": "dex_part2_major_status_secondary"
        }):
            self.assertEqual(families, importer.selected_import_families())
        service = FakeTableService()
        outcome = self.run_import(service, families)
        self.assertTrue(outcome.validation_result.is_valid)
        self.assertEqual(list(families), service.live_fills)
        self.assertEqual(1, len(service.save_calls))
        self.assertEqual(list(families), [table.family for table in service.save_calls[0]])
        for family, count in (("moves", SOURCE_COUNTS["moves"]), ("move_presentations", SOURCE_COUNTS["move_presentations"])):
            table = service.tables[importer.TABLE_SPECS[family].asset_path]
            self.assertEqual(count, len(service.get_row_names(table)))
        for family in set(importer.IMPORTABLE_FAMILIES) - set(families):
            path = importer.TABLE_SPECS[family].asset_path
            self.assertEqual(service.original_rows[path], service.tables[path].rows)
        self.assertFalse(importer.validation.validate_import_allowlist(
            ("moves", "move_presentations", "single_battle_move_exclusions")))

    def test_dex_part2_always_hit_priority_profile_writes_only_two_tables(self):
        families = ("moves", "move_presentations")
        self.assertEqual(families, importer.DEX_PART2_ALWAYS_HIT_PRIORITY_IMPORT_FAMILIES)
        with mock.patch.dict(importer.os.environ, {
            "C10B_IMPORT_PROFILE": "dex_part2_always_hit_priority"
        }):
            self.assertEqual(families, importer.selected_import_families())
        service = FakeTableService()
        outcome = self.run_import(service, families)
        self.assertTrue(outcome.validation_result.is_valid)
        self.assertEqual(list(families), service.live_fills)
        self.assertEqual(1, len(service.save_calls))
        self.assertEqual(list(families), [table.family for table in service.save_calls[0]])
        for family, count in (("moves", SOURCE_COUNTS["moves"]), ("move_presentations", SOURCE_COUNTS["move_presentations"])):
            table = service.tables[importer.TABLE_SPECS[family].asset_path]
            self.assertEqual(count, len(service.get_row_names(table)))
        for family in set(importer.IMPORTABLE_FAMILIES) - set(families):
            path = importer.TABLE_SPECS[family].asset_path
            self.assertEqual(service.original_rows[path], service.tables[path].rows)
        self.assertTrue(importer.validation.validate_import_allowlist(
            ("move_presentations", "moves")))

    def test_dex_part2_single_stat_stages_profile_writes_only_two_tables(self):
        families = ("moves", "move_presentations")
        self.assertEqual(families, importer.DEX_PART2_SINGLE_STAT_STAGES_IMPORT_FAMILIES)
        with mock.patch.dict(importer.os.environ, {
            "C10B_IMPORT_PROFILE": "dex_part2_single_stat_stages"
        }):
            self.assertEqual(families, importer.selected_import_families())
        service = FakeTableService()
        outcome = self.run_import(service, families)
        self.assertTrue(outcome.validation_result.is_valid, outcome.validation_result.diagnostics)
        self.assertEqual(list(families), service.live_fills)
        self.assertEqual([list(families)], [
            [table.family for table in saved] for saved in service.save_calls
        ])
        for family, count in (("moves", SOURCE_COUNTS["moves"]), ("move_presentations", SOURCE_COUNTS["move_presentations"])):
            table = service.tables[importer.TABLE_SPECS[family].asset_path]
            self.assertEqual(count, len(service.get_row_names(table)))
        for family in set(importer.IMPORTABLE_FAMILIES) - set(families):
            path = importer.TABLE_SPECS[family].asset_path
            self.assertEqual(service.original_rows[path], service.tables[path].rows)
        self.assertNotIn("single_battle_move_exclusions", families)

    def test_dex_part2_single_stat_stages_two_table_failure_and_restore(self):
        families = importer.DEX_PART2_SINGLE_STAT_STAGES_IMPORT_FAMILIES
        evidence_parent = self.source_directory / "Saved" / "AutomationReports"
        evidence_parent.mkdir(parents=True)
        with mock.patch.object(importer, "GAME_DIRECTORY", self.source_directory), \
             mock.patch.object(importer, "EVIDENCE_PARENT", evidence_parent):
            asset_dir = self.source_directory / "Content" / "Data" / "Battle" / "Initial"
            asset_dir.mkdir(parents=True)
            original_hashes = {}
            for family, spec in importer.TABLE_SPECS.items():
                spec.asset_file.write_bytes(f"baseline:{family}".encode())
                original_hashes[family] = importer._sha256(spec.asset_file)
            for phase, options in (
                ("live-fill", {"live_failure": "move_presentations"}),
                ("save", {"save_failure": True}),
            ):
                with self.subTest(phase=phase):
                    service = FakeEvidenceTableService(**options)
                    root = evidence_parent / f"batch5-{phase}"
                    with self.assertRaises(importer.ImportFailure) as raised:
                        importer.import_with_evidence(service, self.source_directory, families, root)
                    self.assertEqual(phase, raised.exception.phase)
                    self.assertEqual([], service.created_optional)
                    self.assertEqual([], service.deleted_optional)
                    if phase == "save":
                        self.assertTrue((root / "import-baseline-and-backups.json").is_file())
                        importer.restore_binary_backups(root)  # Editor already stopped.
                    else:
                        self.assertEqual([], service.save_calls)
                        for family in families:
                            path = importer.TABLE_SPECS[family].asset_path
                            self.assertEqual(service.original_rows[path], service.tables[path].rows)
                    for family, spec in importer.TABLE_SPECS.items():
                        self.assertEqual(original_hashes[family], importer._sha256(spec.asset_file))

    def test_dex_part2_minimize_paralysis_three_table_profile_and_restoration(self):
        families = ("moves", "move_presentations", "conditions")
        self.assertEqual(families, importer.DEX_PART2_MINIMIZE_PARALYSIS_IMPORT_FAMILIES)
        with mock.patch.dict(importer.os.environ, {
            "C10B_IMPORT_PROFILE": "dex_part2_minimize_paralysis"
        }):
            self.assertEqual(families, importer.selected_import_families())
        self.assertTrue(importer.validation.validate_import_allowlist(families) == ())
        self.assertTrue(importer.validation.validate_import_allowlist(
            families + ("single_battle_move_exclusions",)))
        success = FakeTableService()
        outcome = self.run_import(success, families)
        self.assertTrue(outcome.validation_result.is_valid)
        self.assertEqual(list(families), success.live_fills)
        self.assertEqual([list(families)], [
            [table.family for table in saved] for saved in success.save_calls])
        for family, count in (("moves", SOURCE_COUNTS["moves"]), ("move_presentations", SOURCE_COUNTS["move_presentations"]),
                              ("conditions", SOURCE_COUNTS["conditions"])):
            table = success.tables[importer.TABLE_SPECS[family].asset_path]
            self.assertEqual(count, len(success.get_row_names(table)))
        for family in set(importer.IMPORTABLE_FAMILIES) - set(families):
            path = importer.TABLE_SPECS[family].asset_path
            self.assertEqual(success.original_rows[path], success.tables[path].rows)

        evidence_parent = self.source_directory / "Saved" / "AutomationReports"
        evidence_parent.mkdir(parents=True)
        with mock.patch.object(importer, "GAME_DIRECTORY", self.source_directory), \
             mock.patch.object(importer, "EVIDENCE_PARENT", evidence_parent):
            asset_dir = self.source_directory / "Content" / "Data" / "Battle" / "Initial"
            asset_dir.mkdir(parents=True)
            original_hashes = {}
            for family, spec in importer.TABLE_SPECS.items():
                spec.asset_file.write_bytes(f"baseline:{family}".encode())
                original_hashes[family] = importer._sha256(spec.asset_file)
            for phase, options in (
                ("preflight", {}),
                ("transient", {"transient_failure": "conditions"}),
                ("live-fill", {"live_failure": "conditions"}),
                ("save", {"save_failure": True}),
                ("post-save-verify", {"post_save_corruption": "conditions"}),
            ):
                with self.subTest(phase=phase):
                    service = FakeEvidenceTableService(**options)
                    root = evidence_parent / f"batch6-{phase}"
                    if phase == "preflight":
                        path = self.source_directory / "conditions.json"
                        original = path.read_bytes()
                        path.write_bytes(original + b"!")  # invalid JSON fails preflight
                    try:
                        with self.assertRaises(importer.ImportFailure) as raised:
                            importer.import_with_evidence(
                                service, self.source_directory, families, root)
                    finally:
                        if phase == "preflight":
                            path.write_bytes(original)
                    self.assertEqual(phase, raised.exception.phase)
                    self.assertEqual([], service.created_optional)
                    self.assertEqual([], service.deleted_optional)
                    if phase in {"save", "post-save-verify"}:
                        self.assertEqual(1, len(service.save_calls))
                        manifest = root / "import-baseline-and-backups.json"
                        self.assertTrue(manifest.is_file())
                        self.assertEqual(families, tuple(json.loads(
                            manifest.read_text())["mutableFamilies"]))
                        importer.restore_binary_backups(root)
                    else:
                        self.assertEqual([], service.save_calls)
                    for family, spec in importer.TABLE_SPECS.items():
                        self.assertEqual(original_hashes[family],
                                         importer._sha256(spec.asset_file))

    def test_dex_part2_evasion_spread_stat_stages_exact_two_table_profile(self):
        families = ("moves", "move_presentations")
        self.assertEqual(families, importer.DEX_PART2_EVASION_SPREAD_STAT_STAGES_IMPORT_FAMILIES)
        with mock.patch.dict(importer.os.environ, {
            "C10B_IMPORT_PROFILE": "dex_part2_evasion_spread_stat_stages"
        }):
            self.assertEqual(families, importer.selected_import_families())
        self.assertEqual((), importer.validation.validate_import_allowlist(families))
        self.assertNotIn("conditions", families)
        service = FakeTableService()
        outcome = self.run_import(service, families)
        self.assertTrue(outcome.validation_result.is_valid, outcome.validation_result.diagnostics)
        self.assertEqual(list(families), service.live_fills)
        self.assertEqual([list(families)], [[table.family for table in saved]
                                            for saved in service.save_calls])
        for family, count in (("moves", SOURCE_COUNTS["moves"]), ("move_presentations", SOURCE_COUNTS["move_presentations"])):
            table = service.tables[importer.TABLE_SPECS[family].asset_path]
            self.assertEqual(count, len(service.get_row_names(table)))
        for family in set(importer.IMPORTABLE_FAMILIES) - set(families):
            path = importer.TABLE_SPECS[family].asset_path
            self.assertEqual(service.original_rows[path], service.tables[path].rows)

    def test_dex_part2_self_heal_exact_two_table_profile(self):
        families = ("moves", "move_presentations")
        self.assertEqual(families, importer.DEX_PART2_SELF_HEAL_IMPORT_FAMILIES)
        with mock.patch.dict(importer.os.environ, {
            "C10B_IMPORT_PROFILE": "dex_part2_self_heal"
        }):
            self.assertEqual(families, importer.selected_import_families())
        self.assertEqual((), importer.validation.validate_import_allowlist(families))
        self.assertTrue(importer.validation.validate_import_allowlist(
            ("moves", "move_presentations", "abilities")))
        service = FakeTableService()
        outcome = self.run_import(service, families)
        self.assertTrue(outcome.validation_result.is_valid, outcome.validation_result.diagnostics)
        self.assertEqual(list(families), service.live_fills)
        self.assertEqual([list(families)], [[table.family for table in saved]
                                            for saved in service.save_calls])
        for family, count in (("moves", SOURCE_COUNTS["moves"]), ("move_presentations", SOURCE_COUNTS["move_presentations"])):
            table = service.tables[importer.TABLE_SPECS[family].asset_path]
            self.assertEqual(count, len(service.get_row_names(table)))
        for family in set(importer.IMPORTABLE_FAMILIES) - set(families):
            path = importer.TABLE_SPECS[family].asset_path
            self.assertEqual(service.original_rows[path], service.tables[path].rows)

    def test_dex_part2_self_heal_rollback_boundaries(self):
        families = importer.DEX_PART2_SELF_HEAL_IMPORT_FAMILIES
        evidence_parent = self.source_directory / "Saved" / "AutomationReports"
        evidence_parent.mkdir(parents=True)
        with mock.patch.object(importer, "GAME_DIRECTORY", self.source_directory), \
             mock.patch.object(importer, "EVIDENCE_PARENT", evidence_parent):
            asset_dir = self.source_directory / "Content" / "Data" / "Battle" / "Initial"
            asset_dir.mkdir(parents=True)
            original_hashes = {}
            for family, spec in importer.TABLE_SPECS.items():
                spec.asset_file.write_bytes(f"baseline:{family}".encode())
                original_hashes[family] = importer._sha256(spec.asset_file)
            for phase, options in (
                ("preflight", {}),
                ("transient", {"transient_failure": "moves"}),
                ("live-fill", {"live_failure": "move_presentations"}),
                ("save", {"save_failure": True}),
                ("post-save-verify", {"post_save_corruption": "moves"}),
            ):
                with self.subTest(phase=phase):
                    service = FakeEvidenceTableService(**options)
                    root = evidence_parent / f"batch8-{phase}"
                    if phase == "preflight":
                        path = self.source_directory / "moves.json"
                        original = path.read_bytes()
                        path.write_bytes(original + b"!")  # invalid JSON fails preflight
                    try:
                        with self.assertRaises(importer.ImportFailure) as raised:
                            importer.import_with_evidence(
                                service, self.source_directory, families, root)
                    finally:
                        if phase == "preflight":
                            path.write_bytes(original)
                    self.assertEqual(phase, raised.exception.phase)
                    self.assertEqual([], service.created_optional)
                    self.assertEqual([], service.deleted_optional)
                    if phase in {"preflight", "transient", "live-fill"}:
                        self.assertEqual([], service.save_calls)
                    else:
                        manifest = json.loads((root / "import-baseline-and-backups.json")
                                              .read_text(encoding="utf-8"))
                        self.assertEqual(list(families), manifest["mutableFamilies"])
                        self.assertEqual([], manifest["createdAssets"])
                        self.assertEqual(1, len(service.save_calls))
                        for family in families:
                            backup = root / "asset-backups" / importer.TABLE_SPECS[family].asset_file.name
                            self.assertEqual(original_hashes[family], importer._sha256(backup))
                        importer.restore_binary_backups(root)
                    for family, spec in importer.TABLE_SPECS.items():
                        self.assertEqual(original_hashes[family], importer._sha256(spec.asset_file))
                        if family in importer.IMPORTABLE_FAMILIES and family not in families:
                            self.assertEqual(service.original_rows[spec.asset_path],
                                             service.tables[spec.asset_path].rows)

    def test_dex_part2_evasion_spread_stat_stages_rollback_boundaries(self):
        families = importer.DEX_PART2_EVASION_SPREAD_STAT_STAGES_IMPORT_FAMILIES
        evidence_parent = self.source_directory / "Saved" / "AutomationReports"
        evidence_parent.mkdir(parents=True)
        with mock.patch.object(importer, "GAME_DIRECTORY", self.source_directory), \
             mock.patch.object(importer, "EVIDENCE_PARENT", evidence_parent):
            asset_dir = self.source_directory / "Content" / "Data" / "Battle" / "Initial"
            asset_dir.mkdir(parents=True)
            original_hashes = {}
            for family, spec in importer.TABLE_SPECS.items():
                spec.asset_file.write_bytes(f"baseline:{family}".encode())
                original_hashes[family] = importer._sha256(spec.asset_file)
            for phase, options in (
                ("preflight", {}),
                ("live-fill", {"live_failure": "move_presentations"}),
                ("save", {"save_failure": True}),
                ("post-save-verify", {"post_save_corruption": "moves"}),
            ):
                with self.subTest(phase=phase):
                    service = FakeEvidenceTableService(**options)
                    root = evidence_parent / f"batch7-{phase}"
                    if phase == "preflight":
                        path = self.source_directory / "moves.json"
                        original = path.read_bytes()
                        path.write_bytes(original + b"!")  # invalid JSON fails preflight
                    try:
                        with self.assertRaises(importer.ImportFailure) as raised:
                            importer.import_with_evidence(
                                service, self.source_directory, families, root)
                    finally:
                        if phase == "preflight":
                            path.write_bytes(original)
                    self.assertEqual(phase, raised.exception.phase)
                    self.assertEqual([], service.created_optional)
                    self.assertEqual([], service.deleted_optional)
                    if phase in {"preflight", "live-fill"}:
                        self.assertEqual([], service.save_calls)
                    else:
                        self.assertEqual(1, len(service.save_calls))
                        manifest = json.loads((root / "import-baseline-and-backups.json")
                                              .read_text(encoding="utf-8"))
                        self.assertEqual(list(families), manifest["mutableFamilies"])
                        self.assertEqual([], manifest["createdAssets"])
                        for family in families:
                            backup = root / "asset-backups" / importer.TABLE_SPECS[family].asset_file.name
                            self.assertEqual(original_hashes[family], importer._sha256(backup))
                        importer.restore_binary_backups(root)  # Simulates stopped Editor.
                    for family, spec in importer.TABLE_SPECS.items():
                        self.assertEqual(original_hashes[family],
                                         importer._sha256(spec.asset_file))
                        if family in importer.IMPORTABLE_FAMILIES and family not in families:
                            self.assertEqual(service.original_rows[spec.asset_path],
                                             service.tables[spec.asset_path].rows)

    def test_dex_part2_major_status_secondary_failures_preserve_two_table_baseline(self):
        families = importer.DEX_PART2_MAJOR_STATUS_SECONDARY_IMPORT_FAMILIES
        evidence_parent = self.source_directory / "Saved" / "AutomationReports"
        evidence_parent.mkdir(parents=True)
        with mock.patch.object(importer, "GAME_DIRECTORY", self.source_directory), \
             mock.patch.object(importer, "EVIDENCE_PARENT", evidence_parent):
            asset_dir = self.source_directory / "Content" / "Data" / "Battle" / "Initial"
            asset_dir.mkdir(parents=True)
            original_hashes = {}
            for family, spec in importer.TABLE_SPECS.items():
                spec.asset_file.write_bytes(f"baseline:{family}".encode())
                original_hashes[family] = importer._sha256(spec.asset_file)
            for phase, options in (
                ("preflight", {}),
                ("transient", {"transient_failure": "moves"}),
                ("live-fill", {"live_failure": "move_presentations"}),
                ("save", {"save_failure": True}),
                ("post-save-verify", {"post_save_corruption": "moves"}),
            ):
                with self.subTest(phase=phase):
                    source = self.source_directory
                    service = FakeEvidenceTableService(**options)
                    root = evidence_parent / phase
                    if phase == "preflight":
                        path = source / "moves.json"
                        original = path.read_bytes()
                        path.write_bytes(original + b"!")  # invalid JSON fails preflight
                    try:
                        with self.assertRaises(importer.ImportFailure) as raised:
                            importer.import_with_evidence(service, source, families, root)
                    finally:
                        if phase == "preflight":
                            path.write_bytes(original)
                    self.assertEqual(phase, raised.exception.phase)
                    self.assertEqual([], service.created_optional)
                    self.assertEqual([], service.deleted_optional)
                    if phase in {"preflight", "transient", "live-fill"}:
                        self.assertEqual([], service.save_calls)
                        for family in families:
                            self.assertEqual(original_hashes[family],
                                             importer._sha256(importer.TABLE_SPECS[family].asset_file))
                    else:
                        manifest = root / "import-baseline-and-backups.json"
                        self.assertTrue(manifest.is_file())
                        self.assertEqual([], json.loads(manifest.read_text())["createdAssets"])
                        self.assertEqual(1, len(service.save_calls))
                        for family in families:
                            self.assertNotEqual(original_hashes[family],
                                                importer._sha256(importer.TABLE_SPECS[family].asset_file))
                        importer.restore_binary_backups(root)  # Simulates Editor already stopped.
                        for family in families:
                            self.assertEqual(original_hashes[family],
                                             importer._sha256(importer.TABLE_SPECS[family].asset_file))
                    for family in set(importer.IMPORTABLE_FAMILIES) - set(families):
                        self.assertEqual(original_hashes[family],
                                         importer._sha256(importer.TABLE_SPECS[family].asset_file))

    def test_dex_part2_stat_stage_profile_and_exclusion_rows(self):
        families = ("moves", "move_presentations", "single_battle_move_exclusions")
        self.assertEqual(families, importer.DEX_PART2_STAT_STAGES_IMPORT_FAMILIES)
        with mock.patch.dict(importer.os.environ, {"C10B_IMPORT_PROFILE": "dex_part2_stat_stages"}):
            self.assertEqual(families, importer.selected_import_families())
        service = FakeTableService()
        outcome = self.run_import(service, families)
        self.assertTrue(outcome.validation_result.is_valid)
        self.assertEqual(list(families), service.live_fills)
        self.assertEqual(1, len(service.save_calls))
        self.assertEqual(["Move.AllySwitch"], [
            row["Name"] for row in service.tables[
                importer.TABLE_SPECS["single_battle_move_exclusions"].asset_path
            ].rows
        ])
        self.assertEqual(
            {"Name", "Reason"},
            set(service.tables[
                importer.TABLE_SPECS["single_battle_move_exclusions"].asset_path
            ].rows[0]),
        )
        self.assertFalse(importer.validation.validate_import_allowlist(families))
        self.assertTrue(importer.validation.validate_import_allowlist(
            ("moves", "single_battle_move_exclusions")))

    def test_dex_part2_stat_stage_failures_and_post_exit_binary_restore(self):
        families = importer.DEX_PART2_STAT_STAGES_IMPORT_FAMILIES
        for family in families:
            for phase in ("transient", "live"):
                with self.subTest(family=family, phase=phase):
                    service = FakeTableService(**{phase + "_failure": family})
                    with self.assertRaises(importer.ImportFailure):
                        self.run_import(service, families)
                    self.assertEqual([], service.save_calls)
                    self.assertEqual([] if phase == "transient" else list(families), service.restore_fills)
        for options in [{"save_failure": True}] + [
            {"post_save_corruption": family} for family in families
        ]:
            with self.subTest(options=options):
                service = FakeTableService(**options)
                with self.assertRaises(importer.SaveFailure):
                    self.run_import(service, families)
                self.assertEqual(1, len(service.save_calls))
        backup_directory = self.source_directory / "asset-backups"
        backup_directory.mkdir()
        expected, targets = {}, {}
        for family in families:
            target = self.source_directory / f"{family}.uasset"
            backup = backup_directory / target.name
            backup.write_bytes(f"original:{family}".encode())
            target.write_bytes(b"partially saved")
            expected[family] = {"sha256": importer._sha256(backup)}
            targets[family] = target
        importer._restore_verified_binary_files(
            backup_directory, expected, targets, families,
            ("single_battle_move_exclusions",))
        for family in ("moves", "move_presentations"):
            self.assertEqual(expected[family]["sha256"], importer._sha256(targets[family]))
        self.assertFalse(targets["single_battle_move_exclusions"].exists())
        with self.assertRaisesRegex(RuntimeError, "Only approved"):
            importer._restore_verified_binary_files(
                backup_directory, expected, targets, families, ("abilities",))

    def test_new_exclusion_table_creation_failure_and_post_exit_restore(self):
        families = importer.DEX_PART2_STAT_STAGES_IMPORT_FAMILIES
        evidence_parent = self.source_directory / "Saved" / "AutomationReports"
        evidence_parent.mkdir(parents=True)
        baseline_hashes = {}
        with mock.patch.object(importer, "GAME_DIRECTORY", self.source_directory), \
             mock.patch.object(importer, "EVIDENCE_PARENT", evidence_parent):
            asset_dir = self.source_directory / "Content" / "Data" / "Battle" / "Initial"
            asset_dir.mkdir(parents=True)
            for family, spec in importer.TABLE_SPECS.items():
                if family != "single_battle_move_exclusions":
                    spec.asset_file.write_bytes(f"original:{family}".encode())
                    baseline_hashes[family] = importer._sha256(spec.asset_file)
            for phase, options in (
                ("preflight", {}),
                ("transient", {"transient_failure": "single_battle_move_exclusions"}),
                ("live-fill", {"live_failure": "single_battle_move_exclusions"}),
                ("save", {"save_failure": True}),
                ("post-save-verify", {"post_save_corruption": "moves"}),
            ):
                with self.subTest(phase=phase):
                    source = self.source_directory
                    service = FakeEvidenceTableService(**options)
                    service.tables.pop(
                        importer.TABLE_SPECS["single_battle_move_exclusions"].asset_path)
                    root = evidence_parent / phase
                    if phase == "preflight":
                        moves_path = source / "moves.json"
                        original = moves_path.read_bytes()
                        moves_path.write_bytes(original + b"!")  # invalid JSON fails preflight
                    try:
                        with self.assertRaises(importer.ImportFailure) as raised:
                            importer.import_with_evidence(service, source, families, root)
                    finally:
                        if phase == "preflight":
                            moves_path.write_bytes(original)
                    self.assertEqual(phase, raised.exception.phase)
                    exclusion = importer.TABLE_SPECS["single_battle_move_exclusions"]
                    if phase in {"preflight", "transient"}:
                        self.assertEqual([], service.created_optional)
                        self.assertFalse(exclusion.asset_file.exists())
                        continue
                    self.assertEqual(["single_battle_move_exclusions"], service.created_optional)
                    manifest_path = root / "import-baseline-and-backups.json"
                    self.assertTrue(manifest_path.is_file())
                    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
                    self.assertEqual(["single_battle_move_exclusions"], manifest["createdAssets"])
                    if phase == "live-fill":
                        self.assertEqual(["single_battle_move_exclusions"], service.deleted_optional)
                        self.assertFalse(exclusion.asset_file.exists())
                    else:
                        self.assertEqual([], service.deleted_optional)
                        self.assertTrue(exclusion.asset_file.exists())
                        importer.restore_binary_backups(root)  # Simulated stopped Editor.
                        self.assertFalse(exclusion.asset_file.exists())
                        for family in ("moves", "move_presentations"):
                            self.assertEqual(
                                baseline_hashes[family],
                                importer._sha256(importer.TABLE_SPECS[family].asset_file))
                    for family, baseline_hash in baseline_hashes.items():
                        self.assertEqual(
                            baseline_hash,
                            importer._sha256(importer.TABLE_SPECS[family].asset_file))

    def test_missing_baseline_is_rejected_for_non_optional_family(self):
        families = importer.DEX_PART2_STAT_STAGES_IMPORT_FAMILIES
        evidence_parent = self.source_directory / "Saved" / "AutomationReports"
        evidence_parent.mkdir(parents=True)
        with mock.patch.object(importer, "GAME_DIRECTORY", self.source_directory), \
             mock.patch.object(importer, "EVIDENCE_PARENT", evidence_parent):
            asset_dir = self.source_directory / "Content" / "Data" / "Battle" / "Initial"
            asset_dir.mkdir(parents=True)
            for family, spec in importer.TABLE_SPECS.items():
                if family not in {"single_battle_move_exclusions", "abilities"}:
                    spec.asset_file.write_bytes(f"original:{family}".encode())
            service = FakeEvidenceTableService()
            service.tables.pop(
                importer.TABLE_SPECS["single_battle_move_exclusions"].asset_path)
            with self.assertRaisesRegex(RuntimeError, "Missing source or asset for abilities"):
                importer.import_with_evidence(
                    service, self.source_directory, families,
                    evidence_parent / "missing-abilities")
            self.assertFalse(importer.TABLE_SPECS[
                "single_battle_move_exclusions"].asset_file.exists())

    def test_dex_part2_damage_failure_paths_restore_both_tables(self):
        families = importer.DEX_PART2_DAMAGE_IMPORT_FAMILIES
        for family in families:
            for phase in ("transient", "live"):
                with self.subTest(family=family, phase=phase):
                    service = FakeTableService(**{phase + "_failure": family})
                    with self.assertRaises(importer.ImportFailure):
                        self.run_import(service, families)
                    self.assertEqual([], service.save_calls)
                    if phase == "transient":
                        self.assertEqual([], service.production_loads)
                    else:
                        self.assertEqual(list(families), service.restore_fills)
                    for path, rows in service.original_rows.items():
                        self.assertEqual(rows, service.tables[path].rows)
        for options in [{"save_failure": True}] + [
            {"post_save_corruption": family} for family in families
        ]:
            with self.subTest(options=options):
                service = FakeTableService(**options)
                with self.assertRaises(importer.SaveFailure):
                    self.run_import(service, families)
                self.assertEqual(1, len(service.save_calls))

    def test_debug_learnsets_profile_imports_only_cooked_learnsets(self):
        expected = ("move_learnsets",)
        self.assertEqual(expected, importer.DEBUG_LEARNSETS_IMPORT_FAMILIES)
        with mock.patch.dict(importer.os.environ, {"C10B_IMPORT_PROFILE": "debug_learnsets"}):
            self.assertEqual(expected, importer.selected_import_families())
        service = FakeTableService()
        outcome = self.run_import(service, expected)
        self.assertTrue(outcome.validation_result.is_valid)
        self.assertEqual(["move_learnsets"], service.live_fills)
        self.assertEqual(1, len(service.save_calls))
        self.assertEqual(SOURCE_COUNTS["move_learnsets"], len(service.get_row_names(
            service.tables[importer.TABLE_SPECS["move_learnsets"].asset_path])))

    def test_held_items_profile_imports_only_the_item_table(self):
        expected = ("items",)
        with mock.patch.dict(importer.os.environ, {"C10B_IMPORT_PROFILE": "held_items"}):
            self.assertEqual(expected, importer.selected_import_families())
        service = FakeTableService()
        self.assertTrue(self.run_import(service, expected).validation_result.is_valid)
        self.assertEqual(["items"], service.live_fills)
        self.assertEqual(1, len(service.save_calls))

    def test_debug_learnsets_failed_live_fill_restores_the_table(self):
        service = FakeTableService(live_failure="move_learnsets")
        with self.assertRaises(importer.ImportFailure):
            self.run_import(service, importer.DEBUG_LEARNSETS_IMPORT_FAMILIES)
        self.assertEqual([], service.save_calls)
        self.assertEqual(["move_learnsets"], service.restore_fills)
        path = importer.TABLE_SPECS["move_learnsets"].asset_path
        self.assertEqual(service.original_rows[path], service.tables[path].rows)

    def test_step5_preparation_and_live_fill_failures_are_atomic(self):
        families = importer.STEP5_IMPORT_FAMILIES
        for family in families:
            for phase in ("transient", "live"):
                with self.subTest(family=family, phase=phase):
                    service = FakeTableService(**{phase + "_failure": family})
                    with self.assertRaises(importer.ImportFailure):
                        self.run_import(service, families)
                    self.assertEqual([], service.save_calls)
                    if phase == "transient":
                        self.assertEqual([], service.production_loads)
                    else:
                        self.assertEqual(list(families), service.restore_fills)
                    for path, rows in service.original_rows.items():
                        self.assertEqual(rows, service.tables[path].rows)
                        self.assertEqual(service.original_settings[path], service.tables[path].settings)

    def test_step5_save_and_post_save_failures_require_full_binary_restore(self):
        families = importer.STEP5_IMPORT_FAMILIES
        for options in [{"save_failure": True}] + [{"post_save_corruption": family} for family in families]:
            with self.subTest(options=options):
                service = FakeTableService(**options)
                with self.assertRaises(importer.SaveFailure):
                    self.run_import(service, families)
                self.assertEqual(1, len(service.save_calls))
                self.assertEqual(list(families), [t.family for t in service.save_calls[0]])
        root = self.source_directory
        backup_directory = root / "asset-backups"
        backup_directory.mkdir()
        expected, targets = {}, {}
        for family in families:
            target = root / f"{family}.uasset"
            backup = backup_directory / target.name
            backup.write_bytes(f"original:{family}".encode())
            target.write_bytes(b"partially saved")
            expected[family] = {"sha256": importer._sha256(backup)}
            targets[family] = target
        importer._restore_verified_binary_files(backup_directory, expected, targets, families)
        for family, target in targets.items():
            self.assertEqual(expected[family]["sha256"], importer._sha256(target))


    def test_defined_move_presentations_profile_and_rollback(self):
        families = importer.DEFINED_MOVE_PRESENTATIONS_IMPORT_FAMILIES
        self.assertEqual(("move_presentations",), families)
        with mock.patch.dict(importer.os.environ, {
            "C10B_IMPORT_PROFILE": "defined_move_presentations"
        }):
            self.assertEqual(families, importer.selected_import_families())
        self.assertEqual((), importer.validation.validate_import_allowlist(families))
        service = FakeTableService()
        outcome = self.run_import(service, families)
        self.assertTrue(outcome.validation_result.is_valid,
                        outcome.validation_result.diagnostics)
        self.assertEqual(["move_presentations"], service.live_fills)
        self.assertEqual(
            [["move_presentations"]],
            [[table.family for table in saved] for saved in service.save_calls],
        )
        table = service.tables[importer.TABLE_SPECS["move_presentations"].asset_path]
        self.assertEqual(SOURCE_COUNTS["move_presentations"], len(service.get_row_names(table)))
        for family in set(importer.IMPORTABLE_FAMILIES) - set(families):
            path = importer.TABLE_SPECS[family].asset_path
            self.assertEqual(service.original_rows[path], service.tables[path].rows)

        evidence_parent = self.source_directory / "Saved" / "AutomationReports"
        evidence_parent.mkdir(parents=True)
        with mock.patch.object(importer, "GAME_DIRECTORY", self.source_directory), \
             mock.patch.object(importer, "EVIDENCE_PARENT", evidence_parent):
            asset_dir = self.source_directory / "Content" / "Data" / "Battle" / "Initial"
            asset_dir.mkdir(parents=True)
            for family, spec in importer.TABLE_SPECS.items():
                spec.asset_file.write_bytes(f"baseline:{family}".encode())
            target = importer.TABLE_SPECS["move_presentations"].asset_file
            baseline_hash = importer._sha256(target)
            for phase, options in (
                ("transient", {"transient_failure": "move_presentations"}),
                ("live-fill", {"live_failure": "move_presentations"}),
                ("save", {"save_failure": True}),
                ("post-save-verify", {"post_save_corruption": "move_presentations"}),
            ):
                with self.subTest(phase=phase):
                    root = evidence_parent / f"defined-presentations-{phase}"
                    failing_service = FakeEvidenceTableService(**options)
                    with self.assertRaises(importer.ImportFailure) as raised:
                        importer.import_with_evidence(
                            failing_service, self.source_directory, families, root
                        )
                    self.assertEqual(phase, raised.exception.phase)
                    if phase in {"save", "post-save-verify"}:
                        manifest = json.loads(
                            (root / "import-baseline-and-backups.json").read_text(
                                encoding="utf-8"
                            )
                        )
                        self.assertEqual(["move_presentations"],
                                         manifest["mutableFamilies"])
                        backup = root / "asset-backups" / target.name
                        self.assertEqual(baseline_hash, importer._sha256(backup))
                        importer.restore_binary_backups(root)
                        self.assertEqual(baseline_hash, importer._sha256(target))
                    else:
                        self.assertEqual(baseline_hash, importer._sha256(target))


if __name__ == "__main__":
    unittest.main()
