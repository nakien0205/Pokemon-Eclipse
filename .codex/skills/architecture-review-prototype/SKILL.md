---
name: architecture-review-prototype
description: Review the smallest durable architecture for the current usable or playable milestone. Checks current correctness and one upgrade seam without requiring future systems or a production-wide audit.
allowed-tools: Read, Glob, Grep, Write, Task, AskUserQuestion
---

# Architecture Review Prototype

Use this skill for a decision being promoted into the playable foundation. For a disposable spike, review only safety and learning results. For release, full traceability, or broad cross-system architecture review, use architecture-review-production.

Syntax: /architecture-review-prototype [current-milestone | single-adr PATH | single-gdd PATH] [--review solo|lean|full]

Prototype review is a focused, read-only check of whether the current milestone
can be implemented and extended without predictable architectural scrap. It is
not an exhaustive audit of the final game.

It protects current correctness and a real upgrade seam while refusing work
whose only benefit belongs to a future feature.

## P0. Set the certainty boundary

Read project instructions and current session state first. Current accepted
authority outranks old plans and reports.

Define the exact player-visible or usable outcome under review. State:

- current milestone and acceptance authority;
- target ADR or architecture boundary;
- directly affected owner, producer, consumer, and data/control flow;
- current non-goals and user-owned areas;
- whether implementation exists yet; and
- which claims can be checked only during later build, test, or runtime work.

If the target path or current authority is missing or ambiguous, ask one focused
question and do not invent the scope.

## P1. Load only evidence that can change the verdict

Default prototype evidence:

1. project instructions, active state, and repository index;
2. current accepted design for the milestone;
3. the target ADR or proposed decision;
4. directly relevant architecture-registry entries and overlapping ADRs found
   by search;
5. directly affected public contracts, ownership boundaries, adapters,
   composition points, and focused tests when implementation claims are in
   scope; and
6. pinned engine/module references only when a decision depends on
   version-sensitive engine behavior.

Do not read every GDD, ADR, architecture record, future roadmap document,
historical report, implementation module, or test suite. Do not load the
production error-taxonomy reference in prototype mode.

A future roadmap item may be inspected only far enough to name the nearest
likely change trigger used by the seam test. It does not become an acceptance
requirement and cannot justify implementing its framework now.

Record missing evidence only when it prevents a current check. The absence of a
production artifact is not a prototype defect unless current authority requires
that artifact.

## P2. Run the eight prototype checks

Evaluate every row. Use `PASS`, `ISSUE`, `ADVISORY`, `UNVERIFIED`, or
`NOT APPLICABLE` with short evidence.

| Check | Prototype question |
|---|---|
| 1. Current value and scope | Is this the smallest boundary that enables the current usable/playable result, with future work excluded? |
| 2. Authority and ownership | Is there exactly one owner for important state and mutation, with no bypass or duplicate source of truth? |
| 3. Data and invariants | Are the current identities, required fields, validity rules, and stale/invalid behavior implementable? |
| 4. Interfaces and flow | Are current producer, boundary, consumer, ordering, and result clear enough to implement? |
| 5. Lifecycle and failure | Are startup/readiness, normal flow, current failure/fallback, reset/re-entry, and teardown covered only where this decision affects them? |
| 6. Engine and delivery | Are version-sensitive engine, module, reflection, cooking, threading, build, or platform claims supported when applicable? |
| 7. Focused validation | Can focused tests plus relevant build/runtime or PIE proof validate the current responsibility? |
| 8. Evolutionary seam | Can the nearest likely change be added or substituted at one bounded seam without moving authority or rewriting unrelated consumers? |

Do not turn `NOT APPLICABLE` rows into work. Explain why they do not affect the
current scope.

## P3. Test the seam without designing the future

Use one nearest likely change trigger as a thought experiment. Identify:

- what remains stable;
- what implementation, policy, adapter, data source, or configuration changes;
- which current callers remain unchanged; and
- which focused proof must continue to pass.

The seam is sufficient when future work is localized and authoritative
ownership remains intact. It does not need the future interface, data model,
factory, plugin system, or generalized framework today.

Record a current issue when predictable next-step expansion would require
deleting the current owner, moving state authority, replacing a broadly consumed
contract, changing unrelated consumers, or adding content-specific branches to
a generic runtime and a small seam can avoid that outcome now.

Record only an advisory when the concern is optional elegance, broader scale,
production hardening, or a later feature that the current design does not
foreclose.

## P4. Classify findings by current impact

Each finding gets a stable ID and one class:

| Class | Meaning | Verdict effect |
|---|---|---|
| `BLOCKER` | Current milestone cannot be implemented safely or contradicts accepted authority | `FAIL` |
| `REQUIRED CORRECTION` | Current contract, ownership, failure behavior, validation, or seam is incomplete but locally fixable | `CONCERNS` unless it makes implementation unsafe, then `FAIL` |
| `EVIDENCE GAP` | A claim needed for the current milestone cannot be verified | `CONCERNS` or `FAIL` according to current impact |
| `ADVISORY` | Improvement for later scale, polish, or production; current milestone remains sound | Does not block `PASS` |

For every non-advisory finding, record:

- exact evidence;
- practical impact on the current milestone;
- the violated current rule or missing fact;
- the smallest correction;
- focused validation for that correction; and
- owner decision needed, if any.

Keep advisories to a short debt note with a trigger. Do not create a detailed
implementation plan, story, ADR, framework, or validation burden for advisory
future work.

Do not use generic style, SOLID, theoretical performance, or speculative scale
concerns as blockers without a reachable current failure.

## P5. Apply the review limit

- `solo`: perform the eight checks and seam test locally.
- `lean`: add one focused challenge when a second view materially improves a
  real ownership, lifecycle, engine, or public-contract decision.
- `full`: use independent reviewers when available, but keep their evidence and
  findings inside the prototype scope.

Do not automatically summon engine, security, UX, performance, data, or other
specialists. Use one only when the current decision actually crosses that
boundary. Never ask presentation specialists to reassess user-owned visual or
audio choices without explicit scope.

Use one review, one required correction pass, and one confirmation pass. A
further loop needs a named unresolved `BLOCKER`, current correctness defect,
data-loss/security/serious-stability risk, or violation of accepted current
authority.

## P6. Issue the compact verdict

Use exactly `PASS`, `CONCERNS`, or `FAIL`:

- `PASS`: the current milestone is implementable; current authority, ownership,
  failure behavior, validation, and evolutionary seam are sufficient. Advisory
  future debt may remain.
- `CONCERNS`: no blocker is proven, but a required current correction or
  current evidence gap remains.
- `FAIL`: a blocker, unsafe authority/ownership defect, current contradiction,
  or required missing evidence prevents implementation.

Prototype `PASS` means fit for the declared prototype scope. It is not
production certification and not a promise that future implementation has no
bugs.

Use this output:

```text
## Prototype Architecture Review
Mode: prototype
Focus: [current-milestone/single-adr/single-gdd]
Current outcome: [usable/playable result]
Evidence read: [exact paths]
Excluded: [future and unrelated surfaces]

### Eight Checks
[one row per check with result and evidence]

### Evolutionary Seam
Trigger: [nearest likely change]
Stable: [boundary/owner]
Change point: [bounded replaceable/additive side]
Result: [PASS/ISSUE/UNVERIFIED]

### Findings
[all blockers, required corrections, evidence gaps, then brief advisories]

### Verdict: [PASS/CONCERNS/FAIL]
[plain reason tied to current milestone]

### Smallest Next Action
[one correction or implementation handoff; do not expand scope]
```

## P7. Write and handoff

Analysis is read-only. Do not modify the reviewed ADR, GDD, code, registry,
session state, or Git state.

If the user asks for a saved report, show the complete draft and exact path,
then ask `May I write this prototype architecture review to [path]?` A direct
request naming the report path counts as approval for that exact write.

After `PASS`, hand off to the current milestone's implementation route and
focused validation. After `CONCERNS` or `FAIL`, name only the smallest required
decision or correction. Do not open production remediation work unless the user
selects production mode.

Stop when the compact verdict and smallest next action are delivered.

