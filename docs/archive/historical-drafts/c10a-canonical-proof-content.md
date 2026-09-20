# C10A Canonical Proof Content — Historical Summary

## Status and Current Authority

This is a historical C10A draft, not current planning authority. The accepted
canonical records are:

- `docs/archive/completed-roadmaps/battle-mechanics/11-canonical-proof-content.md`
- `docs/archive/completed-roadmaps/battle-mechanics/12-integration-and-release-gate.md`

It records how the C10A source-data slice and later C10B import/catalog gate
were bounded. It does not authorize another data change, build, Automation
run, import, PIE claim, visual decision, or Git action.

## Resolved Historical Blockers

The draft recorded these completed or intentionally bounded decisions:

| ID | Decision |
| --- | --- |
| B01 | Catch-rate source decision |
| B02 | Foe-only fixed spread targeting |
| B03 | Selected-other-battler targeting |
| B04 | Typed redirection producer |
| B05 | Action-scoped ally power modifier |
| B06 | Status moves and move-type immunity |
| B07 | Powder trait and immunity gate |
| B08 | Poison-user Toxic conditional hit rule |
| B09 | Solar Beam weather charge and power rules |
| B10 | Thunder weather-accuracy rule |
| B11 | Authored item moves and the held-item ledger |
| B12 | Optional absence for canonical removal moves |
| B13 | C10B importer boundary |
| B14 | Ability, item, and condition behavior ownership |
| B15 | Approved move-tag vocabulary slice |
| B16 | Intentionally incomplete full-game schemas |
| B17 | Reproducible pinned-source extraction |

The reusable implementation sequence was target vocabulary, redirection, ally
power, hit/weather rules, held-item moves, optional condition removal, then an
independent gate. Exact implementation detail remains in the canonical C10 and
package records.

## C10A Source Boundary

C10A was an approved source-data-only change to these six files:

- `Game/SourceData/Battle/Initial/species_forms.json`
- `Game/SourceData/Battle/Initial/natures.json`
- `Game/SourceData/Battle/Initial/moves.json`
- `Game/SourceData/Battle/Initial/abilities.json`
- `Game/SourceData/Battle/Initial/items.json`
- `Game/SourceData/Battle/Initial/conditions.json`

It authored the selected 62 moves. Type chart data, runtime scenario data,
import code, assets, C++ code, automated tests, UI, presentation, generated
folders, and Git state were outside that write boundary. C10A source validation
did not claim imported Data Tables, Automation, PIE, Blueprint lifecycle, or
visual acceptance.

## C10B Accepted Import Result

C10B later added the missing display-name rows and imported seven approved Data
Tables without changing the validated type chart or runtime scenario. The
source and independent production loads agreed on catalog SHA-256:

`94CDB260DD1129C61E80CF4087389F1DC0265E3DCEDF95E0E254EBBC6A7F3CBA`

The historical result recorded 21/21 Python checks, a successful forced-Unity
Editor build, and 187/187 focused Automation results with zero issue counters.
The generated reports originally cited by the draft lived under `Game/Saved`;
that generated directory was later removed during project cleanup, so this
summary preserves the durable outcome rather than dead report paths.

## Retention Rule

The former full draft repeated the blocker narrative, remediation plans,
per-filter test lists, and completed status already held by the canonical C10
and C11 records. This summary retains the decisions, exact source boundary,
catalog hash, validation result, and scope limits needed to understand the
historical C10A/C10B work.
