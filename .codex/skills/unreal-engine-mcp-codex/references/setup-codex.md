# Codex Setup for Official Unreal MCP

Read this when a project is not yet wired to Codex through Unreal Engine 5.8+ `ModelContextProtocol`.

## Goal

Set up three things:

1. Enable the Unreal MCP (`ModelContextProtocol`) and All Toolsets (`AllToolsets`) plugins.
2. Start the editor MCP server consistently.
3. Configure Codex to connect to the streamable HTTP endpoint.

## 1. Confirm the Project Root

Walk upward from the current directory until you find:

- `*.uproject` for installed/launcher engine projects.
- `GenerateProjectFiles.bat`, `GenerateProjectFiles.sh`, or `GenerateProjectFiles.command` for engine source roots.

Do not use a bare `Engine` directory as the only root signal.

On Windows, run this skill's probe when uncertain:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\.codex\skills\unreal-engine-mcp-codex\scripts\check_unreal_mcp.ps1 -Path .
```

## 2. Enable Unreal MCP and Toolsets

Preferred path: ask the user to enable **Unreal MCP** and **All Toolsets** in Edit > Plugins, then restart the editor. All Toolsets loads Unreal's default Toolsets; Toolset Registry is enabled as a dependency.

When directly editing an authorized `.uproject`, confirm its exact path first, then ensure the `Plugins` array contains both entries:

```json
{
  "Name": "ModelContextProtocol",
  "Enabled": true
},
{
  "Name": "AllToolsets",
  "Enabled": true
}
```

If either entry exists with `Enabled` false, flip only that value. Do not rewrite unrelated project metadata.

## 3. Start the MCP Server

Manual start from the Unreal Editor console:

```text
ModelContextProtocol.StartServer
```

Optional port override:

```text
ModelContextProtocol.StartServer 8000
```

Persistent auto-start lives in the per-user editor settings file under the project:

```text
<Project>/Saved/Config/<Platform>Editor/EditorPerProjectUserSettings.ini
```

Add or update:

```ini
[/Script/ModelContextProtocolEngine.ModelContextProtocolSettings]
bAutoStartServer=True
ServerPortNumber=8000
ServerUrlPath=/mcp
```

The default endpoint is:

```text
http://127.0.0.1:8000/mcp
```

Keep it loopback-only unless the user explicitly accepts the security risk.

## 4. Generate or Merge Codex Config

Preferred from the running editor:

```text
ModelContextProtocol.GenerateClientConfig Codex
```

Use `All` only when the user wants configs for multiple clients:

```text
ModelContextProtocol.GenerateClientConfig All
```

Codex config is TOML. Unreal's Codex writer is write-once and refuses to overwrite an existing `.codex/config.toml`. Do not delete or replace unrelated configuration merely to regenerate it. Inspect the existing file and, with authorization, merge only the Unreal MCP table if it is missing or stale.

Project-scoped Codex config:

```toml
[mcp_servers.unreal-mcp]
url = "http://127.0.0.1:8000/mcp"
enabled = true
required = false
startup_timeout_sec = 10
tool_timeout_sec = 120
default_tools_approval_mode = "prompt"
```

Equivalent CLI registration:

```powershell
codex mcp add unreal-mcp --url http://127.0.0.1:8000/mcp
```

Use project-local `.codex/config.toml` only for trusted projects. Use user-level `~/.codex/config.toml` only when project scoping is unsuitable. Codex clients share these configuration layers.

## 5. Verify

After Unreal Editor is running:

1. Confirm Unreal MCP and All Toolsets are enabled, then check Output Log for `LogModelContextProtocol` startup/bind messages.
2. Restart or reconnect Codex.
3. In Codex, inspect active MCP servers with `/mcp` or `codex mcp list`.
4. Confirm Unreal exposes either:
   - Tool-search meta-tools: `list_toolsets`, `describe_toolset`, `call_tool`.
   - Or eagerly advertised Unreal tool schemas if tool-search mode is off.
5. Use `list_toolsets` to confirm the expected domain Toolsets are loaded.
6. Ask a read-only smoke question first, such as current selection or actor listing.

## First Safe Prompt

Use a read-only prompt before mutating content:

```text
Use $unreal-engine-mcp-codex to connect to Unreal MCP and list the available toolsets. Do not modify assets.
```
