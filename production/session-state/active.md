<!-- STATUS -->

Mode: PLAYABLE
Epic: Battle System and First Playable Area
Roadmap: Fast reusable Battle roadmap through strategic opponent AI; StartTown first playable area
Milestone: Step 10 StartTown exterior — owner accepted
State: StartTown exterior, MC house, hand-pixel MC, worker NPC, Professor, and NPC dialogue/textbox are all owner-accepted in PIE. Interiors and opening-story gameplay remain deferred. Step 7 remains complete.

<!-- /STATUS -->

# Active Project State

**Updated:** 2026-11-14 (checkpoint slimmed; the full 2026-11-13 record is
`production/session-state/history/active-2026-11-13-full.md`)

Keep this file a short checkpoint (~3 KB). Move finished detail to
`production/session-state/history/` or
`production/acceptance/completed-milestones.md`.

## Current Scope

- Step 10 — first playable area, StartTown. Planning brief:
  `design/gdd/step-10-first-playable-area-starttown.md`.
- Direction: pixel-like 2.5D. Characters (including Pokemon) stay 2D; the
  environment is 2.5D/3D with a real 3D sea.
- The exterior is done. Interiors and opening-story gameplay are **not**
  authorized; they need separate scoping.

## Accepted work (details in the history file)

| Item | Owner PIE pass | Where to edit / test |
|---|---|---|
| StartTown exterior (native ocean, Unreal sand, original camera) | 2026-09-30 | `production/evidence/starttown-visual-repair-20260930/` |
| Worker NPC idle | 2026-10-03 | `Game/Tools/Characters/OfficeWorker/README.md` |
| NPC dialogue + speaker-following textbox, C/X advance | 2026-10-03 | `docs/editor-guides/overworld/npc-dialogue.md` |
| Professor idle, notes, welcome dialogue | 2026-10-04 | `Game/Tools/Characters/Professor/README.md` |
| MC house replacement (Seabreeze) | 2026-10-23 | `Game/SourceAssets/Environment/StartTown/MC_House_Seabreeze_v3/README.md` |
| Hand-pixel MC (`BP_MC`, 32x32 grid) as StartTown player; 13 edge pixels outlined and owner PIE pass 2026-11-15 | 2026-11-13 | `Game/Tools/Characters/Player/handpixel/README.md` |
| Battle status-ball source art (Poison, Burn + cauldron backup, Paralysis, Freeze, Sleep), 64x64; not imported into Unreal | Owner accepted 2026-12-09 (no PIE) | `Game/SourceAssets/UI/StatusBalls/README.md` |

- Quiet Stargazer player art was rejected and undone on 2026-10-11.
- Character sprites are hand-placed pixel grids; grid size varies by
  character. Definitions live in `Game/Tools/Characters/<Character>/`, concept
  and reference images under `C:/Users/phong/Downloads/Solaris/characters/`.
  Pipeline: `docs/asset-pipeline/sprite-creation.md` and `sprite-animation.md`.
- Held-X dialogue speed is owner-tuned in `BP_Trainer` → `PlayerConversation`
  → Advance Input.

## Current Playable Baseline

- BattleEngine is the stable authority for legality, state, transactions, RNG,
  events, replay, and outcomes.
- Battle supports authored parties, switching, fainting, mandatory replacement,
  slot swapping, and the Bag target flow, with event-derived feedback.
- Steps 4, 5, 6A, and 7 (Strategic Opponent AI) are complete and
  owner-accepted. Acceptance facts: `production/acceptance/completed-milestones.md`.
- Battle completion toward USUM (owner decision 2026-11-16): new content uses
  Gen VII rules, existing Gen IX mechanics stay, no Mega/Z-Moves. Batches 9
  (direct damage) and 10 (flinch, multi-hit) accepted 2026-11-17; Batch 11
  (51 secondary/status/drain/recoil moves) accepted the same day on the
  automated checks. Batch 12 (15 high-critical-hit moves, new
  `HighCriticalRatio` flag) and Batch 13 (11 spread moves with per-target
  secondaries, Discharge corrected to all-adjacent) and Batch 14 (20 data-only
  moves: recoil, drain, trapping, Detect, self boosts, two-turn, spread) were
  accepted the same day on the automated checks, as was Batch 15 (26 data-only
  moves: Fang moves, self drops, spread, airborne reach, Giga Impact, Whirlwind,
  status stat moves). Batch 16 (8 data-only target-effect moves: Petal
  Blizzard, Block, Feint, Heal Pulse, Swagger, Flatter, Dragon Tail, Circle
  Throw) was accepted 2026-11-20 on the automated checks, as was Batch 17
  (Focus Energy, critical stage +2 volatile); 149 learnset moves remain
  undefined, all needing engine work. Mechanics are proven by
  `PokemonSolarus.Battle.MoveBehavior.*`; owner PIE only for presentation.
  Continue from `production/session-state/handoff-battle-usum-moves.md`.

## Current Authorities

- `design/gdd/strategic-opponent-ai.md` — Step 7 behavior.
- `design/gdd/four-move-battle-selection.md` — legal-candidate and
  opponent-policy foundation.
- `docs/architecture/adr/adr-0005-bounded-strategic-singles-opponent-policy.md`
  — strategic selection architecture (supersedes parts of ADR-0003).
- `design/gdd/systems-index.md` — Battle roadmap.
- `design/ux/battle-hud.md`, `docs/engineering/unreal/modules/input.md` —
  presentation and input references when relevant.

## Known issues

- The full Battle Automation suite has 20 failures unrelated to Batch 9
  (2026-11-17): 10 tests still assert replay schema 6 (code is at 7), 4 C11A
  setups use stale species/Ability combinations, 2 widget tests expect
  `/Game/UI/Battle/assets/fainted.fainted` (asset moved to `Others/`), 2 faint
  feedback tests get an extra "super effective" line, plus the debug-menu
  designer and self-vs-self switch tests. Fix only under their own scope.

## Deferred

- Step 8: Bag level text and local coordinate bounds need owner checks;
  transition pacing/placement is owner tuning; recall/materialization visuals
  and ball-opening art stay deferred.
- Walking animation for NPCs; rival dialogue; route transitions.

## Next

1. Scope and authorize interiors and opening-story gameplay (rival dialogue
   still open). Full Step 10 acceptance is separate from the exterior result.
2. Address exterior, MC, worker, or Professor corrections only when the owner
   reports them.
