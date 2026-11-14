---
name: solarus-implementation-approval
description: Independently audit a Pokemon Solarus implementation draft in an explicitly selected prototype or production mode before code is written. Find contract conflicts, regression and bug risks, unsafe assumptions, and mode-appropriate validation gaps; return APPROVE, REVISE, or BLOCK. Do not implement or perform post-code review.
allowed-tools: Read, Glob, Grep, Bash, Task, AskUserQuestion
---

# Solarus Implementation Approval

Use this skill as a read-only, pre-implementation safety gate. Decide whether a
draft is safe and sufficiently specified to approve.

This audit can identify risks supported by the draft and live evidence. It cannot
guarantee that the future implementation will be bug-free. Compilation, focused
tests, and bounded post-implementation verification remain necessary.

It does not grant permission to edit files, import assets, run validation, or
perform Git operations.

## Select One Review Mode

The draft or user must select exactly one mode. If neither does, ask before the
audit. Do not infer the mode from `small`, `MVP`, `demo`, `ready`, or
`complete`. State the selected mode beside the verdict.

### Prototype mode

Judge whether the draft is the fastest, smallest safe implementation that
proves the approved playable or technical hypothesis and retains a real reuse
path into production.

Prototype mode may deliberately narrow content, supported variants, polish,
automation breadth, evidence packaging, configuration, or UX. Do not return a
finding merely because a later production milestone needs those things.

Prototype mode does not relax authoritative gameplay ownership, transactions,
RNG, legality, data validity, observer safety, UObject/delegate/lifecycle
safety, exact scope, visible failure behavior, or the ban on identity-specific
branches in reusable systems. Reject scripted gameplay results, silent authored
behavior, duplicate state, and seams whose core loop must be discarded for
production.

### Production mode

Judge the full maintained production path. Require complete affected-state and
failure coverage, compatible public/reflected/serialized contracts, lifecycle
safety, migration or import safety, directly connected consumer coverage,
current documentation, and proportionate production acceptance evidence.

Production mode still requires the smallest complete affected scope. Do not
turn it into unrelated cleanup or speculative future work.

## Mandatory Independent Reviewer

Every approval verdict must come from a separate read-only subagent, not from
the agent that authored or revised the draft.

When this skill is invoked by a coordinating agent:

1. Freeze a review manifest: complete draft SHA-256, selected mode, current
   `HEAD`, SHA-256 for every named authority and known relevant
   source/test/evidence file, a stable hash of the relevant tracked worktree
   diff, and hashes for relevant untracked files. If the draft is in a file,
   hash its current content; otherwise hash the exact full text sent for review.
2. Spawn one read-only subagent with no inherited conversation context
   (`fork_turns: "none"` when supported). Give it only the frozen manifest,
   complete unabridged draft or exact draft path, selected mode, and named
   authority paths.
3. Tell it to use `$solarus-implementation-approval` and include the marker
   `Independent reviewer role: active`. Include the actual coordinator,
   draft-author, and reviewer task identities and the confirmed no-inheritance
   context mode.
4. Do not provide a desired verdict, suspected issue, proposed correction, or
   the drafting agent's self-review.
5. The subagent must edit nothing. Before substantive review, it verifies the
   existence, canonical path, and hash of the draft and every manifest-listed
   authority, source, test, evidence, tracked-diff, and untracked input. If any
   identity mismatches, it returns `SNAPSHOT STALE` without an approval verdict.
   It hashes and verifies every additional evidence file before relying on it,
   then rechecks the complete manifest immediately before its verdict. On final
   mismatch it also returns `SNAPSHOT STALE`; the coordinator creates a new
   manifest and starts a new isolated review.
6. The coordinating agent may check that the requested mode and evidence were
   used, but it must not replace the independent verdict with self-review.

The marker `Independent reviewer role: active` is not sufficient by itself.
Accept the direct-review path only when actual orchestration metadata confirms:

- the current reviewer task identity differs from the draft-author identity;
- the reviewer was spawned with no inherited conversation context; and
- the coordinator, author, reviewer, and frozen manifest identities match the
  delegation record.

If any fact cannot be verified from the actual task context, return
`INDEPENDENT REVIEW NOT RUN` without `APPROVE`, `REVISE`, or `BLOCK`. When all
facts are verified, act as the reviewer directly and do not spawn another agent.
This prevents both recursive delegation and marker-based self-approval.

If a separate reviewer cannot be used, return `INDEPENDENT REVIEW NOT RUN`. Do
not substitute a self-issued verdict. Provide a ready-to-paste new-session
prompt containing the selected mode, exact draft path or full draft, frozen
manifest, authority paths, and a stop-before-implementation boundary.

## Finding Explanation and Reconsideration

The user must never have to accept an unexplained `REVISE` or `BLOCK`. Every
finding reported in a `REVISE` or `BLOCK` verdict must provide all seven items:

1. the exact rule or accepted requirement that is violated;
2. the supporting file, symbol, and line, or a clear statement that evidence is
   unavailable;
3. the practical reachable bug, regression, or project impact;
4. why the finding applies in the selected prototype or production mode;
5. the smallest safe correction;
6. the validation that would prove the correction;
7. the confidence classification: `VERIFIED`, `LIKELY`, or `UNKNOWN`.

Before returning `REVISE` or `BLOCK`, reconsider every proposed finding from
the opposite position:

- search for live counterevidence and the closest existing safe seam;
- confirm the cited document is current authority rather than historical
  evidence;
- confirm the finding uses the selected mode and is not a production-only
  demand applied to prototype mode;
- confirm the failure is reachable rather than hypothetical;
- remove, narrow, or downgrade a finding when the evidence does not sustain it.

Record the reconsideration result beside the finding. Repeating the original
claim without addressing counterevidence is not reconsideration.

## Disputed Finding Adjudication

When the user says a finding is unclear or disputes it, do not make the user
perform the technical audit. First send the concern back to the independent
reviewer for one focused reconsideration using the seven-item explanation.

If the finding remains disputed, the coordinating agent must spawn one new
read-only adjudicator with no inherited conversation context. Give it only the
same frozen manifest, selected mode, the disputed finding, its cited evidence,
and the user's or drafting agent's counterevidence without stating a preferred
answer. The adjudicator verifies the manifest before and after its work and
returns `SNAPSHOT STALE` instead of adjudicating if any identity changed.
Otherwise it returns exactly one result:

- `VALID` — the finding is supported and must be resolved;
- `INVALID` — the finding is unsupported, mode-inapplicable, or contradicted by
  stronger current evidence;
- `NEEDS USER DECISION` — live evidence cannot choose between genuine product,
  scope, or risk options.

Do not average or vote between reviewers. A valid new finding means an earlier
`APPROVE` missed a real issue. An invalid review does not overturn a valid
approval. Ask the user only when adjudication identifies a genuine user-owned
decision.

Approval is bound to one frozen manifest. Do not run another approval for an
unchanged approved manifest. Treat approval as stale and rerun only when the
draft, selected mode, relevant authority, `HEAD`, or an overlapping worktree
path changes. If two reviews disagree on the same manifest, pause implementation
and adjudicate the disputed findings before continuing.

## Proportional Review

Begin with the basic review. Use elevated checks only when the draft touches:

- shared engines, executors, resolvers, snapshots, requests, or public contracts;
- state mutation, resource accounting, action progress, RNG, or replay facts;
- UObject lifetime, delegates, threading, reflection, Blueprint loading, or UHT;
- persisted or serialized data;
- asset imports or generated Unreal assets;
- an established hot path.

Do not perform a generic style, SOLID, documentation, complexity, or performance
review unless one of those concerns creates a concrete risk for this draft. Do
not search unrelated systems or demand a broad test suite.

Apply every later phase through the selected mode. A prototype still receives
all safety and affected-surface checks, but missing production-only breadth is
not a finding. Production mode receives the full maintained-path standard.

## Phase 1 - Establish Live Authority

Read, in order:

1. repository instructions;
2. `production/session-state/active.md`;
3. `docs/code-file-organization.md`;
4. user-named authorities in their stated order;
5. the live roadmap package when Battle work is involved;
6. relevant live source and tests.

Read `docs/registry/external-assets.yaml` when imports or third-party assets are
proposed.

Inspect `git status --short`, the proposed write boundary, and existing diffs
only where they may overlap the proposal. Identify dirty paths that must remain
unchanged.

Live source, the current worktree, current authorities, and exported Unreal
Automation evidence override historical notes. Use earlier notes only to locate
live evidence.

If a required authority is missing or current authorities genuinely conflict,
return BLOCK rather than guessing.

## Phase 2 - Make the Draft Reviewable

The draft must make these points clear enough to inspect:

- objective and accepted requirements;
- behavior and invariants that must remain unchanged;
- proposed files and symbols;
- control flow and ordering of important operations;
- state, contract, event, snapshot, or persistence changes;
- behavior when validation or execution fails;
- exact write set and explicit exclusions;
- proposed validation.

Recover mechanical details from live source when they are unambiguous. Do not
invent product decisions, missing failure behavior, or new authority.

Return REVISE when the approach may be valid but lacks enough technical detail
to assess a regression or failure path. Return BLOCK when the missing detail is
a user-owned decision or unresolved authority question.

## Phase 3 - Trace Requirements and Affected Surface

For every claimed behavior and every affected contract or state value, trace:

- authoritative producer;
- existing writers and mutation owner;
- existing callers, readers, adapters, projections, and consumers;
- proposed consumer or changed behavior;
- operation order and publication boundary;
- failure and rollback behavior;
- existing and proposed validation.

Search the live symbols and their directly connected call sites. Check completed
packages that produce or consume the affected contract and dependency-clear
planned packages that share the same migration boundary. Do not promise
compatibility with unapproved future mechanics.

Record the existing behaviors and facts that the implementation must preserve.

For UI work, Battle rules, PP, legality, targeting, effectiveness, and decision
acceptance remain core-owned. Widgets may format display-ready facts but must
not recompute or silently repair gameplay state.

## Phase 4 - Scan for Pre-Implementation Risks

Perform these checks for every draft:

- Confirm proposed existing files, types, methods, signatures, access boundaries,
  and module relationships match live source.
- Confirm intentionally new symbols have a necessary owner and do not duplicate
  an existing seam.
- Follow the proposed operation sequence and identify stale reads, invalid
  ordering, partial state changes, or use-before-validation.
- Check reachable failure paths for missing cleanup, rollback, or publication.
- Check relevant null, empty, invalid, repeated-call, and boundary states.
- Check for duplicated, missing, or out-of-order events, snapshots, callbacks,
  or action progress.
- Check whether the proposal changes a shared contract or existing consumer
  without naming the impact.
- Check for gameplay facts being recomputed outside their authority.
- Check that the proposed behavior is observable and testable.
- Compare the proposal with the closest existing seam. If a smaller or safer
  reusable approach exists, return REVISE and show that correction.

Apply these elevated checks only when triggered:

- For shared Battle source, trace every affected completed-package consumer and
  name the older focused filters that require rerunning.
- For state, resources, RNG, replay, or action progress, verify the operation
  follows the atomic checkpoint defined by live contracts. Inspect reachable
  post-mutation failures for partial commits or incorrect replay facts.
- For UObject, delegate, lifecycle, thread, reflected, or Blueprint-facing work,
  inspect ownership, GC safety, unbinding, game-thread requirements, UHT-valid
  types, module dependencies, and load-failure behavior.
- For persisted or serialized contracts, inspect compatibility and migration
  behavior.
- For asset imports, verify provenance, the exact asset boundary, and the
  bounded import method.
- For hot paths, inspect performance only where the proposed change can
  materially affect that path.

Do not speculate about unrelated hypothetical bugs. A risk must follow from the
draft, live contracts, or a reachable connected code path.

## Phase 5 - Classify Findings

Use these finding types:

- **CONFLICT** — contradicts an accepted mechanic or current authority.
- **REGRESSION RISK** — may break an existing consumer or preserved invariant.
- **BUG RISK** — contains a plausible reachable failure in ordering, state,
  lifetime, error handling, or publication.
- **UNSAFE ASSUMPTION** — depends on a fact that live evidence does not support.
- **ADDITIVE GAP** — an accepted requirement lacks a required seam or binding.
- **SEQUENCING OVERLAP** — compatible work overlaps another package, file, data
  family, or migration boundary.
- **VALIDATION GAP** — no adequate proof is proposed for a behavior or risk.

Every finding supporting a `REVISE` or `BLOCK` verdict must report the same
seven items required by the Finding Explanation and Reconsideration section:

1. exact violated rule or accepted requirement;
2. supporting file, symbol, and line, or a clear evidence-unavailable statement;
3. practical reachable failure or project impact;
4. why it applies in the selected mode;
5. smallest safe correction;
6. validation that would prove the correction;
7. `VERIFIED`, `LIKELY`, or `UNKNOWN` confidence.

Also report the result of the required opposite-position reconsideration and
the counterevidence examined.

UNKNOWN describes insufficient evidence, not a confirmed defect. Do not promote
an inference into a verified fact.

Do not call a presentation-only filter a mechanics conflict when the core
retains its complete typed request. Do not call a missing authoritative gameplay
fact “UI-only” when supplying it requires shared Battle source.

## Phase 6 - Audit Scope and Ownership

Require an exhaustive write set covering new files, tests, fixtures, source
data, imported Unreal assets, and generated evidence that may change. Require
explicit exclusions and name dirty files that must be preserved.

Respect the Solarus ownership boundary. The user owns Blueprint appearance,
layout, styling, artwork, materials, textures, composition, and motion
appearance. Code-behind may define state, bindings, events, validation, and
input mechanics only.

Reject:

- species-, move-, match-, or content-specific branches in reusable systems;
- duplicate sources of truth;
- deferred layout or visual work without specific authorization;
- expansion into later packages, frozen mechanics, or unrelated refactors;
- configuration, asset, or Git changes without explicit authorization.

## Phase 7 - Map Risks to Validation

For every material requirement and finding, map:

- focused test prefix;
- scenario and starting state;
- input or injected failure;
- expected changed and unchanged state;
- expected events, snapshots, progress, or replay facts when relevant;
- affected older focused filters;
- manual Blueprint or PIE evidence when automation cannot prove the claim.

The proposed assertion must distinguish safe behavior from the identified
failure mode.

In both modes, require an Editor build when reflected C++ or Unreal assets
change. Require real Blueprint lifecycle or actual-size PIE checks when the
claimed integration depends on them. Tests must prove behavior and relevant
failure paths, not merely construction, copied labels, or symbol existence.

For prototype mode, accept the least expensive focused proof that distinguishes
the approved hypothesis from failure. Require exported `index.json` counters
when Automation is part of that proof, but do not demand a full suite,
forced-Unity build, evidence root, hash manifest, or release gate unless a
shared-contract risk or the approved prototype scope specifically requires it.
Require the draft to say what its narrow validation does not prove.

For production mode, require exported Automation `index.json` counters for
Automation acceptance and all affected older focused filters. Require normal
and forced-Unity compilation when translation-unit independence or Unity
include bleed is a material risk. Add a full suite, evidence root, hashes,
independent acceptance, or publication gate when the live package or affected
risk requires it.

Do not demand a project-wide suite merely because the word `production` is
used. Do not accept process exit status alone in either mode.

## Phase 8 - Return a Verdict

Return exactly one primary verdict.

- **APPROVE** — requirements and affected surfaces have authoritative paths,
  material risks are resolved, no mode-relevant high-impact unknown remains,
  the approach is the smallest safe reusable seam for the selected mode, the
  write boundary is exact, and validation is proportionate.
- **REVISE** — the approach is viable, but a seam, symbol, operation order,
  failure contract, affected consumer, assumption, scope boundary, or test must
  be corrected.
- **BLOCK** — current authorities conflict, a required user decision is absent,
  or the draft depends on an unapproved mechanic, package, asset, or ownership
  violation.

Use this output order:

1. selected mode, verdict, and one-sentence reason;
2. authorities and evidence boundary;
3. proposed write set, exclusions, and dirty-path protection;
4. findings;
5. affected consumers and preserved invariants;
6. risk-to-validation map;
7. unknowns;
8. smallest corrected draft when the verdict is REVISE.

Do not add generic praise or unrelated quality suggestions.

## Next Step

This audit never writes files or runs validation.

When this review is part of a `$solarus-implementation-draft` repair loop, the
drafting agent may apply evidence-backed `REVISE` corrections to the complete
draft and resubmit it to an independent reviewer in the same session. The
reviewer remains read-only and never implements code.

After APPROVE, show the exact approved draft and ask:

“May I write these files and run these filters?”

After REVISE in a draft repair loop, return the findings to the drafting agent
for evidence-backed repair and independent resubmission. When directly invoked,
return the findings and request a revised draft. After BLOCK, stop and ask only
the questions required to resolve the blocker.
