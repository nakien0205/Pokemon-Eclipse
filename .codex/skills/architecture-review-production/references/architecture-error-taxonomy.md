# Architecture Review Error Taxonomy

Use this reference as the mandatory closed checklist for
'.codex/skills/architecture-review-production/SKILL.md'. Read it before the exhaustive
cross-document audit. The taxonomy is deliberately broad, but it is not a
claim that a document review can discover defects in absent or future code.
The open-ended challenge pass remains mandatory.

For every applicable row, record 'PASS', 'ISSUES FOUND', 'NOT APPLICABLE' with a
reason, or 'UNVERIFIED' with the missing evidence. Attach exact source paths
and sections to every issue.

## A. Evidence, authority, and scope

- Missing, unreadable, truncated, malformed, stale, duplicated, or ignored
  source documents.
- Unclear authority order or a historical document overriding current state.
- Broken links, references to nonexistent files/symbols, and unsupported
  assumptions presented as facts.
- Scope drift: a decision or requirement is silently included or excluded.
- Dirty or generated evidence mistaken for authoritative hand-authored input.

## B. Requirements and design intent

- Functional requirement omitted, duplicated, contradictory, or incorrectly
  classified as a preference.
- Non-functional requirement omitted: performance, memory, timing, storage,
  bandwidth, security, accessibility, localization, operations, or release.
- Negative requirement or non-goal lost during decomposition.
- Formula, constant, unit, threshold, default, or boundary condition missing.
- Requirement wording changed without stable-ID reuse or revision evidence.
- Requirement is ambiguous, untestable, impossible, or dependent on an open
  design decision.

## C. Traceability and decision records

- Requirement has no ADR, only partial coverage, or an ADR that does not
  actually define the behavior.
- ADR is orphaned, duplicated, superseded, deprecated, status-inconsistent,
  missing required sections, or linked to stale TR-IDs.
- Story, test, or evidence claims a contract not present in the GDD or ADR.
- Architecture document, systems index, registry, and ADR disagree about
  system identity, ownership, layer, or implementation status.
- Required decision is recorded without an owner, dependency, acceptance
  condition, or verification method.

## D. Ownership, data, and invariants

- Two modules claim exclusive ownership, or no module owns a state mutation.
- Read/write authority, lifecycle authority, or observer authority is unclear.
- Schema, type, identity, unit, range, default, nullability, or version differs
  across documents.
- Invariant is unstated, unenforced, impossible, or violated by an edge path.
- Mutable state is copied, cached, replicated, or projected without a freshness
  or invalidation rule.
- Public state leaks private information or allows callers to bypass authority.

## E. Contracts and integration

- API, event, callback, signal, command, or data-payload mismatch.
- Missing preconditions, postconditions, error semantics, ownership guarantees,
  ordering, idempotency, reentrancy, or cancellation rules.
- Direct dependency creates an unintended cycle or bypasses the intended
  boundary.
- Producer and consumer disagree on units, lifetime, threading, version, or
  failure behavior.
- Event duplication, loss, reordering, replay, or observer consistency is
  unspecified.

## F. Lifecycle, state machine, and transactions

- Initialization order, dependency readiness, shutdown, teardown, reset, or
  scene/level transition is incomplete.
- State machine has missing transitions, impossible states, illegal input
  paths, or a terminal state with no owner.
- Retry, cancellation, timeout, rollback, compensation, transaction atomicity,
  or partial-failure behavior is missing.
- Save/load, migration, version compatibility, corrupted state, or recovery
  behavior is undefined.
- Resource ownership, cleanup, hot reload, or destruction order is unsafe.

## G. Runtime, concurrency, and determinism

- Race, deadlock, reentrancy, thread-affinity, async lifetime, or lock-order
  hazard.
- Timing, tick order, frame budget, queue order, priority, or latency
  assumption is contradictory or unbounded.
- Nondeterminism, RNG ownership, replay, rollback, replication, or authority
  divergence is not controlled.
- Repeated, delayed, reordered, concurrent, disconnected, or interrupted
  operations produce an unspecified result.
- Boundary inputs create division by zero, overflow, negative values, invalid
  references, unbounded growth, or degenerate behavior.

## H. Engine, platform, and build

- Pinned engine version mismatch or stale documentation.
- API does not exist, has a different signature, is deprecated, or has
  unverified post-cutoff behavior.
- Required module, plugin, package, configuration, build flag, target, or
  platform capability is absent.
- Editor-only behavior is mistaken for runtime/cooked behavior.
- Garbage collection, ownership, lifecycle, serialization, networking,
  replication, rendering, input, UI, audio, asset, or toolchain assumption is
  unsupported.
- Engine limitation or breaking change contradicts a GDD/ADR decision.

## I. Budgets and non-functional quality

- CPU, GPU, memory, storage, bandwidth, latency, load time, or entity-count
  budget is missing, duplicated, or exceeded by combined allocations.
- Scaling behavior, worst-case input, cache invalidation, backpressure, or
  resource exhaustion is not defined.
- Failure observability, logging, metrics, diagnostics, support, or alerting is
  absent for a critical path.
- Acceptance criterion cannot prove the required quality or lacks measurable
  thresholds.

## J. Security, trust, inclusion, and user-facing behavior

- Client/server or local authority boundary permits tampering or privilege
  escalation.
- Save, replay, network, telemetry, personal, or debug data is exposed without
  a trust and privacy rule.
- Input, accessibility, localization, audio, visual, text, or fallback path
  is missing or contradicts the intended behavior.
- User-visible state can disagree with authoritative state without a correction
  or notification contract.

## K. Content and delivery pipeline

- Data schema, defaults, validation, import, cook, packaging, distribution,
  or migration path is incomplete.
- Asset provenance, license, allowlist, naming, dependency, or platform format
  is unresolved.
- Missing, malformed, duplicate, orphaned, or incompatible content is not
  handled safely.
- Tool-generated output is treated as hand-authored authority without a
  reproducible source and recovery path.

## L. Cross-document language and scope

- Same entity, symbol, enum, formula, unit, status, or rule has different
  meaning in different authorities.
- Priority, layer, dependency, ownership, or implementation order conflicts.
- A non-goal is reintroduced by another document.
- A future-content placeholder is treated as implemented scope.
- A decision solves one system by violating another system's explicit
  constraint.

## Open-ended adversarial prompts

After completing A–L, ask:

1. What required state or failure path is not named anywhere?
2. Which assumption would fail if the input were empty, maximal, duplicated,
   delayed, reordered, repeated, corrupted, or unavailable?
3. Which authority would a programmer follow if two documents disagree?
4. What happens during startup, shutdown, retry, migration, and partial failure?
5. Which budget, trust boundary, engine behavior, or user-facing fallback is
   asserted without evidence?
6. Which decision is technically possible but not testable or observable?
7. Which current decision becomes invalid when a deferred dependency arrives?

Each new answer is an issue or a documented 'PASS' rationale. Do not use the
open-ended prompts to avoid recording a clean result for the closed checklist.
