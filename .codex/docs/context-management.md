# Context Management

The files are the memory, not the conversation.

- `production/session-state/active.md` is a short checkpoint (~3–5 KB):
  current scope, accepted work, authorities, known issues, next steps. Update
  it after a milestone, decision, or test result. Move finished detail to
  `production/session-state/history/`. The session hook warns past 5 KB.
- After compaction, a crash, or a new session: read `active.md`, then only the
  files it names for the current task.
- For long documents, write each approved section to the file as you go so
  the conversation can be compacted safely.
- Delegate wide searches (>5k tokens of reading) to a subagent with full
  context in the prompt; read 1–2 known files directly.
- When compacting, keep: modified files and why, decisions made, test results,
  open blockers, and the current step.
