<!-- STATUS -->

Mode: PLAYABLE
Epic: Battle System and First Playable Area
Roadmap: Fast reusable Battle roadmap through strategic opponent AI; StartTown first playable area
Milestone: Battle engine toward USUM — Ability Batches 1-9, Move Batches 19-29, and Item Batch 1 complete
State: Move Batch 29 (6 sleep and countdown moves, 5 conditions) is complete and validated by automated tests (PR branch `move-batch-29`, stacked on `move-batch-28`). The Step 10 StartTown exterior is owner-accepted; interiors and opening-story gameplay remain deferred.

<!-- /STATUS -->

# Active Project State

**Updated:** 2026-12-30 (Move Batch 29 complete and validated on `move-batch-29`; the full 2026-11-13 record is
`production/session-state/history/active-2026-11-13-full.md`)

Keep this file a short checkpoint (~3 KB). Move finished detail to
`production/session-state/history/` or
`production/acceptance/completed-milestones.md`.

## Current Job

None in progress. Next is Move Batch 30 in a new session:
`production/session-state/handoff-battle-usum-moves.md` → "Move batches".

Last finished: Move Batch 29 (6 sleep and countdown moves + 5 conditions), validated on branch `move-batch-29` (stacked on `move-batch-28`). 425 moves, 423 presentations, 76 conditions, 39 undefined learnset moves. Battle suite: 794/794 headless tests (MoveBehavior 188/188, SleepAndCountdowns 2/2, MoveBehavior.SleepAndCountdowns 4/4); forced-Unity build succeeded; Python tooling 209/209 (SourceData 147, MoveSweep 62); MoveSweep 162 PASS, 1 NOTE, 0 FAIL, 0 FAULT. Before it: Move Batch 28 (PR branch `move-batch-28`), Move Batch 27 (PR branch `move-batch-27`), Move Batch 26 (committed, `f689e82e`), Move Batch 25 (committed, `0e94c394`), Move Batch 24
(committed, `388cb0ca`), Move Batches 22 and 23 (committed, `1f67fefb`) and Item Batch 1 (type boosters, Plates, Incenses, Muscle Band, Wise Glasses, Expert Belt), recorded in
`production/acceptance/completed-milestones.md`. Facts and next item batches:
`production/session-state/handoff-battle-usum-items.md`.

## Step 10 (StartTown)

Brief: `design/gdd/step-10-first-playable-area-starttown.md`. The exterior, NPCs, Professor, MC house,
hand-pixel MC, and status-ball art are owner-accepted; where to edit and test each:
`production/session-state/history/accepted-work-2026-12-24.md`. Interiors and opening-story
gameplay are **not** authorized; they need separate scoping.

## Current Playable Baseline

- BattleEngine is the stable authority for all battle rules, state, RNG, events, and replay.
- Steps 4, 5, 6A, and 7 are owner-accepted: `production/acceptance/completed-milestones.md`.
- Battle completion toward USUM (owner decision 2026-11-16): new content uses
  Gen VII rules, existing Gen IX mechanics stay, no Mega/Z-Moves. Move Batches 9-18
  are accepted. Mechanics are proven by `PokemonSolarus.Battle.MoveBehavior.*`; owner
  PIE only for presentation.

## Current Authorities

- `design/gdd/strategic-opponent-ai.md` — Step 7 behavior.
- `design/gdd/four-move-battle-selection.md` — opponent-policy foundation.
- `docs/architecture/adr/adr-0005-bounded-strategic-singles-opponent-policy.md`
- `design/gdd/systems-index.md` — Battle roadmap.
- `design/ux/battle-hud.md`, `docs/engineering/unreal/modules/input.md`

## Known issues

- No known failures in `PokemonSolarus.UI.Battle`: the seven tests that had failed since at least 2026-11-17 were outdated or shared one
  play session, and are fixed (test code only). `Info.ReferenceRedesignRendered` checks pixels and needs `-Rendered`.
- Six `UI.Battle` tests start their own PIE session. Owner decision 2026-12-25: agents may run them headless only
  (`Invoke-Validation.ps1` without `-Rendered`); see the exception in `AGENTS.md` → HARD STOP.
- None in the Battle Automation suite; any failure is new. The default run skips
  `DebugNextBattle.DesignerAsset`, so run `-Filter PokemonSolarus.Battle.DebugNextBattle -Rendered` when the debug menu changes.

## Deferred

- Step 8: owner checks of Bag level text and local coordinate bounds, transition tuning,
  recall/materialization visuals, and ball-opening art.
- Teleport on screen: how the battle ends for the player's and for a wild Pokemon's use.
- Transform on screen (message, sprite at the next decision): the check is in the handoff's Batch 9 facts.
- Walking animation for NPCs; rival dialogue; route transitions.

## Next

1. Review/merge the Move Batch 27, 28, and 29 PRs, then start Move Batch 30 in its own session. Owner: choose the next
   item batch (suggested: Choice Specs and Choice Scarf). Open rule questions: the six Batch 21 choices in the
   handoff, and whether Fissure hits a Dig user (today it misses).
2. Scope and authorize interiors and opening-story gameplay (rival dialogue still open).
