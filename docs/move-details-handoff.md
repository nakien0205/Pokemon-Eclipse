# Move Details UMG Handoff

**Status:** Incomplete; do not claim Blueprint compilation or PIE validation.

## Verified live-editor state

- Unreal MCP is connected and its `list_toolsets`, `describe_toolset`, and
  `call_tool` endpoints respond.
- PIE was inactive when the work began.
- `/Game/UI/Battle/WBP_BattleMoveDetails` exists only as an unsaved, dirty
  editor asset. It does not exist yet as
  `Game/Content/UI/Battle/WBP_BattleMoveDetails.uasset` on disk.
- The new asset contains an initial reusable modal hierarchy: a full-screen
  dimmer, a centered dialog, identity/statistics columns, and the component
  names required by `design/ux/move-details.md`.
- `WBP_BattleHUD` was clean and was not changed.
- `WBP_BattleMoveSelector` was already dirty and was not changed or saved.

## Exact continuation point

The new asset needs a presentation-only Blueprint function that accepts
`FBattleMoveSelectorDisplayState`, hides itself outside `Details` mode, and
maps the focused non-blank slot to its fields. The attempted Blueprint DSL
graph was rejected before compilation because:

1. A partial struct-output binding used the wrong positions; the full struct
   order is required.
2. `FormatText` exposes only its initial `Format` pin through this tool path,
   so the current/max PP formatting needs a supported graph-node construction
   or an editor-UI implementation.
3. The DSL rejects sequential statements after an exec-branch node; the graph
   must use an explicit supported flow layout.

No successful function graph, delegate binding, compile result, save result,
or PIE result exists.

## Required constraints

- Read `AGENTS.md`, `production/session-state/active.md`, `index.md`,
  `design/ux/move-details.md`, and the Move Details section of
  `design/gdd/four-move-battle-selection.md` first.
- Use the `unreal-engine-mcp-codex` skill. Serialize every Unreal MCP call.
- Preserve all existing dirty work. Do not modify or save
  `WBP_BattleMoveSelector` unless its current unsaved content is inspected and
  the owner explicitly confirms that it is safe to touch.
- Keep the write set to `WBP_BattleMoveDetails`, `WBP_BattleHUD`, and only a
  necessary selector binding. Do not modify C++, BattleEngine, input, source
  data, tiles, Battle Info, or unrelated assets.
- Do not commit, stage, reset, checkout, branch, or publish.

## Completion evidence

- The three permitted assets compile successfully, each result reported
  separately.
- In FoundationMap PIE at 1920x1080 and 1280x720, verify ordinary move and
  Struggle contents, Up/Down refresh, open/close hold, Cancel, Battle Info
  overlay and restoration, and stale-request refresh.
- Report PIE facts separately from Blueprint compilation. Do not claim Step 1
  acceptance, cook/package success, or unrelated validation.
