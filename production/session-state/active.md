<!-- STATUS -->

Mode: PLAYABLE
Epic: Battle System
Roadmap: Fast reusable Battle roadmap through strategic opponent AI
Milestone: Step 6 — Special-Effect Expansion
State: Step 6A owner-accepted complete in PIE; Step 7 not started

<!-- /STATUS -->

# Active Project State

**Updated:** 2026-09-12

## Current Goal

Step 4 — Fifty-Pokemon Switching Set is complete and owner-accepted in PIE.
Step 5 — Move Pools for Selected Pokemon is complete and owner-accepted in PIE.
Step 6A — Special-Effect Expansion is complete and owner-accepted in PIE.

The current playable scope supports the authored three-Pokemon player and Jack
parties, voluntary switching, fainting, mandatory replacement, battle-only
slot swapping, fixed next-slot replacement, and the validated Bag target flow.
Normal Fight and post-item opponent actions present event-derived move,
immunity/miss, HP, switch, faint, and item feedback before the next command
request is restored.

Long-term Solarus scope and later Battle roadmap steps remain valid, but they do
not create current implementation work.

## Current Authorities

Primary current design:

* `design/gdd/first-battle-item.md`

Approved UI backbone records:

* `production/session-logs/2026-09-10-bag-menu-design.md`
* `production/session-logs/2026-09-10-pokemon-menu-design.md`

Accepted dependency:

* `design/gdd/command-child-flows.md`
* `docs/command-child-flows-implementation.md`

Roadmap:

* `design/gdd/systems-index.md`

Functional presentation/input authorities when relevant:

* `design/ux/battle-hud.md`
* `docs/engine-reference/unreal/modules/input.md`

Repository routing:

* `index.md`

Do not load older Battle plans, unrelated ADRs, or historical
reports unless the current task specifically depends on them.

## Implemented Baseline

The reusable one-Pokemon playable battle was accepted on 2026-09-02.

It already proves:

* Charizard versus Venusaur in FoundationMap;
* authoritative BattleEngine turn resolution;
* one legal player Fight action;
* automatic opponent action;
* PP, targeting, accuracy, damage, HP, fainting, and outcome;
* HUD refresh;
* victory/defeat;
* clean PIE restart.

Treat the existing BattleEngine and completed Battle mechanics as a stable
foundation.

Do not redesign or improve that foundation unless Step 3 proves a specific gap.

## Completed Step 1 Scope

The accepted Four-Move Battle Selection design currently requires:

* a four-slot move-selector capacity;
* the approved temporary assignments:

  * Charizard: Swift, Earthquake, blank, blank;
  * Venusaur: Vine Whip, Earthquake, blank, blank;
* authored move order and blank-slot behavior;
* player selection from legal current BattleEngine decisions;
* unavailable move information;
* PP and effectiveness presentation;
* Struggle fallback;
* Move Details behavior;
* Battle Info functional behavior;
* the temporary uniform opponent policy;
* real BattleEngine turn resolution after both decisions;
* the presentation data required by this milestone.

The temporary loadout is a selector proof, not the final strategic move set.

## Completed Architecture Work

The accepted Step 1 GDD required two bounded architecture decisions before the
affected implementation. Both decisions are accepted:

1. **Opponent-policy ADR**

   * Only define the reusable boundary required for the current temporary
     opponent policy.
   * Preserve current BattleEngine ownership and deterministic/replay
     guarantees required by the accepted GDD.
   * Do not design strategic AI or later multi-request systems.

2. **Presentation-composition ADR**

   * Only define the storage/composition/projection boundary required for Step 1
     move presentation and observer-safe selector information.
   * Do not design a general future presentation framework.

These ADRs are complete prerequisites for the current implementation and must
not be reopened for this cue/input correction.

Use the lean review rule from `AGENTS.md`:

**one review -> correction if required -> one confirmation**

Do not continue architecture-review loops for advisory future concerns.

## Resolved User-Owned Decision

The user approved the Confirm timing contract required by the current selector
slice: `T_tap = 0.2` seconds and `T_hold = 1.5` seconds. A release at or before
`T_tap` submits; a release after `T_tap` but before `T_hold` cancels without
submitting; reaching `T_hold` opens or closes Move Details without submitting.
The circular cue straddles the focused tile's top-right edge and fills
anti-clockwise.

The key mapping itself is already closed:

* Arrow keys — navigation;
* `C` — Confirm;
* `X` — Cancel;
* `V` — Battle Info.

Do not reopen those bindings.

## Explicitly Out of Scope

Do not begin these while Step 3 is active:

* Move visuals, move animations, and move sound/audio treatment for Step 4;
* broader Move Pools / Step 5;
* Special-Effect Expansion / Step 6;
* Strategic Opponent AI / Step 7;
* a general learnset or TM database;
* additional unsupported move-effect behavior;
* C11A deferred catalog-gap closure;
* Cry for Help or wild reinforcement;
* unrelated BattleEngine refactoring;
* replay or transaction improvement not required by Step 3;
* unrelated test expansion;
* visual redesign or user-owned art changes.

Future requirements may be noted as technical debt or future work. They must not
expand Step 3.

## Existing Deferred State

C11A remains:

`INCOMPLETE_CATALOG_DEFERRED`

Its six catalog gaps remain deferred until their required accepted data arrives.

C11B is accepted complete.

Neither state is part of the current Step 3 implementation unless new accepted
catalog data directly triggers one of the existing deferred guards.

Do not rerun C11 release-gate work merely because Step 3 is active.

## Validation Policy

Use validation appropriate to Step 3.

During implementation:

* run the existing Hyper Potion regression and focused Step 3
  presentation/runtime tests for the responsibility changed;
* validate and import the affected initial Battle source data;
* run a normal `PokemonSolarusEditor Win64 Development` build when C++ changes;
* rerun older Battle filters only when shared Battle code changed in a way that
  can affect them;
* compile affected Blueprint/widget assets when relevant;
* verify the player-facing flow in actual PIE.

Do not run the complete C11 production evidence process.

Do not run the full Battle suite unless implementation changes a shared Battle
contract in a way that can affect completed behavior.

## Current Development Rule

For Step 3:

> Build only what is necessary to make one Hyper Potion interaction playable.

The full game vision remains valid.

The later Battle roadmap remains valid.

Neither is permission to implement later systems now.

## Owner Acceptance

The user confirmed that the complete Step 3 flow is correct in PIE and approved
the PIE result on 2026-09-10. This closes Step 3.
The user approved the final Step 4 PIE result on 2026-09-11. This closes
Step 4. The user confirmed the Step 5 PIE result as complete and accepted it
on 2026-09-11. This closes Step 5. The user confirmed the Step 6A PIE result
as complete and accepted it on 2026-09-12. This closes Step 6A.

## Next

1. Begin Step 7 planning for the strategic opponent AI slice.
2. Keep future Step 6 effect groups separately scoped and authorized.

The approved Step 3 implementation authority is
`docs/first-battle-item-implementation-draft.md`. The editor build, all six
Step 3 Automation tests, both affected Step 1 runtime-flow regressions, the
existing Hyper Potion engine regression, and owner PIE validation pass.

Historical Battle implementation/evidence remains available in the repository
and Git history. It is not active-session context unless a current task needs it.

## 2026-09-11 Step 4 checkpoint

The implementation checkpoint is recorded in
`production/session-logs/2026-09-11-step4-implementation-checkpoint.md`.
Mechanics, switching presentation bindings, Bag target identity, focused
regressions, and the Pokemon-menu presentation pass are validated. The owner
approved the final PIE result and accepted Step 4 as complete.

## 2026-09-11 Step 5 drafting boundary

The owner accepted Step 5 — Move Pools for Selected Pokemon for drafting only.
Drafting may define the content, contracts, validation plan, and implementation
boundary. Implementation must wait for separate explicit authorization after
the draft is reviewed and accepted.

The acceptance record is
`production/session-logs/2026-09-11-step4-acceptance-step5-drafting.md`.

## 2026-09-11 Step 5 completion and Step 6 feedback scope

The owner authorized the approved Step 5 implementation write set after the
R3 prototype draft was approved. Host validation and focused automated evidence
are recorded in
`production/session-logs/2026-09-11-step5-implementation-and-pie-handoff.md`.
The owner then confirmed Step 5 as complete in PIE on 2026-09-11.

The owner approved Step 6 — Special-Effect Expansion for drafting on
2026-09-11. Step 6A implementation, focused automated validation, and the
owner's PIE pass were completed on 2026-09-12. The accepted slice and evidence
are recorded in
`production/session-logs/2026-09-12-step6-implementation-and-acceptance.md`.

## 2026-09-12 Step 6A completion

Step 6A is complete and owner-accepted in PIE. It covers major-status
application and denial wording, volatile Confusion on already-statused
targets, stat-stage wording and caps, ordered residual/faint feedback, and the
associated event, replay, Bag, input, and lifecycle fixes. Step 7 is the next
roadmap milestone; future weather, terrain, Abilities, held items, recovery,
and other effect groups remain separate follow-up slices.
