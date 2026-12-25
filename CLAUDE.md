# Pokémon Solarus — Claude Instructions

@AGENTS.md

## Claude-specific

- Run the focused tests for what you changed once. Do not re-run passing tests,
  benchmark, or compare old and new unless the user asks. For risky changes
  (shared BattleEngine code, data migration, hard-to-reproduce bugs), check as
  much as needed.
- Do what was asked. List other work worth doing at the end and leave it alone.
- Think independently: check other agents' objections against the code before
  acting on them or stopping.
- `AGENTS.md` above is the shared rulebook for Claude and Codex. Edit rules
  there, not here, so both tools stay in sync.
- On demand only (do not load by default): `.codex/docs/technical-preferences.md`
  (naming, scope boundary, specialist routing), `.codex/docs/coding-standards.md`,
  `UE.md`.
- Project agents and skills live in `.codex/agents/` and `.codex/skills/`;
  see `.codex/docs/agent-roster.md` and `.codex/docs/skills-reference.md`.
