<!-- STATUS -->

Mode: PLAYABLE
Epic: Battle System and First Playable Area
Roadmap: Fast reusable Battle roadmap through strategic opponent AI; StartTown first playable area
Milestone: Step 10 planning and visual blockout — First Playable Area (StartTown)
State: Step 7 remains complete. The StartTown planning draft and owner sketch exist. The owner authorized a placeholder blockout in the existing StartTown map; that blockout is saved. Gameplay implementation and PIE acceptance have not begun.

<!-- /STATUS -->

# Active Project State

**Updated:** 2026-09-23

## Current Scope

Step 10 planning is active. The goal is to define the first playable StartTown
area and its opening sequence. The owner separately authorized an editor-only
visual placeholder blockout on 2026-09-23; this does not authorize the
remaining gameplay implementation. Step 7 is complete and must not be expanded
into future AI work.

The Step 10 planning brief is
`design/gdd/step-10-first-playable-area-starttown.md`.

The user owns visual design, UI/UX, art, materials, VFX appearance, SFX
treatment, and related assets. Codex may handle mechanics, code-behind,
bindings, data, validation, and tests when authorized.

## Step 10 Progress and Handoff

- The planning draft records the agreed opening sequence, automatic
  Rockruff/Buizel battle, Rowlet/Litten/Popplio starter choice, required rival
  meeting after leaving the Professor's house, and two future route openings.
  The owner's sketch is at
  `design/gdd/reference/step-10-starttown-owner-sketch.png`.
- The owner authorized a visual blockout using existing Unreal assets and cubes
  for missing assets. `Game/Content/Maps/Overworld/StartTown.umap` now has a
  compact house for the rival, beach sand, sea, a central stair, and named
  `Step10_` placeholder actors for the Professor's beach observatory/telescope,
  underground lab, basket boat, characters, starters, and route markers. The
  existing house and ground grid were preserved. The map was saved through
  Unreal MCP and its dirty state returned false.
- Unreal MCP was reachable through the local editor endpoint
  `http://127.0.0.1:8000/mcp` on 2026-09-23. The saved top-down viewport
  capture is at
  `C:/Users/phong/.codex/visualizations/2026/09/23/01a0cceb-4de6-73b1-9a53-e90942dfadee/starttown-blockout-top.png`.
- The blockout is visual only. Village and beach remain on the same flat ground;
  the route cubes do not block travel, the underground lab is a buried cube,
  and no story triggers, battle wiring, starter selection, or rival timing were
  implemented. No PIE was run. The owner has not accepted this in PIE.
- `StartTown.umap` was already modified before the blockout. A pre-blockout
  recovery copy is at
  `C:/Users/phong/AppData/Local/Temp/StartTown-pre-step10-visual-blockout-20260923.umap`.
  Preserve unrelated dirty and untracked work; nothing was staged or committed.

## Current Playable Baseline

- The BattleEngine is a stable authority for legality, state, transactions,
  RNG, events, replay, and outcomes.
- The current battle supports authored player and opponent parties, voluntary
  switching, fainting, mandatory replacement, battle-only slot swapping, and
  the validated Bag target flow.
- Normal Fight and item flows present event-derived feedback before returning
  command input.
- Step 4, Step 5, and Step 6A are complete and owner-accepted in PIE.
- Step 7 — Strategic Opponent AI has one authoritative Fight-choice path. The
  correction for the owner-reported Venusaur follow-up treats the Enemy AI's
  active opponent species as public for effectiveness knowledge, without
  exposing the player's submitted choice or inactive party. The linked Editor
  build and 50 focused and affected Automation tests passed; the owner reported
  PIE pass on 2026-09-22.
- One unrelated Step 4 switch-widget test still fails because it expects the
  Fainted texture at `/Game/UI/Battle/assets/fainted.fainted`, while the live
  asset resolves to `/Game/UI/Battle/assets/Others/fainted.fainted`. The
  affected Step 4 opponent, projection, feedback, and runtime tests all pass.
- Exported validation lives under `Game/Saved/Automation`: `Step7Fix-20260922-140336`
  (10/10), `Step7FixAffected-20260922-140615` (23/23),
  `Step7FixCallers-20260922-140712` (Step 2 and 3: 8/8),
  `Step7FixFollowup-20260922-140837` (replay and transition: 4/4), and
  `Step7FixSwitch-20260922-140955` (affected Step 4 paths: 5/5). The
  unrelated widget failure is recorded separately in the Step 4 report under
  `Step7FixCallers-20260922-140712` and its narrow rerun under
  `Step7FixFollowup-20260922-140837`.

Completed acceptance facts are recorded concisely in
`production/acceptance/completed-milestones.md`. Local session logs are transient
and are never an authority.

## Current Authorities

- `design/gdd/strategic-opponent-ai.md` — approved Step 7 behavior authority.
- `design/gdd/four-move-battle-selection.md` — accepted legal-candidate and
  opponent-policy foundation.
- `docs/architecture/adr/adr-0005-bounded-strategic-singles-opponent-policy.md`
  — accepted and implemented strategic selection architecture.
- `docs/architecture/adr/adr-0003-bounded-uniform-singles-opponent-policy.md`
  — retained foundation except for the operation name and uniform-selection
  semantics superseded by ADR-0005.
- `design/gdd/systems-index.md` — current Battle roadmap.
- `design/ux/battle-hud.md` and
  `docs/engineering/unreal/modules/input.md` — functional presentation
  and input references when relevant.
- `index.md` — repository routing.

Read only the authority needed for the current task. Historical Battle plans,
reports, gates, and evidence are not default context.

## Deferred Step 8 Follow-ups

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

1. Have the owner review the visual blockout and settle the remaining layout,
   rival dialogue, and route-blocking decisions in the StartTown brief.
2. Scope and authorize the gameplay implementation separately. Keep the
   placeholder actors editable and replace them only with owner-approved art.
3. The owner performs any PIE verification and reports its result.
4. Keep the unrelated Fainted-texture test failure outside the completed Step
   7 result; address it only under its own scope.
