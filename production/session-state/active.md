<!-- STATUS -->

Mode: PLAYABLE
Epic: Battle System and First Playable Area
Roadmap: Fast reusable Battle roadmap through strategic opponent AI; StartTown first playable area
Milestone: Battle engine toward USUM — Ability Batches 1-9, Move Batches 19-21, and Item Batch 1 complete
State: Item Batch 1 (42 damage-boost held items) is complete and validated by automated tests; Ability Batches 1-9 and Move Batches 19-21 are committed (`1fff44d5`). The Step 10 StartTown exterior is owner-accepted; interiors and opening-story gameplay remain deferred.

<!-- /STATUS -->

# Active Project State

**Updated:** 2026-12-25 (Item Batch 1 complete; the full 2026-11-13 record is
`production/session-state/history/active-2026-11-13-full.md`)

Keep this file a short checkpoint (~3 KB). Move finished detail to
`production/session-state/history/` or
`production/acceptance/completed-milestones.md`.

## Current Job

None in progress. The next move batch is the owner's choice:
`production/session-state/handoff-battle-usum-moves.md` → "Move batches".

Last finished: Item Batch 1 (type boosters, Plates, Incenses, Muscle Band, Wise Glasses, Expert Belt), recorded in
`production/acceptance/completed-milestones.md`. Facts and next item batches:
`production/session-state/handoff-battle-usum-items.md`. Battle suite: 670 headless tests.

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

- None in the Battle Automation suite; any failure is new. The default run skips
  `DebugNextBattle.DesignerAsset`, so run `-Filter PokemonSolarus.Battle.DebugNextBattle -Rendered` when the debug menu changes.

## Deferred

- Step 8: owner checks of Bag level text and local coordinate bounds, transition tuning,
  recall/materialization visuals, and ball-opening art.
- Transform on screen (message, sprite at the next decision): the check is in the handoff's Batch 9 facts.
- Walking animation for NPCs; rival dialogue; route transitions.

## Next

1. Move Batch 22 (healing and field) is next in another session, in this same checkout. Owner: choose the next
   item batch (suggested: Choice Specs and Choice Scarf). Open rule questions: the six Batch 21 choices in the
   handoff, and whether Fissure hits a Dig user (today it misses).
2. Scope and authorize interiors and opening-story gameplay (rival dialogue still open).
