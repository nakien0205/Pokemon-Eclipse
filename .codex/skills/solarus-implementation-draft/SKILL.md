---
name: solarus-implementation-draft
description: Create a complete, pre-code Pokemon Solarus implementation draft in an explicitly selected prototype or production mode. Use when a decided design must be translated into an exact file, contract, failure, and validation plan before solarus-implementation-approval or implementation.
allowed-tools: Read, Glob, Grep, Bash, Task, Write, Edit, AskUserQuestion
---

# Solarus Implementation Draft

Create the smallest complete implementation draft that another session could
implement without inventing product decisions. This skill drafts work; it does
not authorize or implement source, assets, tests, configuration, documentation,
or Git changes.

Return the draft in the conversation by default. Before writing it to a file,
show the exact path and ask, “May I write this implementation draft?”

## Select One Mode

The user must select exactly one mode:

1. **Prototype mode** — reach the approved playable learning goal through the
   fastest, smallest seam that can be reused or cleanly extended in production.
2. **Production mode** — specify the complete production-quality change and all
   validation required by its affected surface.

If the mode is absent or ambiguous, ask before drafting. Do not infer it from
words such as `small`, `MVP`, `demo`, `ready`, or `complete`.

Read only the selected mode reference:

- Prototype mode: [references/prototype-mode.md](references/prototype-mode.md)
- Production mode: [references/production-mode.md](references/production-mode.md)

Print the selected mode at the top of the draft and preserve it through every
review revision.

## Establish Live Authority

Read, in order:

1. repository instructions;
2. `production/session-state/active.md`;
3. `docs/code-file-organization.md`;
4. user-named authorities in their stated order;
5. the live roadmap package for Battle work;
6. directly relevant live source, tests, and current exported evidence.

Read `docs/registry/external-assets.yaml` before proposing any third-party asset
use or import. Inspect `git status --short` and relevant existing diffs so the
draft protects unrelated work.

Live source, current authorities, the worktree, and current exported evidence
override historical reports. Use history only to locate current evidence or to
identify an explicitly preserved contract.

If current authorities conflict with each other or with the live prototype,
stop immediately. Show each conflict in plain terms and ask the user which
authority or behavior should win. Do not draft through an unresolved conflict.

## Resolve the Implementation Boundary

Trace the requested behavior from its authoritative producer through every
writer, caller, adapter, projection, presenter, and test that the change can
affect. Prefer an existing seam when it is safe. Introduce a new seam only when
the current design requires one.

For Battle work, preserve:

- one authoritative `FBattleEngine` state and transaction owner;
- core ownership of legality, PP, targeting, RNG, damage, events, snapshots,
  replay facts, fainting, and outcomes;
- action, mutation, event, projection, and publication order;
- observer-safe information boundaries and stale-identity checks;
- generic code without Pokemon-, move-, match-, or scenario-specific branches;
- the user's ownership of Blueprint appearance, layout, art, materials,
  textures, composition, and motion appearance.

Do not use a prototype label to permit a second state owner, scripted gameplay
results, silent feature behavior, unsafe lifetime handling, or a dead-end seam.

## Produce a Complete Draft

Return one complete, paste-ready draft containing:

1. title, selected mode, status, and bounded objective;
2. accepted requirements and user decisions;
3. live authorities and starting-state evidence;
4. exact write set, including new and modified source, tests, source data,
   Unreal assets, documents, and expected generated evidence;
5. one responsibility for every proposed file, with local/shared helper
   ownership and any line-count organization decision required by
   `docs/code-file-organization.md`;
6. affected symbols, callers, consumers, and public or reflected contracts;
7. state owner, transaction boundary, RNG use, event/snapshot/replay order, and
   important control flow;
8. ordered implementation steps detailed enough to avoid design guesses;
9. null, invalid, repeated-call, lifecycle, rejection, rollback, and visible
   failure behavior relevant to the change;
10. preserved behavior and explicit exclusions;
11. exact validation mapped to every material requirement and risk;
12. dirty paths that must remain unchanged, stop conditions, and Git boundary;
13. remaining user decisions or evidence gaps.

Do not shorten a draft by omitting implementation-critical details. `Smallest`
means the narrowest safe scope, not a short document.

## Optional Independent Approval and Repair Loop

When the user asks to check, approve, or repair the draft in the same session,
the drafting agent must not review its own work as the approval authority.

1. Freeze a review manifest. Record the complete draft SHA-256, selected mode,
   current `HEAD`, SHA-256 for every named authority and known relevant
   source/test/evidence file, a stable hash of the relevant tracked worktree
   diff, and hashes for relevant untracked files. If the draft is in a
   user-approved file, hash that file; otherwise hash the exact full draft text
   sent for review.
2. Spawn a separate read-only subagent with no inherited conversation context
   (`fork_turns: "none"` when supported). Give it only the frozen review
   manifest, complete draft or exact draft path, selected mode, named authority
   paths, the instruction to use `$solarus-implementation-approval`, and the
   marker `Independent reviewer role: active`. Include the actual coordinator,
   draft-author, and reviewer task identities plus the confirmed context mode.
3. Do not tell the reviewer the desired verdict, suspected findings, or how the
   draft should be fixed.
4. The reviewer must edit nothing. Before substantive review, it verifies the
   existence, canonical path, and hash of the draft and every manifest-listed
   authority, source, test, evidence, tracked-diff, and untracked input. Any
   mismatch returns `SNAPSHOT STALE` without a verdict. It hashes and verifies
   any additional evidence before relying on it, then rechecks the complete
   manifest immediately before returning `APPROVE`, `REVISE`, or `BLOCK`.
5. For `REVISE`, correct the complete draft within the current session using
   only evidence-backed findings, then send the full revised draft back for an
   independent review pass with a new draft hash.
6. Continue until `APPROVE`, a real user-owned decision causes `BLOCK`, or no
   evidence-backed progress is possible. Ask the user only for decisions that
   cannot be recovered from live authority.

Do not rerun approval after `APPROVE` for the same frozen manifest. Reapproval is
required only when the draft, selected mode, relevant authority, `HEAD`, or an
overlapping worktree path changes.

If the same finding repeats after a claimed correction, or two reviewers return
different verdicts for the same manifest, stop the automatic repair loop. Use
the approval skill's finding-reconsideration and adjudication protocol rather
than voting, averaging verdicts, or repeatedly rewriting the draft.

If subagent review is unavailable, return `INDEPENDENT REVIEW NOT RUN`. Do not
substitute self-review or claim approval. Give the user a ready-to-paste prompt
for a new session that names the selected mode, exact draft path or full draft,
frozen manifest, authority paths, and the requirement to invoke
`$solarus-implementation-approval` without implementing anything.

Approval of the draft remains separate from permission to implement it. After
an independent `APPROVE`, show the final exact write and validation boundary and
ask for implementation authorization.
