<!-- STATUS -->

Mode: PLAYABLE
Epic: Battle System
Roadmap: Fast reusable Battle roadmap through strategic opponent AI
Milestone: Step 8 — Refinement
State: Battle Info, dynamic Pokemon formation, release burst, and independent trainer, ball, and explosion actors are owner-accepted in PIE. Opponent exact HP remains hidden; ally exact HP remains visible. Bag level text and local bounds remain pending their separate owner checks. Step 7 remains paused.

<!-- /STATUS -->

# Active Project State

**Updated:** 2026-09-20

## Current Goal

Step 8 — Refinement is the active lane for concrete, separately authorized
fixes and small improvements to completed work. Build only the bounded result
requested for the current task; do not turn this lane into a new system plan.

The user owns visual design, UI/UX, art, materials, VFX appearance, SFX
treatment, and related assets. Codex may handle mechanics, code-behind,
bindings, data, validation, and tests when authorized.

## Current Playable Baseline

- The BattleEngine is a stable authority for legality, state, transactions,
  RNG, events, replay, and outcomes.
- The current battle supports authored player and opponent parties, voluntary
  switching, fainting, mandatory replacement, battle-only slot swapping, and
  the validated Bag target flow.
- Normal Fight and item flows present event-derived feedback before returning
  command input.
- Step 4, Step 5, and Step 6A are complete and owner-accepted in PIE.
- Step 7 — Strategic Opponent AI is paused. Do not resume it without explicit
  owner reactivation.

Completed acceptance facts are recorded concisely in
`production/acceptance/completed-milestones.md`. Local session logs are transient
and are never an authority.

## Current Authorities

- `design/gdd/first-battle-item.md` — primary active Battle design.
- `design/gdd/command-child-flows.md` and
  `docs/archive/handoffs/command-child-flows.md` — accepted child-flow boundary.
- `design/gdd/systems-index.md` — current Battle roadmap.
- `design/ux/battle-hud.md` and
  `docs/engineering/unreal/modules/input.md` — functional presentation
  and input references when relevant.
- `index.md` — repository routing.

Read only the authority needed for the current task. Historical Battle plans,
reports, gates, and evidence are not default context.

## Step 8 Follow-ups

- Bag level text and local coordinate bounds require their separate owner
  checks.
- Transition pacing and placement remain owner-directed tuning only.
- Deferred work remains deferred: recall/materialization energy visuals,
  ball-opening art, and any unapproved visual redesign.

## Scope and Validation Rules

- Preserve unrelated dirty work. Do not stage, commit, push, branch, reset,
  checkout, or alter Git history without explicit user instruction.
- Do not modify user-owned presentation decisions without a task-specific
  exception.
- For a local change, use focused validation and the relevant build. The user
  alone performs and accepts PIE testing.
- Do not rerun broad Battle or release evidence unless a shared changed
  contract genuinely requires it.
- Future roadmap requirements may justify a clean extension point, but never
  present implementation work.

## Next

1. Address a specifically authorized Step 8 refinement, if one is identified.
2. Keep Step 7 paused until the owner explicitly reactivates it.
