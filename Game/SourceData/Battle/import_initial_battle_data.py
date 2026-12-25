"""Transactional DataTable importer for the approved Battle source bundle.

The module is importable by ordinary CPython because Unreal is loaded only by
the command entry point. Host-side tests exercise the coordinator with a fake
service; the live commandlet uses :class:`UnrealTableService`.
"""

from __future__ import annotations

import hashlib
import json
import os
import re
import shutil
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Callable, Mapping, Protocol, Sequence

MODULE_DIRECTORY = Path(__file__).resolve().parent
if str(MODULE_DIRECTORY) not in sys.path:
    sys.path.insert(0, str(MODULE_DIRECTORY))

import battle_source_validation as validation


SOURCE_DIRECTORY = Path(__file__).resolve().parent / "Initial"
GAME_DIRECTORY = Path(__file__).resolve().parents[2]
ASSET_DIRECTORY = "/Game/Data/Battle/Initial"
EVIDENCE_PARENT = GAME_DIRECTORY / "Saved" / "AutomationReports"


@dataclass(frozen=True)
class TableSpec:
    family: str
    file_name: str
    asset_name: str
    struct_path: str

    @property
    def asset_path(self) -> str:
        return f"{ASSET_DIRECTORY}/{self.asset_name}"

    @property
    def asset_file(self) -> Path:
        return (
            GAME_DIRECTORY
            / "Content"
            / "Data"
            / "Battle"
            / "Initial"
            / f"{self.asset_name}.uasset"
        )


TABLE_SPECS = {
    spec.family: spec
    for spec in (
        TableSpec("species_forms", "species_forms.json", "DT_InitialBattleSpeciesForms", "/Script/PokemonSolarus.BattleSpeciesFormTableRow"),
        TableSpec("natures", "natures.json", "DT_InitialBattleNatures", "/Script/PokemonSolarus.BattleNatureTableRow"),
        TableSpec("moves", "moves.json", "DT_InitialBattleMoves", "/Script/PokemonSolarus.BattleMoveTableRow"),
        TableSpec("abilities", "abilities.json", "DT_InitialBattleAbilities", "/Script/PokemonSolarus.BattleAbilityTableRow"),
        TableSpec("items", "items.json", "DT_InitialBattleItems", "/Script/PokemonSolarus.BattleItemTableRow"),
        TableSpec("conditions", "conditions.json", "DT_InitialBattleConditions", "/Script/PokemonSolarus.BattleConditionTableRow"),
        TableSpec("type_chart", "type_chart.json", "DT_InitialBattleTypeChart", "/Script/PokemonSolarus.BattleTypeChartTableRow"),
        TableSpec("display_names", "display_names.json", "DT_InitialBattleDisplayNames", "/Script/PokemonSolarus.BattleDisplayNameTableRow"),
        TableSpec("move_presentations", "move_presentations.json", "DT_InitialBattleMovePresentations", "/Script/PokemonSolarus.BattleMovePresentationTableRow"),
        TableSpec("item_presentations", "item_presentations.json", "DT_InitialBattleItemPresentations", "/Script/PokemonSolarus.BattleItemPresentationTableRow"),
        TableSpec("runtime_scenario", "runtime_scenario.json", "DT_BattleRuntimeScenario", "/Script/PokemonSolarus.BattleRuntimeScenarioTableRow"),
        TableSpec("move_learnsets", "move_learnsets.json", "DT_BattleMoveLearnsets", "/Script/PokemonSolarus.BattleMoveLearnsetTableRow"),
        TableSpec("single_battle_move_exclusions", "single_battle_move_exclusions.json", "DT_SingleBattleMoveExclusions", "/Script/PokemonSolarus.BattleSingleBattleMoveExclusionTableRow"),
    )
}
APPROVED_IMPORT_FAMILIES = validation.MUTABLE_FAMILIES
STEP1_IMPORT_FAMILIES = validation.STEP1_IMPORT_FAMILIES
STEP3_IMPORT_FAMILIES = validation.STEP3_IMPORT_FAMILIES
STEP4_IMPORT_FAMILIES = validation.STEP4_IMPORT_FAMILIES
STEP5_IMPORT_FAMILIES = validation.STEP5_IMPORT_FAMILIES
DEX_PART2_DAMAGE_IMPORT_FAMILIES = validation.DEX_PART2_DAMAGE_IMPORT_FAMILIES
DEX_PART2_STAT_STAGES_IMPORT_FAMILIES = validation.DEX_PART2_STAT_STAGES_IMPORT_FAMILIES
DEX_PART2_MAJOR_STATUS_SECONDARY_IMPORT_FAMILIES = validation.DEX_PART2_MAJOR_STATUS_SECONDARY_IMPORT_FAMILIES
DEX_PART2_ALWAYS_HIT_PRIORITY_IMPORT_FAMILIES = validation.DEX_PART2_ALWAYS_HIT_PRIORITY_IMPORT_FAMILIES
DEX_PART2_SINGLE_STAT_STAGES_IMPORT_FAMILIES = validation.DEX_PART2_SINGLE_STAT_STAGES_IMPORT_FAMILIES
DEX_PART2_MINIMIZE_PARALYSIS_IMPORT_FAMILIES = validation.DEX_PART2_MINIMIZE_PARALYSIS_IMPORT_FAMILIES
DEX_PART2_EVASION_SPREAD_STAT_STAGES_IMPORT_FAMILIES = validation.DEX_PART2_EVASION_SPREAD_STAT_STAGES_IMPORT_FAMILIES
DEX_PART2_SELF_HEAL_IMPORT_FAMILIES = validation.DEX_PART2_SELF_HEAL_IMPORT_FAMILIES
DEX_PART2_DIRECT_DAMAGE_IMPORT_FAMILIES = validation.DEX_PART2_DIRECT_DAMAGE_IMPORT_FAMILIES
DEX_PART2_FLINCH_MULTI_HIT_IMPORT_FAMILIES = validation.DEX_PART2_FLINCH_MULTI_HIT_IMPORT_FAMILIES
DEX_PART2_SECONDARY_STATUS_IMPORT_FAMILIES = validation.DEX_PART2_SECONDARY_STATUS_IMPORT_FAMILIES
DEX_PART2_HIGH_CRITICAL_IMPORT_FAMILIES = validation.DEX_PART2_HIGH_CRITICAL_IMPORT_FAMILIES
DEX_PART2_SPREAD_SECONDARY_IMPORT_FAMILIES = validation.DEX_PART2_SPREAD_SECONDARY_IMPORT_FAMILIES
DEX_PART2_DESCRIPTOR_REUSE_IMPORT_FAMILIES = validation.DEX_PART2_DESCRIPTOR_REUSE_IMPORT_FAMILIES
DEX_PART2_EXISTING_SHAPES_IMPORT_FAMILIES = validation.DEX_PART2_EXISTING_SHAPES_IMPORT_FAMILIES
DEX_PART2_TARGET_EFFECTS_IMPORT_FAMILIES = validation.DEX_PART2_TARGET_EFFECTS_IMPORT_FAMILIES
DEX_PART2_FOCUS_ENERGY_IMPORT_FAMILIES = validation.DEX_PART2_FOCUS_ENERGY_IMPORT_FAMILIES
DEX_PART2_SELF_KO_IMPORT_FAMILIES = validation.DEX_PART2_SELF_KO_IMPORT_FAMILIES
DEX_PART2_RAMPAGE_IMPORT_FAMILIES = validation.DEX_PART2_RAMPAGE_IMPORT_FAMILIES
DEFINED_MOVE_PRESENTATIONS_IMPORT_FAMILIES = validation.DEFINED_MOVE_PRESENTATIONS_IMPORT_FAMILIES
DEX_PART1_IMPORT_FAMILIES = validation.DEX_PART1_IMPORT_FAMILIES
DEBUG_LEARNSETS_IMPORT_FAMILIES = validation.DEBUG_LEARNSETS_IMPORT_FAMILIES
HELD_ITEMS_IMPORT_FAMILIES = validation.HELD_ITEMS_IMPORT_FAMILIES
IMPORTABLE_FAMILIES = validation.IMPORTABLE_FAMILIES
VALIDATE_ONLY_FAMILIES = validation.VALIDATE_ONLY_FAMILIES
IMPORT_SETTINGS = {
    "import_key_field": "Name",
    "ignore_extra_fields": False,
    "ignore_missing_fields": False,
    "preserve_existing_values": False,
}


class TableService(Protocol):
    def resolve_row_struct(self, object_path: str) -> Any: ...
    def create_transient_table(self) -> Any: ...
    def load_production_table(self, asset_path: str) -> Any: ...
    def fill_from_json(self, table: Any, text: str, row_struct: Any) -> bool: ...
    def export_to_json(self, table: Any) -> str: ...
    def get_row_names(self, table: Any) -> set[str]: ...
    def get_row_struct(self, table: Any) -> Any: ...
    def get_import_settings(self, table: Any) -> Mapping[str, Any]: ...
    def set_import_settings(self, table: Any, settings: Mapping[str, Any]) -> None: ...
    def save_loaded_assets(self, tables: Sequence[Any]) -> bool: ...


class ImportFailure(RuntimeError):
    def __init__(self, family: str, table: str, phase: str, message: str):
        self.family = family
        self.table = table
        self.phase = phase
        super().__init__(f"[{phase}] family={family} table={table}: {message}")


class SaveFailure(ImportFailure):
    """The Unreal process must stop; restore binary backups after it exits."""


@dataclass(frozen=True)
class PreparedTable:
    spec: TableSpec
    text: str
    expected_names: frozenset[str]
    row_struct: Any


@dataclass(frozen=True)
class LiveSnapshot:
    prepared: PreparedTable
    table: Any
    json_text: str
    import_settings: Mapping[str, Any]


@dataclass(frozen=True)
class ImportOutcome:
    validation_result: validation.ValidationResult
    prepared_tables: tuple[PreparedTable, ...]


def _sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest().upper()


def _expected_names(document: object) -> frozenset[str]:
    if not isinstance(document, list):
        return frozenset()
    return frozenset(
        str(row["Name"]).casefold()
        for row in document
        if isinstance(row, dict) and isinstance(row.get("Name"), str)
    )


def _load_validated_bundle(
    source_directory: Path,
    import_families: Sequence[str],
) -> tuple[validation.ValidationResult, dict[str, object], dict[str, bytes]]:
    documents, raw_documents, load_diagnostics = validation.load_source_documents(
        source_directory
    )
    result = validation.validate_documents(
        documents, raw_documents, import_families
    )
    diagnostics = tuple(sorted(set(result.diagnostics + load_diagnostics)))
    if diagnostics:
        first = diagnostics[0]
        table = (
            TABLE_SPECS[first.family].asset_name
            if first.family in TABLE_SPECS
            else "none"
        )
        summary = "; ".join(
            f"{item.family}:{item.row}:{item.field}:{item.code}:{item.message}"
            for item in diagnostics
        )
        raise ImportFailure(first.family, table, "preflight", summary)
    for family, digest in result.source_sha256.items():
        current = hashlib.sha256(
            (source_directory / validation.SOURCE_FILES[family]).read_bytes()
        ).hexdigest().upper()
        if current != digest:
            raise ImportFailure(
                family,
                TABLE_SPECS[family].asset_name if family in TABLE_SPECS else "none",
                "preflight",
                "source bytes changed after validation",
            )
    return result, documents, raw_documents


def stage_transient_tables(
    service: TableService,
    documents: Mapping[str, object],
    raw_documents: Mapping[str, bytes],
    import_families: Sequence[str],
) -> list[PreparedTable]:
    prepared: list[PreparedTable] = []
    for family in import_families:
        spec = TABLE_SPECS[family]
        try:
            row_struct = service.resolve_row_struct(spec.struct_path)
            if row_struct is None:
                raise RuntimeError("reflected row struct did not resolve")
            table = service.create_transient_table()
            service.set_import_settings(table, IMPORT_SETTINGS)
            text = raw_documents[family].decode("utf-8")
            if not service.fill_from_json(table, text, row_struct):
                raise RuntimeError(
                    "transient fill_from_json_string returned false"
                )
            expected_names = _expected_names(documents[family])
            actual_names = service.get_row_names(table)
            if actual_names != expected_names:
                raise RuntimeError(
                    "row-name mismatch; "
                    f"expected {sorted(expected_names)}, got {sorted(actual_names)}"
                )
            if service.get_row_struct(table) != row_struct:
                raise RuntimeError("transient table has the wrong row struct")
        except Exception as error:
            if isinstance(error, ImportFailure):
                raise
            raise ImportFailure(
                family, spec.asset_name, "transient", str(error)
            ) from error
        prepared.append(
            PreparedTable(spec, text, expected_names, row_struct)
        )
    return prepared


def _snapshot_live_tables(
    service: TableService,
    prepared_tables: Sequence[PreparedTable],
) -> list[LiveSnapshot]:
    snapshots: list[LiveSnapshot] = []
    for prepared in prepared_tables:
        spec = prepared.spec
        try:
            table = service.load_production_table(spec.asset_path)
            if table is None:
                raise RuntimeError(
                    "approved production Data Table does not exist"
                )
            if service.get_row_struct(table) != prepared.row_struct:
                raise RuntimeError(
                    "production Data Table has the wrong row struct"
                )
            snapshots.append(
                LiveSnapshot(
                    prepared,
                    table,
                    service.export_to_json(table),
                    dict(service.get_import_settings(table)),
                )
            )
        except Exception as error:
            raise ImportFailure(
                spec.family, spec.asset_name, "snapshot", str(error)
            ) from error
    return snapshots


def _restore_live_snapshots(
    service: TableService,
    snapshots: Sequence[LiveSnapshot],
) -> list[str]:
    errors: list[str] = []
    for snapshot in snapshots:
        try:
            service.set_import_settings(
                snapshot.table, snapshot.import_settings
            )
            if not service.fill_from_json(
                snapshot.table,
                snapshot.json_text,
                snapshot.prepared.row_struct,
            ):
                raise RuntimeError("snapshot fill returned false")
            if (
                service.get_row_struct(snapshot.table)
                != snapshot.prepared.row_struct
            ):
                raise RuntimeError(
                    "restored table has the wrong row struct"
                )
        except Exception as error:
            errors.append(
                f"{snapshot.prepared.spec.family}/"
                f"{snapshot.prepared.spec.asset_name}: {error}"
            )
    return errors


def import_approved_tables(
    service: TableService,
    source_directory: Path,
    import_families: Sequence[str],
    *,
    before_live_load: Callable[
        [Sequence[PreparedTable], validation.ValidationResult], None
    ]
    | None = None,
    after_live_snapshot: Callable[[Sequence[LiveSnapshot]], None] | None = None,
) -> ImportOutcome:
    """Validate, transient-stage, mutate, and save an explicit allowlist."""
    result, documents, raw_documents = _load_validated_bundle(
        source_directory, import_families
    )
    prepared = stage_transient_tables(
        service, documents, raw_documents, import_families
    )
    if before_live_load:
        before_live_load(prepared, result)
    snapshots = _snapshot_live_tables(service, prepared)
    if after_live_snapshot:
        after_live_snapshot(snapshots)
    try:
        for snapshot in snapshots:
            service.set_import_settings(snapshot.table, IMPORT_SETTINGS)
            if not service.fill_from_json(
                snapshot.table,
                snapshot.prepared.text,
                snapshot.prepared.row_struct,
            ):
                raise ImportFailure(
                    snapshot.prepared.spec.family,
                    snapshot.prepared.spec.asset_name,
                    "live-fill",
                    "fill_from_json_string returned false",
                )
            if (
                service.get_row_names(snapshot.table)
                != snapshot.prepared.expected_names
            ):
                raise ImportFailure(
                    snapshot.prepared.spec.family,
                    snapshot.prepared.spec.asset_name,
                    "live-verify",
                    "row-name verification failed",
                )
            if (
                service.get_row_struct(snapshot.table)
                != snapshot.prepared.row_struct
            ):
                raise ImportFailure(
                    snapshot.prepared.spec.family,
                    snapshot.prepared.spec.asset_name,
                    "live-verify",
                    "row struct changed during import",
                )
    except Exception as error:
        restore_errors = _restore_live_snapshots(service, snapshots)
        if restore_errors:
            raise ImportFailure(
                getattr(error, "family", "bundle"),
                getattr(error, "table", "multiple"),
                "rollback",
                f"{error}; restore failures: {'; '.join(restore_errors)}",
            ) from error
        if isinstance(error, ImportFailure):
            raise
        raise ImportFailure(
            "bundle", "multiple", "live-fill", str(error)
        ) from error

    tables = [snapshot.table for snapshot in snapshots]
    if not service.save_loaded_assets(tables):
        raise SaveFailure(
            "bundle",
            "approved-tables",
            "save",
            "save_loaded_assets returned false; stop Unreal and restore "
            "binary backups",
        )
    for snapshot in snapshots:
        if (
            service.get_row_names(snapshot.table)
            != snapshot.prepared.expected_names
            or service.get_row_struct(snapshot.table)
            != snapshot.prepared.row_struct
        ):
            raise SaveFailure(
                snapshot.prepared.spec.family,
                snapshot.prepared.spec.asset_name,
                "post-save-verify",
                "saved table no longer matches the staged rows; stop "
                "Unreal and restore binary backups",
            )
    return ImportOutcome(result, tuple(prepared))


def _assert_evidence_root(evidence_root: Path) -> Path:
    resolved = evidence_root.resolve()
    parent = EVIDENCE_PARENT.resolve()
    if resolved == parent or parent not in resolved.parents:
        raise RuntimeError(
            f"Evidence root must be a unique child of {parent}"
        )
    resolved.mkdir(parents=True, exist_ok=True)
    return resolved


def capture_binary_backups(
    evidence_root: Path,
    source_directory: Path,
    prepared_tables: Sequence[PreparedTable],
    expected_source_sha256: Mapping[str, str],
    created_assets: Sequence[str] = (),
) -> dict[str, Any]:
    root = _assert_evidence_root(evidence_root)
    backup_directory = root / "asset-backups"
    backup_directory.mkdir(exist_ok=False)
    manifest: dict[str, Any] = {
        "json": [],
        "assets": [],
        "mutableFamilies": [
            item.spec.family for item in prepared_tables
        ],
        "createdAssets": list(created_assets),
        "validateOnlyFamilies": list(VALIDATE_ONLY_FAMILIES),
    }
    for family, spec in TABLE_SPECS.items():
        source_path = source_directory / spec.file_name
        asset_path = spec.asset_file
        if (
            family in {"move_learnsets", "single_battle_move_exclusions"}
            and family not in manifest["mutableFamilies"]
            and not asset_path.is_file()
        ):
            # A clean checkout may not have generated the optional debug table.
            continue
        if not source_path.is_file() or not asset_path.is_file():
            raise RuntimeError(f"Missing source or asset for {family}")
        source_sha256 = _sha256(source_path)
        if source_sha256 != expected_source_sha256.get(family):
            raise RuntimeError(
                f"Source bytes changed before backup for {family}"
            )
        manifest["json"].append(
            {
                "family": family,
                "path": str(source_path),
                "sha256": source_sha256,
            }
        )
        manifest["assets"].append(
            {
                "family": family,
                "path": str(asset_path),
                "sha256": _sha256(asset_path),
            }
        )
    for prepared in prepared_tables:
        source = prepared.spec.asset_file
        destination = backup_directory / source.name
        shutil.copy2(source, destination)
        if _sha256(source) != _sha256(destination):
            raise RuntimeError(
                f"Backup hash mismatch for {prepared.spec.family}"
            )
    (root / "import-baseline-and-backups.json").write_text(
        json.dumps(manifest, indent=2, sort_keys=True) + "\n",
        encoding="utf-8",
    )
    return manifest


def write_live_snapshots(
    evidence_root: Path,
    snapshots: Sequence[LiveSnapshot],
) -> None:
    root = _assert_evidence_root(evidence_root)
    payload = []
    for snapshot in snapshots:
        payload.append(
            {
                "family": snapshot.prepared.spec.family,
                "asset": snapshot.prepared.spec.asset_name,
                "rowStruct": snapshot.prepared.spec.struct_path,
                "importSettings": dict(snapshot.import_settings),
                "json": json.loads(snapshot.json_text),
            }
        )
    (root / "live-table-snapshots.json").write_text(
        json.dumps(
            payload, ensure_ascii=False, indent=2, sort_keys=True
        )
        + "\n",
        encoding="utf-8",
    )


def _restore_verified_binary_files(
    backup_directory: Path,
    expected: Mapping[str, Mapping[str, Any]],
    target_files: Mapping[str, Path],
    families: Sequence[str],
    created_families: Sequence[str] = (),
) -> None:
    """Validate every backup before restoring the exact requested targets."""
    if set(expected) != set(families) or set(target_files) != set(families):
        raise RuntimeError(
            "Backup inputs do not cover the exact requested families"
        )
    if set(created_families) - {"move_learnsets", "single_battle_move_exclusions"} or set(created_families) - set(families):
        raise RuntimeError("Only approved newly created optional tables can be removed")
    for family in families:
        backup = backup_directory / target_files[family].name
        if (
            not backup.is_file()
            or _sha256(backup) != expected[family]["sha256"]
        ):
            raise RuntimeError(f"Invalid backup for {family}")
    for family in families:
        target = target_files[family]
        if family in created_families:
            target.unlink(missing_ok=True)
            continue
        shutil.copy2(backup_directory / target.name, target)
        if _sha256(target) != expected[family]["sha256"]:
            raise RuntimeError(f"Restored hash mismatch for {family}")


def restore_binary_backups(evidence_root: Path) -> None:
    """Restore the exact imported baseline files after Unreal has stopped."""
    root = _assert_evidence_root(evidence_root)
    manifest = json.loads(
        (root / "import-baseline-and-backups.json").read_text(
            encoding="utf-8"
        )
    )
    families = tuple(manifest.get("mutableFamilies", ()))
    created_families = tuple(manifest.get("createdAssets", ()))
    diagnostics = validation.validate_import_allowlist(families)
    if diagnostics:
        raise RuntimeError(
            "Backup manifest contains an unapproved import profile"
        )
    expected = {
        entry["family"]: entry
        for entry in manifest["assets"]
        if entry["family"] in families
    }
    targets = {
        family: TABLE_SPECS[family].asset_file
        for family in families
    }
    _restore_verified_binary_files(
        root / "asset-backups",
        expected,
        targets,
        families,
        created_families,
    )


def selected_import_families() -> tuple[str, ...]:
    profile = os.environ.get("C10B_IMPORT_PROFILE", "canonical").casefold()
    if profile == "canonical":
        return APPROVED_IMPORT_FAMILIES
    if profile == "step1":
        return STEP1_IMPORT_FAMILIES
    if profile == "step3":
        return STEP3_IMPORT_FAMILIES
    if profile == "step4":
        return STEP4_IMPORT_FAMILIES
    if profile == "step5":
        return STEP5_IMPORT_FAMILIES
    if profile == "dex_part2_damage":
        return DEX_PART2_DAMAGE_IMPORT_FAMILIES
    if profile == "dex_part2_stat_stages":
        return DEX_PART2_STAT_STAGES_IMPORT_FAMILIES
    if profile == "dex_part2_major_status_secondary":
        return DEX_PART2_MAJOR_STATUS_SECONDARY_IMPORT_FAMILIES
    if profile == "dex_part2_always_hit_priority":
        return DEX_PART2_ALWAYS_HIT_PRIORITY_IMPORT_FAMILIES
    if profile == "dex_part2_single_stat_stages":
        return DEX_PART2_SINGLE_STAT_STAGES_IMPORT_FAMILIES
    if profile == "dex_part2_minimize_paralysis":
        return DEX_PART2_MINIMIZE_PARALYSIS_IMPORT_FAMILIES
    if profile == "dex_part2_evasion_spread_stat_stages":
        return DEX_PART2_EVASION_SPREAD_STAT_STAGES_IMPORT_FAMILIES
    if profile == "dex_part2_self_heal":
        return DEX_PART2_SELF_HEAL_IMPORT_FAMILIES
    if profile == "dex_part2_direct_damage":
        return DEX_PART2_DIRECT_DAMAGE_IMPORT_FAMILIES
    if profile == "dex_part2_flinch_multi_hit":
        return DEX_PART2_FLINCH_MULTI_HIT_IMPORT_FAMILIES
    if profile == "dex_part2_secondary_status":
        return DEX_PART2_SECONDARY_STATUS_IMPORT_FAMILIES
    if profile == "dex_part2_high_critical":
        return DEX_PART2_HIGH_CRITICAL_IMPORT_FAMILIES
    if profile == "dex_part2_spread_secondary":
        return DEX_PART2_SPREAD_SECONDARY_IMPORT_FAMILIES
    if profile == "dex_part2_descriptor_reuse":
        return DEX_PART2_DESCRIPTOR_REUSE_IMPORT_FAMILIES
    if profile == "dex_part2_existing_shapes":
        return DEX_PART2_EXISTING_SHAPES_IMPORT_FAMILIES
    if profile == "dex_part2_target_effects":
        return DEX_PART2_TARGET_EFFECTS_IMPORT_FAMILIES
    if profile == "dex_part2_focus_energy":
        return DEX_PART2_FOCUS_ENERGY_IMPORT_FAMILIES
    if profile == "dex_part2_self_ko":
        return DEX_PART2_SELF_KO_IMPORT_FAMILIES
    if profile == "dex_part2_rampage":
        return DEX_PART2_RAMPAGE_IMPORT_FAMILIES
    if profile == "defined_move_presentations":
        return DEFINED_MOVE_PRESENTATIONS_IMPORT_FAMILIES
    if profile == "dex_part1":
        return DEX_PART1_IMPORT_FAMILIES
    if profile == "debug_learnsets":
        return DEBUG_LEARNSETS_IMPORT_FAMILIES
    if profile == "held_items":
        return HELD_ITEMS_IMPORT_FAMILIES
    raise RuntimeError(
        "C10B_IMPORT_PROFILE must be 'canonical', 'step1', 'step3', 'step4', 'step5', 'dex_part1', 'dex_part2_damage', 'dex_part2_stat_stages', 'dex_part2_major_status_secondary', 'dex_part2_always_hit_priority', 'dex_part2_single_stat_stages', 'dex_part2_minimize_paralysis', 'dex_part2_evasion_spread_stat_stages', 'dex_part2_self_heal', 'dex_part2_direct_damage', 'dex_part2_flinch_multi_hit', 'dex_part2_secondary_status', 'dex_part2_high_critical', 'dex_part2_spread_secondary', 'dex_part2_descriptor_reuse', 'dex_part2_existing_shapes', 'dex_part2_target_effects', 'dex_part2_focus_energy', 'dex_part2_self_ko', 'dex_part2_rampage', 'defined_move_presentations', 'debug_learnsets', or 'held_items'"
    )


class UnrealTableService:
    def __init__(self, unreal_module: Any):
        self.unreal = unreal_module

    def resolve_row_struct(self, object_path: str) -> Any:
        value = self.unreal.load_object(None, object_path)
        if value is None or not isinstance(value, self.unreal.ScriptStruct):
            raise RuntimeError(
                f"Could not resolve ScriptStruct {object_path}"
            )
        return value

    def create_transient_table(self) -> Any:
        table = self.unreal.new_object(type=self.unreal.DataTable)
        if table is None:
            raise RuntimeError(
                "unreal.new_object(type=unreal.DataTable) returned None"
            )
        return table

    def load_production_table(self, asset_path: str) -> Any:
        if not self.unreal.EditorAssetLibrary.does_asset_exist(asset_path):
            raise RuntimeError(
                f"Approved Data Table is missing: {asset_path}"
            )
        table = self.unreal.EditorAssetLibrary.load_asset(asset_path)
        if not isinstance(table, self.unreal.DataTable):
            raise RuntimeError(
                f"Approved asset is not a Data Table: {asset_path}"
            )
        return table

    def ensure_optional_table(self, family: str, row_struct: Any) -> None:
        if family not in {"move_learnsets", "single_battle_move_exclusions"}:
            raise RuntimeError(f"Unapproved optional table family: {family}")
        spec = TABLE_SPECS[family]
        if self.unreal.EditorAssetLibrary.does_asset_exist(spec.asset_path):
            existing = self.load_production_table(spec.asset_path)
            if existing.get_row_struct() != row_struct:
                raise RuntimeError(f"Existing {family} DataTable has the wrong row struct")
            return
        factory = self.unreal.DataTableFactory()
        factory.set_editor_property("struct", row_struct)
        table = self.unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            spec.asset_name,
            ASSET_DIRECTORY,
            self.unreal.DataTable,
            factory,
        )
        if not isinstance(table, self.unreal.DataTable):
            raise RuntimeError(f"Could not create {family} DataTable")
        if table.get_row_struct() != row_struct:
            raise RuntimeError(f"Created {family} DataTable has the wrong row struct")
        if not self.unreal.EditorAssetLibrary.save_loaded_asset(
            table, only_if_is_dirty=False
        ):
            raise RuntimeError(f"Could not save blank {family} DataTable")

    def ensure_debug_learnset_table(self, row_struct: Any) -> None:
        self.ensure_optional_table("move_learnsets", row_struct)

    def fill_from_json(self, table: Any, text: str, row_struct: Any) -> bool:
        return bool(table.fill_from_json_string(text, row_struct))

    def export_to_json(self, table: Any) -> str:
        return str(table.export_to_json_string())

    def get_row_names(self, table: Any) -> set[str]:
        return {
            str(name).casefold() for name in table.get_row_names()
        }

    def get_row_struct(self, table: Any) -> Any:
        return table.get_row_struct()

    def get_import_settings(self, table: Any) -> Mapping[str, Any]:
        return {
            key: table.get_editor_property(key)
            for key in IMPORT_SETTINGS
        }

    def set_import_settings(
        self, table: Any, settings: Mapping[str, Any]
    ) -> None:
        for key, value in settings.items():
            table.set_editor_property(key, value)

    def save_loaded_assets(self, tables: Sequence[Any]) -> bool:
        return bool(
            self.unreal.EditorAssetLibrary.save_loaded_assets(
                list(tables), only_if_is_dirty=False
            )
        )


def _decode_exported_text(value: str) -> str:
    """Recover FText source text from DataTable's saved NSLOCTEXT export."""
    match = re.fullmatch(
        r'NSLOCTEXT\("(?:[^"\\]|\\.)*", "(?:[^"\\]|\\.)*", ("(?:[^"\\]|\\.)*")\)',
        value,
    )
    if match is None:
        raise RuntimeError(f"Saved FText has an unexpected export format: {value!r}")
    try:
        # Unreal escapes ASCII apostrophes in NSLOCTEXT source strings.
        encoded_text = match.group(1).replace("\\'", "'")
        return json.loads(encoded_text).replace("\\r", "\r").replace("\\n", "\n")
    except json.JSONDecodeError as error:
        raise RuntimeError(f"Saved FText has invalid escapes: {value!r}") from error


def import_with_evidence(
    service: UnrealTableService,
    source_directory: Path,
    import_families: Sequence[str],
    evidence_root: Path,
) -> ImportOutcome:
    """Run one bounded live import with optional-table rollback boundaries."""
    created_optional_family: str | None = None

    def prepare_live_import(
        tables: Sequence[PreparedTable], result: validation.ValidationResult
    ) -> None:
        nonlocal created_optional_family
        optional_family = (
            "move_learnsets" if tuple(import_families) == DEBUG_LEARNSETS_IMPORT_FAMILIES
            else "single_battle_move_exclusions"
            if tuple(import_families) == DEX_PART2_STAT_STAGES_IMPORT_FAMILIES
            else None
        )
        if optional_family is not None:
            optional_table = next(item for item in tables if item.spec.family == optional_family)
            if not service.unreal.EditorAssetLibrary.does_asset_exist(optional_table.spec.asset_path):
                created_optional_family = optional_family
            service.ensure_optional_table(optional_family, optional_table.row_struct)
        capture_binary_backups(
            evidence_root, source_directory, tables, result.source_sha256,
            created_assets=(created_optional_family,) if created_optional_family else (),
        )

    try:
        outcome = import_approved_tables(
            service,
            source_directory,
            import_families,
            before_live_load=prepare_live_import,
            after_live_snapshot=lambda snapshots: write_live_snapshots(
                evidence_root, snapshots
            ),
        )
    except Exception as error:
        if created_optional_family and not isinstance(error, SaveFailure):
            asset_path = TABLE_SPECS[created_optional_family].asset_path
            if service.unreal.EditorAssetLibrary.does_asset_exist(asset_path):
                if not service.unreal.EditorAssetLibrary.delete_asset(asset_path):
                    raise RuntimeError(
                        f"Import failed and newly created {created_optional_family} "
                        "table could not be removed"
                    ) from error
        raise
    (evidence_root / "import-result.json").write_text(
        json.dumps(
            {
                "status": "success",
                "families": [
                    item.spec.family for item in outcome.prepared_tables
                ],
                "tables": [
                    item.spec.asset_name for item in outcome.prepared_tables
                ],
                "sourceSha256": dict(outcome.validation_result.source_sha256),
            },
            indent=2,
            sort_keys=True,
        )
        + "\n",
        encoding="utf-8",
    )
    return outcome


def main() -> None:
    mode = os.environ.get("C10B_IMPORT_MODE", "").casefold()
    evidence_value = os.environ.get("C10B_EVIDENCE_ROOT")
    if mode == "restore":
        if not evidence_value:
            raise RuntimeError(
                "C10B_EVIDENCE_ROOT is required for restore mode"
            )
        restore_binary_backups(Path(evidence_value))
        return
    if mode not in {"probe", "import", "verify"}:
        raise RuntimeError(
            "C10B_IMPORT_MODE must be 'probe', 'import', 'verify', or 'restore'"
        )

    import unreal

    service = UnrealTableService(unreal)
    import_families = selected_import_families()
    if mode == "verify":
        _, documents, _ = _load_validated_bundle(
            SOURCE_DIRECTORY, import_families
        )
        for family in import_families:
            spec = TABLE_SPECS[family]
            row_struct = service.resolve_row_struct(spec.struct_path)
            table = service.load_production_table(spec.asset_path)
            if service.get_row_struct(table) != row_struct:
                raise RuntimeError(f"Saved {family} table has the wrong row struct")
            defaults = validation.OPTIONAL_ROW_FIELDS.get(family, {})
            expected = {row["Name"]: {**defaults, **row} for row in documents[family]}
            actual = {row["Name"]: row for row in json.loads(service.export_to_json(table))}
            if family == "move_presentations":
                for row in actual.values():
                    row["DisplayName"] = _decode_exported_text(row["DisplayName"])
                    row["ShortDescription"] = _decode_exported_text(row["ShortDescription"])
            if family == "display_names":
                for row in actual.values():
                    row["DisplayName"] = _decode_exported_text(row["DisplayName"])
            if actual != expected:
                first_difference = next(
                    name for name in expected.keys() | actual.keys()
                    if expected.get(name) != actual.get(name)
                )
                raise RuntimeError(
                    f"Saved {family} rows differ from editable source JSON at "
                    f"{first_difference}: expected {expected.get(first_difference)!r}; "
                    f"actual {actual.get(first_difference)!r}"
                )
            unreal.log(f"Verified saved {family}: {len(actual)} exact source rows")
        return
    if mode == "probe":
        _, documents, raws = _load_validated_bundle(
            SOURCE_DIRECTORY, import_families
        )
        prepared = stage_transient_tables(
            service, documents, raws, import_families
        )
        unreal.log(
            "C10B transient probe passed: "
            + ", ".join(item.spec.family for item in prepared)
        )
        return
    if not evidence_value:
        raise RuntimeError(
            "C10B_EVIDENCE_ROOT is required for import mode"
        )
    outcome = import_with_evidence(
        service, SOURCE_DIRECTORY, import_families, Path(evidence_value)
    )
    for item in outcome.prepared_tables:
        unreal.log(f"Imported {item.spec.asset_path}")


if __name__ == "__main__":
    main()
