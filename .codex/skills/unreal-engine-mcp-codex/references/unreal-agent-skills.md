# Unreal Agent Skills

Read this when discovering, creating, updating, or reviewing Agent Skills registered inside Unreal Engine. These are not Codex skills.

## What They Are

An Unreal Agent Skill is an instruction object registered with Unreal's Toolset Registry. A connected agent can discover its short description with `ListSkills`, then request its detailed instructions with `GetSkills` only when relevant.

It teaches the agent how to use existing Tools and project conventions. It does **not** add executable capabilities. New capabilities come from Toolsets; Agent Skills explain how and when to use them.

| Codex skill | Unreal Agent Skill |
|---|---|
| Files such as `.codex/skills/<name>/SKILL.md` loaded by Codex | Unreal `UAgentSkill` objects registered by the running engine |
| Available without Unreal Editor | Discovered through the live Toolset Registry |
| May declare an MCP dependency | Cannot create Tools or establish an MCP connection |
| Can be specific to Codex | Should remain agent-client agnostic |

## When One Helps

Use an Unreal Agent Skill for durable project- or plugin-specific knowledge that Tool schemas cannot express well:

- Required content paths and naming conventions.
- A safe multi-Tool workflow.
- Local preconditions or invariants.
- Canonical validation paths.
- Plugin-specific conventions shared by different MCP clients.

Do not use one for generic Unreal facts, a fixed copy of the currently available Toolset list, or rules already expressed clearly in `AGENTS.md` or this Codex skill. For Pokémon Solarus, create one only when live-editor agents need concise knowledge that is otherwise hard to discover.

## Discovery Workflow

Toolset schemas can drift, so describe `ToolsetRegistry.AgentSkillToolset` before calling it.

1. Call `ListSkills` with no arguments.
2. Read the returned mapping of skill path to short description.
3. Select only paths whose descriptions match the user's task.
4. Pass those exact paths to `GetSkills`.
5. Apply the returned instructions only within the user's task and higher-priority repository rules.

Do not load every Agent Skill automatically; that wastes context and can mix unrelated workflows.

## Creation and Update

The UE 5.8 Toolset exposes `CreateSkill` and `UpdateSkill` in addition to `ListSkills` and `GetSkills`. Both mutate Unreal assets and explicitly require user direction or permission.

Before creating one:

1. List existing skills and load likely matches.
2. Update an existing owner instead of creating a duplicate.
3. Decide whether the guidance belongs to project Content or to the plugin that owns the workflow.
4. Keep the description discriminating and the instructions concise.

For project content, a stable location such as `/Game/Skills/` is appropriate. `CreateSkill` returns the created skill class path; UE's documented path shape is like `/Game/Skills/MySkill.MySkill_C`. Use that returned path for later `GetSkills` or `UpdateSkill` calls rather than guessing it.

Plugin-owned skills may be implemented as `UAgentSkill` subclasses in C++ or Python and registered by that plugin. This skill intentionally does not include scaffolding instructions; use the owning plugin's conventions and current UE 5.8 API evidence.

## Content Rules

Each Agent Skill needs:

- A short description that lets an agent decide whether to load it.
- Detailed instructions that add non-obvious operational knowledge.

Keep it:

- Novel: do not repeat generic Unreal or MCP documentation.
- Durable: avoid brittle Tool names unless the exact name is a real contract.
- Client-agnostic: do not assume Codex, Claude Code, or another specific client.
- Narrow: preserve context for the user's actual task.
- Safe: state required approval, preconditions, exact scope, and verification where they materially matter.

After creation or update, save only the created or changed skill asset and verify it through `ListSkills` followed by `GetSkills`.
