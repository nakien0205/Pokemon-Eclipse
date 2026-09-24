# Source Data

`Game/SourceData/` contains hand-authored source data and the tooling that validates and converts it into runtime Unreal assets.

For Battle data, the editable source of truth is under:

```text
Game/SourceData/Battle/Initial/
```

Do not treat imported `.uasset` DataTables as the authoring source when corresponding source JSON exists.

## Battle data pipeline

```text
Battle/Initial/*.json
        ↓
battle_source_validation.py
        ↓
import_initial_battle_data.py
        ↓
Game/Content/Data/Battle/Initial/*.uasset
        ↓
Battle DataTable adapter / definition catalog / runtime source
        ↓
Battle runtime
```

Validation runs before live Unreal asset mutation.

## Authoritative Battle source

`Battle/Initial/` currently contains:

* `species_forms.json`
* `natures.json`
* `moves.json`
* `abilities.json`
* `items.json`
* `conditions.json`
* `type_chart.json`
* `display_names.json`
* `move_presentations.json`
* `item_presentations.json`
* `runtime_scenario.json`
* `move_learnsets.json`

For a Battle content change, begin with the relevant JSON family.

Do not manually edit the corresponding production DataTable to bypass this source pipeline.

## Validation and import tooling

### `Battle/battle_source_validation.py`

Pure deterministic validation of the source bundle.

Start here for:

* invalid or missing fields;
* bad IDs or references;
* enum/flag errors;
* range or compatibility failures;
* source-count/hash/manifest validation;
* failures that occur before Unreal asset work begins.

It has no Unreal dependency and is also exercised by host-side Python tests.

### `Battle/import_initial_battle_data.py`

Coordinates validated source data with Unreal DataTables.

Start here for:

* transient DataTable conversion failures;
* reflected row-struct problems;
* production-table loading;
* import-setting problems;
* save/rollback behavior;
* source-to-DataTable discrepancies.

The current importer has these important groups:

```text
Imported/mutable:
species_forms
natures
moves
abilities
items
conditions
display_names

Step 1 import profile:
move_presentations
runtime_scenario

Step 4 import profile:
species_forms
abilities
display_names
runtime_scenario

Step 5 import profile:
species_forms
moves
display_names
move_presentations
runtime_scenario

National Dex 51-150 Part 1 import profile (`dex_part1`):
species_forms
abilities
display_names

Next-Battle debug foundation import profile (`debug_learnsets`):
move_learnsets

Validate-only in this importer:
type_chart
```

Select the Step 1 profile with `C10B_IMPORT_PROFILE=step1`. The default
`canonical` profile retains the established seven-table import. Do not assume
all source families are written by the same import operation.

Select the bounded Step 4 profile with `C10B_IMPORT_PROFILE=step4`. It imports
only the three expanded catalog/display families and the approved six-entry
Trainer runtime scenario. It does not write presentation or visual assets.

Select `C10B_IMPORT_PROFILE=step5` for the five-table move-pool import. It
refreshes the 54 retained Gen 1–7 species and display names (excluding
Espathra), 72 executable moves, 20 move presentations, and six exact four-move
loadouts. All five tables use the existing transient preparation, verified
backups, single save, post-save equality, and rollback boundary.

`move_learnsets.json` is validated by every profile but imported only by
`C10B_IMPORT_PROFILE=debug_learnsets` into `DT_BattleMoveLearnsets`. Its
first import creates the table; a failed run removes that newly created asset,
and explicit binary restore removes it when the recorded baseline had none.
Existing tables restore from their verified backups. Its
153 USUM rows contain 2,380 level-up and 40 evolution acquisition facts. The
National Dex 51-150 expansion adds 99 rows and retains the existing Gyarados
row, giving exactly 100 species in that range. The same expansion brings the
species and display-name catalogs to 153 rows and ability identities to 79.
The pinned extraction commit and CSV/source hashes are recorded in
`dex_051_150_provenance.json`; rerun `generate_dex_051_150.py` to verify or
regenerate the range. `C10B_IMPORT_PROFILE=dex_part1` refreshes only the three
named catalog DataTables. Move IDs
need not be executable yet; assigned scenario moves must be both executable
and present in that species' acquisition facts. Level-up entries keep their
nondecreasing level and contiguous authored order; evolution entries have a
separate contiguous order. Repeated moves at different levels remain valid.
This prototype adds no leveling, evolution, reminder, TM/HM, or learnset runtime
service. A later level-gain consumer uses `oldLevel < Level <= newLevel`, while
a successful evolution uses the new species' evolution entries in order.
The separate next-Battle debug menu reads the cooked learnset table to filter
four editable move slots. It offers any USUM level-up/evolution acquisition
with a current executable definition and authored move presentation, regardless
of the selected debug level. It does not grant or execute new move effects.

Select `C10B_IMPORT_PROFILE=step3` for the item-presentation and runtime-scenario
tables. The current Step 8 playable inventory uses this profile for Hyper
Potion, Full Heal, and Revive.

## Move presentation text authority

For Step 1 move presentation rows, use the move descriptions from the
[Project Pokémon Ultra Sun and Ultra Moon move Pokédex](https://projectpokemon.org/home/pokedex/moves/usum/).
The player-facing display name is always the move's name. Owner approval is
still required before new text is added to the source file.

Step 5 adds the seventeen descriptions pinned in approved draft
`STEP5-R3-4138159C-D46D9414`. Each pin hashes the page's `Description` value
after trimming only leading/trailing Unicode whitespace, encoded as UTF-8
without BOM; punctuation, apostrophes, accents, and Unicode normalization must
not change. The owner authorized using the archived exact description bytes
after the source URL repeatedly returned HTTP 502; all seventeen hashes were
verified before authoring. `ACCEPTED_STEP5_HASHES` pins the resulting source
bytes and the unchanged learnset. The historical C10A extraction-manifest hash
remains unchanged and does not attest to the ten Step 5 move additions.

### Tooling tests

* `Battle/tests/test_battle_source_validation.py`
* `Battle/tests/test_import_initial_battle_data.py`

Use these when changing validation or import behavior. They are separate from Unreal Battle Automation tests under `Private/Tests/`.

## Routing by problem

### Changing Battle content

Start with:

```text
Battle/Initial/<relevant-family>.json
```

Then run or inspect the validation/import path required by the current accepted authority and affected data family.

### Validation failure

Start with:

```text
Battle/battle_source_validation.py
```

and the reported source family.

Do not inspect runtime Battle code unless the source bundle validates successfully and the problem remains.

### Importer failure

Start with:

```text
Battle/import_initial_battle_data.py
Battle/tests/test_import_initial_battle_data.py
```

Then inspect only the DataTable family involved.

### Schema or data-shape problem

Inspect:

```text
source JSON
        ↓
battle_source_validation.py
        ↓
Public/Battle/BattleDataTableRows.h
or BattleRuntimeDataTableRows.h
```

depending on which family crosses into Unreal.

Do not turn this README into the schema specification; the validator and reflected row contracts are the authority.

### Runtime data discrepancy

Trace the pipeline in order:

```text
source JSON
→ validation
→ imported DataTable
→ BattleDataTableAdapter / runtime source
→ BattleDefinitionCatalog
→ BattleEngine
```

Do not jump directly to changing Battle mechanics until the data pipeline is known to be correct.

## Related directories

* `Game/Content/Data/Battle/Initial/` — imported production Battle DataTables.
* `Game/Source/PokemonSolarus/Public/Battle/` — reflected/public data and runtime contracts.
* `Game/Source/PokemonSolarus/Private/Battle/` — DataTable/runtime-source implementations.
* `Game/Source/PokemonSolarus/Private/Tests/` — runtime/catalog Battle tests.

## Do not read by default

Do not automatically:

* open every JSON source file;
* inspect binary `.uasset` DataTables;
* manually change generated/imported DataTables instead of source JSON;
* read BattleEngine implementation for a source-validation failure;
* read unrelated SourceData families.

Follow the affected data family through the pipeline only as far as necessary.
