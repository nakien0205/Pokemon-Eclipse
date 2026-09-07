---
name: architecture-decision-prototype
description: Create a compact, durable ADR for the current usable or playable milestone. Use when current work needs one concrete upgrade seam, not a future framework or production-wide architecture.
allowed-tools: Read, Glob, Grep, Write, Edit, Task, AskUserQuestion
---

# Architecture Decision Prototype

Use this skill only for a decision that will survive into the current playable foundation. For disposable spike work, record the experiment result instead. For full architecture, compatibility, release, or cross-system decisions, use architecture-decision-production.

Syntax: /architecture-decision-prototype [title] [--review solo|lean|full]

Prototype mode creates a small, durable decision for the current usable or
playable result. It is not a disposable spike and not a smaller production
architecture exercise.

The decision must satisfy all of these rules:

- solve only the current accepted milestone or explicitly named near-term goal;
- keep one clear owner for important state and mutations;
- reuse accepted systems and contracts unless a current gap proves a change is
  required;
- define only interfaces that current implementation consumes;
- state required failure behavior and focused validation;
- preserve one concrete extension or replacement seam for the most likely next
  accepted change;
- avoid feature-specific branches inside generic shared systems when a bounded
  composition or configuration choice can contain the prototype behavior;
- avoid parallel sources of truth, temporary public contracts, empty
  abstractions, and speculative frameworks.

A hardcoded or temporary choice is acceptable only when it is contained at a
composition root, fixture, or bounded configuration point and can be replaced
without changing authoritative ownership or the current public contract.

"Room to expand" does not mean designing the future system now. It means naming:

1. the likely change trigger;
2. the stable boundary that remains;
3. the replaceable or additive side of that boundary; and
4. the focused proof that a later change did not break the current behavior.

If the proposed prototype would predictably require deleting the current owner,
replacing a broadly consumed contract, or moving state authority merely to add
the next planned capability, reject it and choose the smallest seam that avoids
that rework. Ordinary internal refactoring is not "scrapping" and does not need
a framework in advance.

## P0. Bound the decision

Read only:

1. project instructions and current session state;
2. the repository index or equivalent routing document;
3. the current accepted design authority for the named milestone;
4. directly relevant entries in the architecture registry;
5. directly affected contracts or implementation seams; and
6. an existing ADR only when search shows that it overlaps or constrains this
   decision.

Do not load every GDD, ADR, historical report, future roadmap document, or test
suite. A future roadmap item may be read only far enough to identify a likely
change trigger for the upgrade seam; it does not become a current requirement.

Search for an existing decision on the same topic before assigning a number. If
one exists, offer a bounded update or an explicit superseding ADR. Never create
a silent duplicate.

If the command uses `retrofit PATH`, read that ADR completely, preserve its
existing decisions, and show the exact missing or outdated prototype sections
before editing. Add or revise only the sections the user selects; never replace
the whole ADR silently. A retrofit must not manufacture a future framework just
to make an old document resemble the production template.

## P1. Check locked constraints and real triggers

Extract the current outcome, current non-goals, established state owners,
public contracts, lifecycle guarantees, and forbidden patterns that this
decision actually touches.

Stop and surface a conflict when the proposal would:

- contradict a current accepted authority;
- split authoritative state or mutation ownership;
- change persistence, replay, transaction, security, or broadly consumed public
  contracts without the user explicitly expanding scope; or
- require present implementation of a future feature.

These are real architecture triggers. Style preferences, generic SOLID advice,
possible future scale, or a cleaner framework are not triggers by themselves.

Engine documentation is conditional in prototype mode. Read the pinned version
and only the relevant module reference when the decision depends on a
version-sensitive engine API, module, lifecycle, serialization, cooking,
threading, reflection, or platform behavior. If it does not, record
`Version-sensitive engine dependency: None` and continue. Missing engine
evidence blocks only the affected engine-dependent claim, not unrelated parts
of the ADR.

## P2. Recommend the smallest durable option

Derive a recommendation from the evidence before asking broad questions.
Present a compact confirm-or-adjust proposal containing:

- current problem and why it must be decided now;
- smallest recommended boundary;
- state owner and allowed mutation path;
- current consumer and data/control flow;
- failure behavior required for the current milestone;
- one upgrade seam and its trigger;
- focused validation; and
- exact non-goals.

Consider at most two meaningful alternatives unless the user requests more:

1. the simpler option that fails a current requirement or creates predictable
   scrap; and
2. the more general option that adds unused machinery now.

Explain why the recommendation is the smallest option between them. Do not ask
the user to choose facts already settled by accepted design. Ask only about an
unresolved choice that materially changes ownership, contract, failure
behavior, or the extension seam.

## P3. Run the no-scrap seam test

Use the nearest likely roadmap change only as a thought experiment. Do not
design or specify that future feature.

The seam passes when that change can be handled by adding or replacing a
bounded implementation, policy, adapter, data source, or configuration while
preserving authoritative ownership and current callers.

The seam fails when it requires:

- deleting the current architecture and starting again;
- moving authoritative state to another layer;
- changing unrelated consumers;
- adding branches for specific content inside a generic runtime; or
- keeping two implementations or sources of truth during normal operation.

If it fails, revise only the seam. Do not grow the ADR into the future system.

## P4. Draft the prototype ADR

Use this compact template. Omit rows that are truly not applicable, but never
omit ownership, failure behavior, non-goals, the upgrade seam, or validation.

```markdown
# ADR-[NNNN]: [Title]

## Status
Proposed

## Date
[date]

## Architecture Mode
Prototype - evolutionary minimum for [current milestone]

## Decision Scope
- Current outcome: [usable/playable result]
- In scope: [exact boundary]
- Out of scope: [future and unrelated work]

## Context
[Why this decision is required now and which accepted authority requires it]

## Locked Constraints
- [existing owner, contract, invariant, or engine constraint]

## Decision
[Smallest implementable decision]

### Ownership and Flow
[Owner -> boundary -> current consumer -> result]

### Current Contract
[Only the fields, calls, events, policy, or data needed now]

### Failure Behavior
[Fail-closed, fallback, error, or unavailable behavior required now]

## Upgrade Seam
- Likely trigger: [next accepted change, without designing it]
- Stable boundary: [what remains]
- Replaceable/additive side: [what can change]
- Compatibility proof: [focused check retained later]

## Alternatives Considered
| Alternative | Why not now |
|---|---|
| [too temporary] | [predictable scrap or current defect] |
| [too general] | [unused machinery or delayed playable value] |

## Consequences and Risks
- Positive: [current benefit]
- Trade-off: [accepted limitation]
- Risk and containment: [real current risk]

## Validation Criteria
- [focused automated, build, or runtime proof]
- [player-facing/manual proof when applicable]

## Related Authorities
- [current GDD, registry entry, ADR, or engine reference actually used]
```

Do not mark a new ADR `Accepted` merely because this skill drafted it or a
reviewer liked it. Status changes require the project's actual owner acceptance
rule.

## P5. Apply proportionate review

- `solo`: run the no-scrap seam test and local consistency check only.
- `lean`: add one focused challenge against current correctness, ownership,
  failure behavior, and seam quality. Do not broaden the evidence scope.
- `full`: use independent reviewers when available, but tell them to review the
  compact prototype scope. Full staffing does not turn prototype mode into a
  production design.

Request an engine specialist only when P1 found a version-sensitive engine
claim. Request a technical architecture reviewer only for a real architecture
trigger or explicit `full` review. Advisory future extensibility concerns do
not block a prototype ADR.

Use at most one review, one required correction pass, and one confirmation pass
unless a concrete current blocker remains.

## P6. Approval, write, and handoff

Present the complete ADR draft and exact target path before asking:

`May I write this prototype ADR to [path]?`

The user's direct request to write or revise the named ADR counts as approval
for that exact path; do not ask again unless the path or scope changes.

After writing, propose architecture-registry entries only for current stances
the ADR actually establishes. Do not register speculative future interfaces.
Show the exact candidates and obtain separate approval before changing the
registry.

Do not update GDDs, stories, session state, acceptance status, or Git state
unless the user explicitly includes them.

Recommended next step: run
`/architecture-review-prototype single-adr [path]`. A fresh independent
session is optional for ordinary playable work and required only when a current
authority or genuine production risk says so.

Stop after the requested decision and its proportionate review are complete.

