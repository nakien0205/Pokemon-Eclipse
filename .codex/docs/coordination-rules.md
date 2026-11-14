# Agent Coordination Rules

1. **The user decides**: There are no director or producer agents. Design,
   architecture, scope, and visual decisions go to the user.
2. **Consultation**: Agents may consult each other but must not make binding
   decisions outside their domain.
3. **Conflict Resolution**: When two agents disagree, escalate to the user.
4. **No Unilateral Cross-Domain Changes**: An agent must never modify files
   outside its designated directories without explicit delegation.

## Model Tiers

Use the smallest model that fits: a fast model for read-only lookups and
formatting, the default model for implementation and single-system analysis,
and the strongest model for multi-document synthesis or high-stakes review.

## Subagents vs Agent Teams

### Subagents (current, always active)
Spawned within a single session. Subagents share the session's permission
context and return results to the parent. If two subagents' inputs are
independent, spawn them in parallel.

### Agent Teams (experimental — opt-in)
Multiple independent Claude Code *sessions* running simultaneously, coordinated
via a shared task list. Each session has its own context window and token budget.
Requires `CLAUDE_CODE_EXPERIMENTAL_AGENT_TEAMS=1` environment variable.

**Use agent teams when**:
- Work spans multiple subsystems that will not touch the same files
- Each workstream would take >30 minutes and benefits from true parallelism
- The user needs to coordinate 3+ specialist
  sessions working on different epics simultaneously

**Do not use agent teams when**:
- One session's output is required as input for another (use sequential subagents)
- The task fits in a single session's context (use subagents instead)
- Cost is a concern — each team member burns tokens independently

**Current status**: Opt-in via `CLAUDE_CODE_EXPERIMENTAL_AGENT_TEAMS=1`. Document first usage here when adopted.

## Parallel Task Protocol

When an orchestration skill spawns multiple independent agents:

1. Issue all independent Task calls before waiting for any result
2. Collect all results before proceeding to dependent phases
3. If any agent is BLOCKED, surface it immediately — do not silently skip
4. Always produce a partial report if some agents complete and others block
