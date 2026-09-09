# Move Details UMG Handoff

**Status:** Native/input and hold-cue slice implemented; owner accepted the
PIE gate on 2026-09-09. Step 1 may proceed to Step 2 planning.

## Current owner-approved interaction

- Arrow keys navigate; `C` confirms; `X` cancels; `V` opens Battle Info.
- `T_tap = 0.2` seconds: releasing `C` at or before this time submits the
  captured move.
- Releasing after `T_tap` but before `T_hold = 1.5` seconds cancels the
  attempted hold, resets progress, and submits nothing.
- Reaching `T_hold` opens or closes Move Details exactly once; its release does
  not submit a move.
- The circular cue straddles the focused tile's top-right edge and fills
  anti-clockwise.

## Verified live-editor state

- Unreal MCP responded during the pre-restart inspection; it became
  unavailable after the editor restart used for the final fixture rebuild.
- PIE was stopped after the last manual check.
- `WBP_BattleMoveDetails`, `WBP_BattleMoveSelector`, and
  `WBP_BattleMoveTile` are saved editor assets in the current working tree.
- `M_BattleMoveHoldRing` is saved and its material compiles after the sweep
  correction.
- `WBP_BattleMoveTile` places the cue above the tile and shifts it by half its
  size so its center sits on the tile's top-right corner.

## Implementation log

The following work was performed in this session:

- Removed the diagnostic hard-coded `0.5` progress parameter from
  `ApplyConfirmHoldProgress`; it now receives the actual normalized hold value.
- Made the cue visible above the opaque tile surface and collapsed it when
  unfocused or at zero progress.
- Fixed the custom material UV input so the shader can compile.
- Positioned the 46px cue at the tile's top-right edge.
- Corrected the anti-clockwise sweep mapping. The prior reversed equation
  consumed the missing lower-left quarter first, which caused the apparent
  delay and the 60% maximum shown in the PIE screenshot.
- Added `T_tap = 0.2` seconds to selector validation and input handling.
- Added focused automation coverage for tap, abandoned hold, and invalid
  threshold ordering.
- Updated the Four-Move Battle Selection GDD and quick spec.

The native editor build succeeded and the focused selector automation passed
2/2. The owner accepted the final actual-size PIE result on 2026-09-09.

Automation note: 21/22 tests were observed passing before the final HUD
fixture correction. After replacing the abstract fixture placeholder with a
concrete `UTextBlock`, the affected HUD test was rerun and passed (1/1).
Together with the earlier 21 results, all 22 Step 1 automation tests are now
observed passing across the two runs.

## Required constraints

- Read `AGENTS.md`, `production/session-state/active.md`, `index.md`,
  `design/ux/move-details.md`, and the Move Details section of
  `design/gdd/four-move-battle-selection.md` first.
- Use the `unreal-engine-mcp-codex` skill. Serialize every Unreal MCP call.
- Preserve all existing dirty work. The authorized write set for this slice is
  the selector input code/tests, `WBP_BattleMoveDetails`,
  `WBP_BattleMoveSelector`, `WBP_BattleMoveTile`, and
  `M_BattleMoveHoldRing`, plus the directly related design records.
- Do not modify BattleEngine, source data, Battle Info, or unrelated assets.
- Do not commit, stage, reset, checkout, branch, or publish.

## Completion evidence

- Confirm the affected widget/material assets compile successfully.
- In FoundationMap PIE at 1920x1080 and 1280x720, verify the tap window,
  abandoned-hold cancellation, full 1.5-second cue completion, ordinary move
  and Struggle contents, Up/Down refresh, open/close hold, Cancel, Battle Info
  overlay/restoration, and stale-request refresh.
- Report PIE facts separately from Blueprint compilation. Step 1 acceptance is
  now owner-approved; cook/package success remains unclaimed and out of scope.
