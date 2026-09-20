# Global Battle Mechanics Roadmap — Historical Index

## Status

This is a completed historical roadmap. It is not current implementation scope
or session authority. Read `production/session-state/active.md` for current
work and `design/gdd/systems-index.md` for the current Battle roadmap.

The package established the reusable deterministic BattleEngine core: immutable
snapshots, typed decisions and events, deterministic RNG/replay, stats, types,
moves, targeting, damage, effects, parties, switching, conditions, approved
Abilities/items, encounter policies, capture, Run, partner ownership, and the
C10 imported catalog. Cry for Help and wild reinforcement remain frozen until
the user calls for them.

## Historical Scope

Included: Singles, Doubles, partner Doubles; battle-state resolution; filtered
selector observations; Unreal Data Table adapters; and battle facts for later
systems.

Excluded: persistent EXP/EV/storage writes, save/load, overworld consequences,
UMG and input layout, animation/camera/VFX/audio, localization, accessibility
presentation, and unapproved battle formats or transformation mechanics.

## Authority and Evidence

Historical rule precedence was:

1. Explicit Solarus decisions in
   `docs/archive/handoffs/battle-system-interview.md`.
2. The pinned rules snapshot in `reference/modern-rules-snapshot.md`.
3. Owner clarification when evidence conflicted or was incomplete.

The package used pinned Pokemon Showdown commit
`34caa98811fd6ed5d2f173ec1fc29dd9bd4bc91d`, Smogon damage-calc commit
`83807801012f0af3e2dbb543d6fd40b483b3ebab`, Scarlet 1.1.0 capture
disassembly revision `31d6aa136883ab354f5e8151526ee40f07317be0`, and Epic
Unreal Engine 5.8 Data Table documentation. These are historical evidence, not
permission to widen current scope.

## Package Map

| Package | Historical responsibility | Record |
| --- | --- | --- |
| B00 | Live baseline and rules snapshot | `01-live-baseline-and-rules-snapshot.md` |
| C01 | Contracts, events, and RNG | `02-core-contracts-events-and-rng.md` |
| C02 | Stats, types, moves, and adapters | `03-stats-types-moves-and-data-adapters.md` |
| C03 | Battle state, snapshots, and decisions | `04-battle-state-snapshots-and-decisions.md` |
| C04 | Actions, order, and targeting | `05-actions-order-and-targeting.md` |
| C05 | Hit, damage, effects, and outcomes | `06-hit-damage-effects-and-outcomes.md` |
| C06 | Parties, switching, and replacements | `07-parties-switching-and-replacements.md` |
| C07 | Status, volatiles, field, and side conditions | `08-status-volatiles-field-and-side-conditions.md` |
| C08 | Abilities, held items, and battle items | `09-abilities-held-items-and-battle-items.md` |
| C09 | Encounters, capture, escape, and partner rules | `10-encounters-capture-escape-and-partner.md` |
| C10 | Canonical proof content and imported catalog | `11-canonical-proof-content.md` |
| C11 | Integration and release gate | `12-integration-and-release-gate.md` |

The dependency order was B00 → C01 → C02 → C03 → C04/C05 → C06 → C07 → C08
→ C09 → C10 → C11. Consult the named package record for exact dependencies,
acceptance, validation, and historical file boundaries.

## Retained Decisions

- Field proof set: four regular weather states, four terrains, four hazards,
  three screens, three rooms, Tailwind, Safeguard, and Mist.
- Volatile proof set: confusion, flinch, Protect, Leech Seed, trapping, Taunt,
  Encore, Disable, Substitute, charging, recharge, and semi-invulnerability.
- Approved Ability, held-item, and battle-item proof sets are recorded in C08.
- The Run counter starts at one, increments only after a legal failed attempt,
  and never resets during that battle.
- Eligible casual Single Trainer Battles default to Shift; unsupported formats
  use Set.
- Player choices are requested first; partner and enemy selectors receive only
  their allowed filtered observations.

## Retention Rule

Detailed completion narratives, old test counts, generated log locations, and
per-session handoffs were removed from this index because they duplicated the
package records and are not current authority. Do not restore or extend this
roadmap for new work; add only a focused historical note when it is needed to
explain an existing package record.
