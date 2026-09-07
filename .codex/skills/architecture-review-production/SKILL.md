---
name: architecture-review-production
description: Perform a full production architecture audit across all in-scope authorities, contracts, lifecycle paths, and traceability evidence.
allowed-tools: Read, Glob, Grep, Write, Task, AskUserQuestion
---

# Architecture Review Production

This skill is a read-only architecture quality gate. It checks the complete
evidence set in scope, records every issue it can detect, and then prepares a
detailed suggested implementation plan for every recorded issue. It does not
implement the plans.

No document-only review can guarantee that a future implementation will contain
no defects. "All possible errors" therefore means all detectable errors in the
declared evidence scope, including evidence gaps and unknowns. The skill must
never convert an unreadable, missing, stale, ambiguous, or unverified input into
a clean result. A high-confidence result is allowed only when the evidence and
the review closure conditions below are complete.

## Production argument modes

- No argument or 'full': review all GDDs, ADRs, the architecture document when
  present, engine references, standards, and traceability inputs.
- 'coverage': run the full requirement extraction and traceability checks. Keep
  unrelated conflict detail concise, but still record every coverage issue.
- 'consistency': run the full cross-document, contract, lifecycle, and scenario
  checks. Keep engine detail to the decisions that can affect consistency.
- 'engine': review every engine-specific ADR and the relevant engine reference
  material. Do not claim that non-engine architecture was reviewed.
- 'single-gdd [path]': review one GDD plus its referenced systems, related ADRs,
  dependencies, and cross-document contracts. Do not silently omit a dependency.
- 'rtm': run the full review and extend the traceability matrix through stories
  and tests.

Focus modes change the evidence scope, not the requirement to report all
findings inside that scope. Do not use a severity ranking or a result summary
as a reason to omit lower-severity, duplicate, process, or evidence findings.

## Issue ledger contract

Create an issue ledger before analysis. Every finding, including an input
failure or an unresolved question, receives a stable ID for this run:

| Field | Required value |
|---|---|
| Issue ID | 'AR-[CLASS]-[NNN]', unique within the review |
| Severity | 'BLOCKER', 'HIGH', 'MEDIUM', 'LOW', or 'INFO' |
| Class | One class from the error taxonomy reference, or 'OTHER' with an explanation |
| Evidence | Exact path plus section, heading, symbol, or line evidence |
| Condition | What is missing, contradictory, stale, ambiguous, or unsafe |
| Impact | What can break or remain unverifiable |
| Confidence | 'CONFIRMED', 'PROBABLE', or 'UNVERIFIED' |
| State | 'OPEN', 'RESOLVED BY EVIDENCE', 'UNVERIFIED', 'DEFERRED', or 'DISPUTED' |
| Plan ID | Exactly one remediation plan ID, or 'UNPLANNED' until Phase 8 |

Do not collapse multiple independent issues into one convenient summary. If one
root cause creates several distinct contract failures, record the root cause
and each affected contract separately, linked by a common note.

## Phase 0: Scope, preconditions, and certainty boundary

1. Parse the argument and resolve the exact in-scope files before drawing a
   conclusion. For 'single-gdd', verify that the target exists. If the target
   is missing, report the exact path, suggest checking 'design/gdd/' or running
   '/design-system', and stop without issuing a verdict.
2. Read the project-local 'AGENTS.md' and
   'production/session-state/active.md' when they exist. Treat current
   project instructions and live state as higher authority than historical
   reports.
3. Define the authority order for this run. At minimum, distinguish:
   - current GDDs and 'design/gdd/systems-index.md';
   - current ADRs and the architecture registry;
   - the pinned engine reference;
   - project technical standards and current roadmap/session state;
   - stories, tests, and exported evidence when 'rtm' or the project contract
     makes them relevant.
4. Mark each input as 'REQUIRED', 'OPTIONAL', or 'OUT OF SCOPE' before reading
   it. An optional file that is absent is not automatically a defect; an
   expected authority that is absent is an evidence issue.
5. Initialize the ledger and an evidence inventory with these states:
   'LOADED', 'MISSING', 'UNREADABLE', 'MALFORMED', 'STALE', 'DUPLICATE',
   'AMBIGUOUS', 'NOT APPLICABLE', or 'OUT OF SCOPE'.
6. Analysis is read-only. Do not write a report, registry, systems index,
   session state, or review log during Phases 0–9.

If scope or authority cannot be determined from the available material, ask a
targeted question before continuing. Do not guess which document is current.

## Phase 1: Load and validate the complete evidence set

### Phase 1a — Summary scan

Use Grep for a cheap inventory of '## Summary' sections and document titles.
This is only a navigation pass; it is never evidence that a document was
reviewed.

### Phase 1b — Full reads

Read every in-scope file completely:

#### Design and system inputs

- every GDD in 'design/gdd/';
- 'design/gdd/systems-index.md';
- referenced concept, narrative, UX, accessibility, localization, economy,
  audio, asset, or live-ops documents when a GDD depends on them.

#### Architecture inputs

- every ADR in 'docs/registry/architecture/';
- 'docs/registry/architecture/architecture.md' when present;
- 'docs/registry/architecture/tr-registry.yaml' when present;
- any architecture index or decision register referenced by the project.

#### Engine and standards inputs

- the pinned engine 'VERSION.md';
- 'breaking-changes.md', 'deprecated-apis.md', and every relevant module file;
- '.codex/docs/technical-preferences.md';
- 'docs/consistency-failures.md' when present;
- project build/configuration or external-asset registries when an architectural
  decision depends on them.

#### Production linkage inputs

- stories under 'production/epics/**/*.md' and their declared TR-IDs when in
  'rtm' mode or when a story is cited by an ADR;
- the test files declared by those stories;
- exported test/build evidence when a document claims a validation result.

Record every path actually read and the count of GDDs, ADRs, architecture
documents, engine references, stories, and tests. A tool output that is
truncated, empty when content is expected, or inconsistent with the file
inventory is 'UNVERIFIED', not 'LOADED'.

For every missing or unreadable required input, add an 'AR-EVIDENCE-*' issue
immediately. Do not proceed as if the missing input were empty or compliant.

## Phase 2: Extract every requirement and constraint

Read each GDD in full and extract every statement that can constrain
architecture. Do not only extract sentences labelled "technical requirement."
Capture:

- functional and gameplay behavior;
- data structures, identity, schemas, types, units, ranges, defaults, and
  nullability;
- state ownership, invariants, transitions, lifecycle, initialization, reset,
  shutdown, and persistence;
- timing, ordering, determinism, concurrency, threading, replication, and
  replay rules;
- cross-system communication, events, callbacks, APIs, dependencies, and
  ownership boundaries;
- engine capability, platform, build, plugin/module, input, rendering, audio,
  UI, and toolchain requirements;
- performance, memory, storage, bandwidth, scalability, and latency budgets;
- security, trust boundaries, permissions, cheat resistance, and data exposure;
- accessibility, localization, content, asset provenance, import/cook, and
  distribution constraints;
- failure, recovery, retry, rollback, migration, versioning, and compatibility;
- observability, diagnostics, analytics, testability, acceptance, and release
  requirements;
- explicit exclusions, non-goals, and negative requirements such as "must not."

Classify each extracted statement as exactly one of:

- 'TECHNICAL REQUIREMENT';
- 'ARCHITECTURAL CONSTRAINT';
- 'NON-FUNCTIONAL REQUIREMENT';
- 'DESIGN PREFERENCE';
- 'NON-GOAL';
- 'OPEN DECISION';
- 'DUPLICATE OR DERIVED STATEMENT'.

Keep design preferences, non-goals, and open decisions in the extraction
record with the reason they are not traceability requirements. A preference
that changes an API, state owner, budget, dependency, or failure behavior is
technical until proven otherwise.

### Stable TR-ID matching

Read 'docs/registry/architecture/tr-registry.yaml' before assigning IDs.

1. Reuse an existing ID when the intent matches, even if wording changed.
2. Assign the next per-system ID only when no intent match exists.
3. If intent is ambiguous, ask whether the statement reuses the old ID or is
   new. Do not silently create a duplicate.
4. Skip entries explicitly marked 'status: deprecated'.
5. Record changed wording and 'revised' dates without renumbering, deleting, or
   overwriting historical IDs.

At the end of this phase, report the full requirements baseline and all
classification decisions. Do not report only uncovered requirements.

## Phase 3: Traceability and artifact integrity

Build a complete matrix from each extracted technical requirement and
constraint to every applicable downstream authority:

| TR-ID | GDD/source | System | ADR | Architecture section | Story | Test/evidence | Status |
|---|---|---|---|---|---|---|---|
| [ID] | [path and section] | [system] | [all relevant ADRs] | [section or —] | [path or —] | [path or —] | [COVERED/PARTIAL/CONFLICT/GAP/UNVERIFIED] |

Use these statuses:

- 'COVERED': explicit decision and sufficient contract evidence exist;
- 'PARTIAL': only part of the requirement is decided or verified;
- 'CONFLICT': authorities prescribe incompatible behavior;
- 'GAP': no authority covers the requirement;
- 'UNVERIFIED': a required source or claim could not be checked;
- 'NOT APPLICABLE': explain why it does not apply to this scope.

Then perform all of the following integrity checks:

1. Every GDD is represented in the systems index, and every systems-index
   entry points to a real or explicitly deferred document.
2. Every ADR identifies its system, status, decision, consequences, dependencies,
   requirements addressed, engine compatibility, and verification assumptions.
3. Every referenced ADR, GDD, story, test, symbol, file, and engine API exists
   or is explicitly marked deferred with an owner and condition.
4. ADR IDs, TR-IDs, system names, enum names, units, terminology, and status
   values are unique and consistent.
5. Every ADR requirement reference points to a current registry entry and does
   not silently refer to a deprecated, superseded, or renamed requirement.
6. Every ADR is either linked to a current requirement/system or explicitly
   justified as cross-cutting. Flag orphaned, duplicated, stale, or
   superseded decisions.
7. Stories and tests do not claim coverage that the ADR or GDD does not define.
   In 'rtm' mode, verify declared test paths exist and classify missing,
   absent, visual, manual, or automated evidence.

## Phase 4: Exhaustive cross-document and contract audit

Read '.codex/skills/architecture-review-production/references/architecture-error-taxonomy.md'
and use it as a closed checklist. For every taxonomy class, record one of
'PASS', 'ISSUES FOUND' with issue IDs, 'NOT APPLICABLE' with a reason, or
'UNVERIFIED' with the missing evidence. A class cannot disappear from the
output because no issue was noticed. Treat every bullet in the reference as a
leaf check: a category cannot be marked clean while one of its leaf checks is
unreviewed.

Compare every relevant GDD, ADR, master architecture section, registry, and
engine reference. Check all applicable forms of error, including:

- competing authority or state ownership;
- schema, type, unit, range, default, nullability, identity, and version
  mismatches;
- API signature, event payload, callback, error, ordering, idempotency,
  reentrancy, and backward-compatibility mismatches;
- lifecycle, initialization, shutdown, reset, migration, and dependency-order
  contradictions;
- state-machine transition gaps, impossible states, illegal states, and
  unhandled edge conditions;
- timing, threading, race, deadlock, determinism, replication, replay, and
  transaction/rollback risks;
- performance, memory, storage, network, scalability, and budget conflicts;
- engine version, module/plugin, deprecation, configuration, build, platform,
  editor/runtime, and API-evidence problems;
- security, trust, permissions, save tampering, privacy, accessibility,
  localization, content, asset provenance, and pipeline gaps;
- observability, testability, acceptance, release, rollback, and operational
  verification gaps;
- terminology, formula, priority, scope, non-goal, and assumption drift.

For each pair or group of documents, state which comparison was performed. If
a true pairwise comparison is impractical because of a tool or input limit,
record the limitation as an evidence issue and do not claim complete coverage.

### Open-ended adversarial pass

After every closed taxonomy leaf has an outcome, run all seven open-ended
prompts in the taxonomy reference verbatim. Record each prompt and its answer
in an 'Open-Ended Prompt Results' table. Each answer must either:

- create one or more issue-ledger entries with exact evidence; or
- record a concrete 'PASS rationale' explaining which checked authorities and
  scenarios support the answer.

Do not treat a prompt as completed because a nearby scenario happened to cover
part of it. In particular, explicitly answer the deferred-dependency and
technically-possible-but-untestable prompts. Merge all new findings into the
ledger before Phase 5 and include every prompt result in the final report.

### Conflict record

Every conflict gets its own ledger entry and this structure:

~~~text
Issue: AR-CONFLICT-[NNN]
Documents: [paths and sections]
Type: [taxonomy class]
Authority A says: [...]
Authority B says: [...]
Impact: [...]
Evidence: [...]
Decision required: [...]
~~~

Do not resolve an architectural disagreement silently. Preserve both positions
and route the decision to the appropriate owner.

## Phase 5: Architecture dimensions and scenario walk

Check all eight architectural dimensions below, even when no master
architecture document exists. If the document is absent, assess the dimension
from the GDDs, ADRs, and registries and record the absence as 'MISSING' or
'NOT APPLICABLE' with a reason; never imply that an absent document was read.

| Dimension | Required questions |
|---|---|
| Scope and layer map | Are all systems, boundaries, layers, dependencies, and non-goals defined? |
| Module ownership | Does exactly one authority own each important state, data set, and mutation? |
| Data model and invariants | Are schemas, identity, units, ranges, defaults, transitions, and invariants implementable? |
| Runtime flow and lifecycle | Are startup, normal flow, ordering, reset, save/load, migration, and shutdown defined? |
| API and integration contracts | Are calls/events, payloads, errors, guarantees, consumers, and versioning explicit? |
| Engine, platform, and budgets | Are engine APIs, modules, platforms, build modes, performance, memory, and tooling supported? |
| Failure, recovery, trust, and inclusion | Are failure paths, rollback, security, persistence, accessibility, localization, and operations covered? |
| Traceability, verification, and open decisions | Does every requirement map to a decision and evidence, with unresolved choices visible? |

Walk representative scenarios for every system and every cross-system boundary:

1. startup and dependency initialization;
2. the primary success path;
3. empty, minimum, maximum, duplicate, invalid, and boundary inputs;
4. interruption, cancellation, timeout, failure, retry, rollback, and recovery;
5. save/load, migration, version change, and corrupted or partial state;
6. concurrent, repeated, reordered, delayed, or replicated operations when
   applicable;
7. shutdown, teardown, hot reload, scene transition, and resource cleanup;
8. content creation, import, cook, packaging, and missing-reference behavior;
9. accessibility, localization, input, audio, and presentation fallbacks when
   those domains are in scope;
10. observability, diagnostics, test setup, and release/rollback paths.

For every scenario, trace producer, consumer, authority, state mutation,
ordering, failure result, recovery action, observability, and verification
evidence. Add an issue for every missing link. A happy-path diagram is not
evidence that its failure paths are safe.

## Phase 6: Engine and specialist challenge

Perform the engine audit against the pinned version and active reference files.
At minimum check:

- version and target-platform consistency;
- class/function/type existence and signatures;
- module, plugin, package, configuration, and build availability;
- lifecycle, ownership, garbage collection, threading, and execution-context
  assumptions;
- serialization, persistence, networking/replication, editor/runtime, and
  cooked/package behavior;
- rendering, input, UI, audio, asset, and tooling assumptions;
- documented deprecations, breaking changes, limitations, and post-cutoff APIs;
- performance, memory, and platform constraints.

After the local audit, spawn the configured primary engine specialist through
Task with the relevant ADRs, engine references, audit results, and the request
to find problems rather than validate the existing decisions. If the
architecture touches a distinct security, accessibility, networking,
performance, data-pipeline, or UI boundary, route the relevant evidence to
the matching specialist or skill as well. Spawn independent consultations in
parallel.

Merge every specialist result into the issue ledger. Attribute each finding.
A specialist is a challenge source, not an authority to silently settle a
conflict. If no specialist is configured, the task tool fails, or a specialist
returns incomplete output, record the missing challenge and cap confidence.

## Phase 7: Independent closure and confidence gate

Before drafting any remediation suggestion, run a second pass over:

1. the evidence inventory;
2. the complete requirement matrix;
3. every row of the error taxonomy;
4. every eight-dimension architecture check;
5. every scenario and lifecycle path;
6. every specialist output and disagreement;
7. every open-ended prompt result;
8. every issue ID and its evidence.

If the second pass finds a new issue, add it and repeat the affected checks
until a complete pass adds no new issue. Do not stop after a convenient count.

The second pass closes the analysis even when the evidence is incomplete. Mark
the closure as 'EVIDENCE-COMPLETE' or 'EVIDENCE-INCOMPLETE', then continue to
Phase 8 for every non-empty ledger. A missing required input lowers confidence
and can force 'FAIL'; it does not justify omitting the evidence-gap plan. The
only exception is the missing 'single-gdd' target in Phase 0, where there is no
valid review scope and no verdict path.

The review is evidence-complete only when all of these are true:

- all required inputs are 'LOADED' and full-read;
- every taxonomy row and architecture dimension has a recorded outcome;
- every in-scope requirement has a traceability status;
- every relevant cross-document comparison and scenario is accounted for;
- all specialist results are merged, or their absence is explicitly accepted
  as a confidence limitation;
- every open-ended prompt has a recorded answer or PASS rationale;
- no unresolved ambiguity, missing authority, or unverified required claim is
  hidden;
- issue IDs are unique, evidence-backed, and complete;
- the later remediation catalogue will contain one plan per issue.

Confidence levels:

- 'HIGH': evidence-complete, independent challenge complete, no unresolved
  required unknowns, and plan coverage will be exact;
- 'LIMITED': no confirmed blocker, but a non-required source, specialist, or
  optional scenario is unavailable;
- 'LOW': required evidence, a required challenge, or a required decision is
  missing or failed.

Never label a review 'HIGH' merely because no issue was found. The report must
show the checks that produced that result.

A remediation plan is not a resolution. Do not change an issue to 'RESOLVED BY
EVIDENCE' merely because a plan was drafted. A clean 'PASS' requires zero
issues in 'OPEN', 'UNVERIFIED', 'DEFERRED', or 'DISPUTED' state. Known
non-blocking issues produce 'CONCERNS' until evidence closes them; a
'BLOCKER', 'HIGH', or required-evidence issue produces 'FAIL'.

## Phase 8: Complete suggested implementation catalogue

Only after Phase 7 closes may the skill draft remediation suggestions. Create
exactly one plan for every issue, including 'AR-EVIDENCE-*', low-severity, and
unverified issues. Order plans by dependency and then severity, but do not omit
anything.

Each plan must contain:

~~~text
Plan: AR-PLAN-[NNN]
Issue: [exact issue ID]
Problem: [precise failure and evidence]
Decision needed: [owner decision, or "none"]
Proposed contract/design change: [specific behavior, ownership, schema,
  dependency, engine, or document change; do not invent unresolved facts]
Implementation boundary: [exact documents, ADRs, modules, symbols, or
  pipeline stages likely to change; mark unknown paths as unknown]
Ordered steps:
  1. [prerequisite decision or authority update]
  2. [architecture/document/contract change]
  3. [implementation handoff]
Dependencies: [plan IDs or "none"]
Recommended route: [/architecture-decision-production, /create-architecture, or another
  matching skill; explain why]
Acceptance checks: [specific positive, negative, boundary, failure, and
  compatibility checks]
Evidence required: [documents, engine references, tests, reports, or review]
Post-fix verification: [exact review rerun, implementation/test/evidence gate,
  and independent check required after the proposed change is applied]
Rollback or containment: [how to avoid spreading an unsafe decision]
Open risks: [remaining uncertainty and its owner]
~~~

Use another available skill as a drafting aid when its scope directly matches
the issue. Pass it the exact issue evidence and ask for a remediation outline;
do not let it write files or silently decide a disputed requirement. Typical
routes include:

- '/architecture-decision-production' for a missing or conflicting architectural decision;
- '/create-architecture' for missing layer, ownership, flow, or boundary
  structure;
- '/consistency-check' or '/review-all-gdds' for cross-GDD contradictions;
- '/setup-engine' or the configured engine specialist for unsupported engine
  assumptions;
- '/security-audit', '/ux-review', '/qa-plan', '/test-setup', or the relevant
  domain skill for security, inclusion, verification, and delivery gaps.

After drafting, perform a plan-coverage check:

| Check | Required result |
|---|---|
| Ledger issue count | [N] |
| Plan count | [N] |
| Issues with exactly one plan | [N/N] |
| Plans with an issue ID | [N/N] |
| Dependency cycles | 'NONE' or every cycle listed as a decision blocker |
| Unplanned issues | 'NONE'; otherwise verdict cannot be high-confidence |

Do not start the verdict or write approval until this catalogue is complete.

## Phase 9: Output the complete review report

Present the full report before asking for any write or follow-up action:

~~~text
## Architecture Review Report
Date: [date]
Scope: [mode and exact paths]
Engine: [name and version]
Evidence: [loaded/missing/unreadable/stale counts]
Confidence: [HIGH/LIMITED/LOW]

### Evidence Inventory
[Every required and optional input with its state and reason]

### Requirement Baseline and Traceability
[Full extraction classifications and complete matrix]

### Error Taxonomy Coverage
[Every taxonomy group and every leaf check with PASS, ISSUES FOUND,
NOT APPLICABLE, or UNVERIFIED; name each leaf explicitly]

### Open-Ended Prompt Results
[All seven prompts, each answer, evidence, and resulting issue IDs or PASS rationale]

### Architectural Dimensions
[All eight rows with evidence]

### Scenario and Lifecycle Coverage
[Every scenario walked, boundary, and missing link]

### Specialist Challenge
[Every consultation, result, disagreement, and limitation]

### Complete Issue Ledger
[Every issue, not a shortened priority list]

### Complete Suggested Implementation Catalogue
[Every plan, in dependency order]

### Verdict: [PASS / CONCERNS / FAIL]
PASS: evidence-complete, HIGH confidence, every required challenge and prompt
is closed, and the issue ledger has no OPEN, UNVERIFIED, DEFERRED, or DISPUTED
entry.
CONCERNS: no BLOCKER or HIGH issue is open, but one or more non-blocking
issues, optional evidence limitations, or accepted uncertainties remain.
FAIL: a BLOCKER, HIGH issue, required evidence failure, unresolved authority,
or required challenge failure must be resolved before implementation.

### Closure Conditions
[Which conditions passed, failed, or remain limited]

### All Required Next Actions
[Every open issue and its plan ID, ordered by dependency and severity]
~~~

The phrase "no issues found" is permitted only when the evidence inventory,
taxonomy, dimensions, scenarios, specialist challenge, and plan-coverage checks
all support it. Otherwise say: "No additional issues found in the checked
scope; confidence is limited because [specific limitation]."

## Phase 10: Write and update records

The analysis and report remain read-only until the user chooses a write set.
Show the exact draft content and exact paths before asking:

> Review complete. May I write the selected records? The review report will
> contain the complete issue ledger and remediation catalogue. Each other
> selected record will use its own declared schema and link back to that full
> report.

Offer structured options:

- write the review report to
  'docs/registry/architecture/architecture-review-[date].md';
- write or replace the full architecture traceability index at the canonical
  project path identified in Phase 0; if no canonical path exists, ask before
  choosing one;
- write the full RTM in 'rtm' mode;
- append new or revised TR-registry entries without renumbering or deleting;
- append conflict entries to 'docs/consistency-failures.md' only when it exists;
- append a session-state extract containing counts, all issue IDs, confidence,
  verdict, and the report path; the full ledger and plans remain in the report;
- write none of the records yet.

Do not silently update 'active.md', the systems index, ADRs, GDDs, or any
reviewed document. Do not write a partial record after the user selected a
different write set. Preserve unrelated dirty changes byte-for-byte.

For a TR registry update:

- append new IDs only;
- update wording and 'revised' dates without changing IDs;
- ask before marking an existing entry deprecated;
- update 'last_updated' and 'version' only in the approved write set.

If a write fails or only some selected files are written, stop, report the
exact successful and failed paths, and do not claim the records are complete.

## Phase 11: Handoff

After all selected writes finish, provide the complete remediation handoff:

1. all open issue IDs and their plan IDs, ordered by dependency and severity;
2. every prerequisite decision, missing authority, or evidence refresh;
3. the matching next skill for each plan;
4. the pre-gate checklist relevant to this project, including test
   infrastructure, accessibility/UX records, engine evidence, and unresolved
   ADRs;
5. the exact rerun trigger: re-run the review after each decision or evidence
   change that affects the ledger.

Do not summarize this handoff to a fixed number of actions. If the list is
large, group it by dependency layer while retaining every item.

Close with the AskUserQuestion tool, choosing options from the actual result:

- continue with one named remediation route;
- review the complete remediation catalogue in a fresh session;
- refresh missing evidence and rerun the affected checks;
- stop without further action.

## Error recovery protocol

Treat all of the following as recoverable review errors that must be surfaced:
missing or unreadable files, malformed YAML/Markdown, stale or duplicate
authorities, ambiguous requirements, truncated tool output, failed searches,
failed specialist tasks, conflicting specialist results, missing engine
evidence, partial writes, and unexpected scope changes.

For any such error:

1. add an issue with exact evidence and confidence impact;
2. report it before proceeding past the dependent phase;
3. retry only when the retry has a narrower, explicit scope and will not hide
   the failure;
4. if the error blocks a required check, stop the verdict path or issue
   'FAIL' with the evidence gap clearly named;
5. never replace the missing result with an assumption;
6. if a specialist is blocked, ask whether to retry, continue with limited
   confidence, or stop; record the selected limitation;
7. if the user cannot resolve an ambiguity, preserve both alternatives and
   create a decision plan rather than choosing one;
8. if a write partially succeeds, stop and report exact paths before any retry.

A partial analysis may be shown for recovery, but it must not be labelled
evidence-complete or high-confidence.

## Collaborative protocol

1. Read all in-scope evidence before presenting conclusions.
2. Show the complete matrix, taxonomy coverage, architectural dimensions,
   scenario results, specialist findings, issue ledger, and remediation plans.
3. Distinguish confirmed defects, probable risks, evidence gaps, and open
   decisions.
4. Do not resolve conflicting authorities or ambiguous requirements silently.
5. Keep analysis read-only and use 'AskUserQuestion' for every write set.
6. Make every suggested implementation specific enough for a programmer or
   document owner to estimate, implement, test, and review.
7. Use priority to order all work, never to hide work.
8. A clean verdict is a statement about the checked evidence, not a guarantee
   about an implementation that has not yet been built.

