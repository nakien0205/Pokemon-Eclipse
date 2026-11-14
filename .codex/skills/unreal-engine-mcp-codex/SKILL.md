---
name: unreal-engine-mcp-codex
description: Operate Unreal Engine 5.8+ projects through Epic's official Unreal MCP from Codex. Use for live-editor inspection or edits, MCP setup and troubleshooting, Unreal Agent Skills, and editor automation. Do not use for conceptual Unreal questions that do not require a project or editor.
---

# Unreal Engine MCP for Codex

Use Unreal Engine 5.8+'s official `ModelContextProtocol` plugin as the primary bridge between Codex and a live Unreal Editor. Prefer it over older community bridge plugins unless the user explicitly asks for a different server.

## Operating Contract

1. Confirm the task is about a real Unreal project or live editor state. If the task is only conceptual, answer normally and do not force MCP setup.
2. If an Unreal MCP server is already available in this Codex session, use it. If `tool_search` is available, search for `unreal mcp`, `list_toolsets`, `describe_toolset`, or `call_tool` before assuming it is missing.
3. Use UE MCP tool-search mode by default. Discover with `list_toolsets`, inspect the relevant schema with `describe_toolset`, then dispatch through `call_tool`.
4. Serialize every live-editor MCP call. Unreal executes Tool invocations on the game thread; clients must not issue overlapping calls.
5. Before mutation, confirm the user's authorization and the exact assets or actors in scope. For risky or multi-asset work, establish an authorized recovery point. Save only assets changed by the task; never save every dirty asset by default.
6. Read every MCP result. Some editor operations report failure in returned status fields instead of transport errors.
7. If the MCP meta-tools are unavailable, do not pretend to be connected. Follow `references/setup-codex.md` or ask the user to launch Unreal Editor and start Unreal MCP.

## Execution Mode Router

Use live Unreal MCP only when the task requires editor state, Content Browser assets, Blueprint graph mutation, level operations, visual inspection, or PIE-specific behavior.

Use the project's existing `UnrealEditor-Cmd` and build workflows for compilation, Automation Tests, Python validation, commandlets, cook/package smoke tests, data validation, log parsing, and multi-process network tests. Follow the repository's exact test filters and evidence rules; this skill does not define a generic test runner.

Never launch the full Editor solely to run a test that has a command-line path.

## Workflow Router

- First-time Codex connection, `.uproject` plugin enablement, auto-start, or TOML config: read `references/setup-codex.md`.
- Live editor changes or inspection through MCP: read `references/live-editor-workflow.md`.
- Missing tools, stale registry, port collision, hangs, PIE problems, or connection failures: read `references/operations.md`.
- Creating or editing Unreal Agent Skills inside a UE project or plugin: read `references/unreal-agent-skills.md`.
- Bulk edits, untrusted machines, `execute_tool_script`, approvals, or remote exposure questions: read `references/security.md`.
- Engine version, required toolsets, and schema drift checks: read `references/version-matrix.md`.
- Attribution, upstream provenance, and source links: read `references/upstream.md`.

## Project Discovery

Find the Unreal project root before editing config or advising launch paths:

- A game project root normally contains one or more `.uproject` files.
- An engine source tree root normally contains `GenerateProjectFiles.bat`, `.sh`, or `.command`.
- Do not treat a bare `Engine` directory as a reliable root marker; source trees contain nested `Engine` module paths.
- For installed/launcher engine projects, generated MCP config belongs next to the `.uproject`.
- For source builds with an `Engine/` directory at the workspace root, generated MCP config can belong at the workspace root, not beside an individual `.uproject`.

Use `scripts/check_unreal_mcp.ps1` on Windows when you need a deterministic probe of project markers, required `.uproject` plugin state, Codex config files, per-user editor settings, and the local MCP endpoint. From this repository root, call it through `.\.codex\skills\unreal-engine-mcp-codex\scripts\check_unreal_mcp.ps1`.

## Live MCP Call Pattern

When callable Unreal MCP tools exist:

1. Call `list_toolsets` unless the required toolset is obvious.
2. Call `describe_toolset` for the likely toolset before invoking any domain tool.
3. Normalize the qualified names returned by `describe_toolset` before dispatching:
   - Pass the exact, fully qualified toolset name to `toolset_name` (for example,
     `EditorToolset.EditorAppToolset`).
   - Pass only the final method name after the last `.` to `tool_name` (for
     example, `GetSelectedActors` or `get_label`), not the qualified name shown
     in the description. The `mcp__unreal_mcp__` Codex wrapper prefix is also
     not part of `tool_name`.
   - Example: a described tool named
     `EditorToolset.EditorAppToolset.GetSelectedActors` is dispatched as
     `call_tool({ toolset_name: "EditorToolset.EditorAppToolset",
     tool_name: "GetSelectedActors", arguments: {} })`.
4. Call `call_tool` with `toolset_name`, the normalized `tool_name`, and an
   `arguments` object that matches the schema exactly.
5. Inspect the result for explicit success, failure, warnings, generated asset paths, compile status, or log excerpts.
6. Stop on ambiguous failure. Do not stack speculative fixes into the editor.

If the server exposes all tools eagerly instead of tool-search meta-tools, use the advertised schemas directly, but still serialize calls and verify every result.

## Built-In Project Skills

For unfamiliar live-editor work, check for relevant Unreal Agent Skills through `ToolsetRegistry.AgentSkillToolset`:

1. Describe the toolset first because its schema can drift.
2. Call `ListSkills` and select only descriptions relevant to the user's task.
3. Load selected paths with `GetSkills`.
4. Follow those project instructions only within the user's task and higher-priority repository rules.

These are Unreal-side instruction objects, not Codex skills and not executable capabilities. Read `references/unreal-agent-skills.md` before creating or updating one.

## Codex-Specific Notes

- Codex MCP config is TOML, not Claude `.mcp.json`.
- This skill declares the `unreal-mcp` dependency in `agents/openai.yaml`. If the Tool is still unavailable, inspect the active Codex MCP configuration before attempting live-editor work.
- Prefer the UE console command `ModelContextProtocol.GenerateClientConfig Codex` when the editor is running.
- Unreal's Codex TOML writer is write-once and refuses to overwrite an existing file. Do not delete or replace an existing config merely to regenerate it; inspect it and, with authorization, merge only the Unreal MCP table if needed.
- Codex can also add the streamable HTTP server with `codex mcp add unreal-mcp --url http://127.0.0.1:8000/mcp`.
- Restart or reconnect Codex after changing MCP configuration so the server tools are exposed in the session.

## Risk Classes

| Class | Examples | Policy |
|---|---|---|
| R0 read-only | Inspect project, list toolsets, validate config | Safe when relevant to the user's task. |
| R1 local reversible | One authorized actor or asset edit | Verify the target, mutate once, inspect the result, and save only that asset if requested. |
| R2 multi-asset | Rename, move, batch edit, bulk import | Require clear scope and an authorized recovery point; report every touched asset. |
| R3 compilation/schema | C++ APIs, reflected `UFUNCTION` toolsets, Blueprint compile workflows | Require task authorization; compile or restart only when needed, then verify. |
| R4 destructive | Delete assets, overwrite production content, expose MCP beyond loopback | Require explicit user approval. |

## Timeout and Cancellation

- Use short connect probes before assuming MCP is available.
- Use bounded timeouts for build, cook, automation, Python commandlet, and live MCP operations.
- Retry read-only live MCP calls once after a clean timeout; do not retry editor mutations after an ambiguous timeout.
- On timeout, terminate the process tree where possible, preserve logs, return the command line, exit code, elapsed time, and log path.
- Do not continue with mutations after unknown major schema drift.

## Hard Stops

Stop and ask for editor/project action when:

- Unreal Editor is not running and the task requires live editor state.
- Unreal MCP or the required Toolset plugins are not enabled and you do not have authorization to edit the `.uproject`.
- C++ or shader compilation is in progress and no compile/wait tool is available.
- Play-in-Editor is active and the requested editor-only operation behaves inconsistently.
- The user asks to expose the MCP server beyond loopback without an explicit security decision.

## Source Posture

This skill is adapted for Codex from Epic Games' public Unreal Engine skills for Claude Code and the official UE 5.8 Unreal MCP documentation. Keep changes aligned with current official Epic and OpenAI documentation when behavior changes.
