# Pokemon Solarus — Agent Instructions

Shared rules for Codex and Claude. Detailed rules live in
`workflow-guide.md`; read the relevant section only when a task
depends on it.

## Project

- Single-player Pokemon-style battle game. Authoritative project:
  `Game/PokemonSolarus.uproject`. Unreal Engine 5.8.1 (CL 56057345), Windows
  PC, keyboard only. Version details: `docs/engineering/unreal/VERSION.md`.
- `Game/Source/PokemonSolarus/` — production C++ and native Automation tests.
  `Game/SourceData/Battle/` — battle source data and import tooling.
  `Game/Content/` — Unreal assets, including user-owned visual content.
- Current state, mode, milestone, and next action:
  `production/session-state/active.md`. Repository map: `index.md` (read the
  relevant section only when you need to find something).
- Battle keyboard mapping is a closed owner decision: arrows navigate, `C`
  Confirm, `X` Cancel, `V` Battle Info.

## Core rules

- The current playable milestone defines what is built now. A future
  requirement may justify one clean extension point, never present
  implementation, abstraction, or validation work.
- Existing completed systems, especially BattleEngine, are stable libraries.
  Change them only when the active milestone needs it, preserving authoritative
  state, transactional RNG ownership, event/replay order, and stale-identity
  guarantees.
- Every function, type, asset, widget, test, and file has one atomic
  responsibility matching its name. Keep separable concerns independent; full
  rule in `workflow-guide.md` → Universal Independence Rule.
- Do not read the whole repository. Search first, then read only files that
  can affect the task. Historical plans, reports, ADRs, and evidence are not
  default context.
- Folders with an index `README.md` (see `index.md`): use it to narrow the
  search, and update it when adding, renaming, or removing files there.
- Before planning, creating, or modifying hand-authored code or tests, read
  `docs/engineering/code-file-organization.md`.
- Coding: doc comments on public APIs; gameplay values data-driven, not
  hardcoded; Automation tests deterministic and isolated (no random seeds or
  time-dependent assertions); never disable a failing test to pass.
- Before importing or using third-party assets, read
  `docs/asset-pipeline/external-assets.yaml`.

## Workflow (PLAYABLE is the default mode)

**Goal -> Decision if needed -> Implement -> Focused Validation -> User PIE -> Accept or Fix**

- If an accepted design settles the behavior, do not reopen it.
- A direct request to implement an approved bounded scope authorizes it. Do not
  add a draft/approval cycle unless an authority or a real architecture trigger
  requires one. Stop and report if scope must materially expand.
- SPIKE and PRODUCTION modes only when the user selects them; see
  `workflow-guide.md` → SPIKE / PRODUCTION Workflow.
- Use the smallest validation that proves the change: focused tests plus the
  relevant build. Broader regression only when shared code changed.
- Build and test with one command:
  `Game/Tools/Validation/Invoke-Validation.ps1 -Filter <PokemonSolarus.Area>`
  (`-SkipBuild`, `-BuildOnly`, `-ForceUnity`, `-SummarizeOnly <run dir>`). It
  judges by `index.json`; exit 0 = pass. It starts PIE only through the tests
  named in the HARD STOP exception below. The
  agent runs it directly, one headless editor at a time.
- Create an ADR or let a review block work only under the triggers in
  `workflow-guide.md` → Architecture Decisions and Review Rules. Review once, fix, confirm
  once.
- Do not chain into another skill or workflow just because one recommended it.
- After completing a task, state the concrete next step.

## Unreal editor rules

- Editor-first: Blueprint Graph is the default for new behavior. Use C++ only
  when Graph is insufficient, and explain why first. Do not migrate completed
  C++ mechanics into Graph.
- Every player-visible value and asset must be owner-editable and visible in
  its Unreal authoring view (WBP Designer, Blueprint viewport, asset preview,
  level viewport) without PIE. No hidden runtime UI; no C++ constants
  overriding authored styling. Runtime visibility gates must preserve editor
  visibility; assign real preview assets. Verify the rendered editor result
  before handing off visual authoring work.
- The agent may close or reopen Unreal Editor after saving all work and
  verifying the save. Never discard unsaved work.
- Do not edit generated folders (`Game/Intermediate`, `Game/Binaries`,
  `Game/Saved`) except while running approved validation.

## HARD STOP: PIE belongs to the user

The agent must never launch PIE, start/stop it, send PIE input, inspect PIE
behavior, or claim PIE verification. Provide the exact PIE test expectation
(setup, actions, expected result, failure conditions, evidence to report) and
wait for the user's result.

Exception (owner decision 2026-12-25, headless only): the agent may run the six
Automation tests that open and close their own play session, through
`Invoke-Validation.ps1` without `-Rendered`. A `-Rendered` run must use a filter
that leaves them out. A new test of this kind needs the owner's yes. The six are the four
`PokemonSolarus.UI.Battle.Production.*` tests and
`PokemonSolarus.UI.Battle.Runtime.Cache.ChangedRequestRemainsDeliverable` and
`FailedFullStateApplyIsNotRemembered`. Their results are automated test results,
never PIE verification. Everything else above still applies.

## Ownership

- The user owns visual design, UI/UX, art, layout, styling, materials,
  textures, composition, motion appearance, and audio treatment. Do not
  reopen, redesign, or modify these without a task-specific request. Do not
  call art/UX/audio-design subagents unless asked, and do not read visual
  references merely to review the user's choices.
- The agent owns mechanics and code-behind: state, input routing, data
  contracts, adapters, bindings, validation, and automated tests.

## Git and safety

- Never stage, unstage, commit, push, branch, reset, checkout, or alter Git
  history without explicit task-specific user instruction.
- Commit and push only the final version of an asset or source file.
  Superseded versions (`_v1`, `_v2`, `Before*` copies, `.blend1` autosaves)
  stay local: list them in `.gitignore`, never commit them.
- Preserve unrelated dirty and untracked work. Do not rewrite or delete user
  changes outside the approved task.
- Claude hooks (`.claude/settings.json`) deny PIE launches and edits to
  generated folders, and ask before Git write operations.
- Use `rg` for discovery. Codex: use `apply_patch` for hand-authored edits.
