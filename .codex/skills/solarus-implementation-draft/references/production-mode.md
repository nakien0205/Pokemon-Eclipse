# Production Mode

Use this mode for work that will become an authoritative maintained production
path or that the user explicitly requires to meet production standards.

## Goal

Specify the smallest complete production-quality change. Optimize for correct
contracts, maintainability, compatibility, robust failure behavior, and
proportionate acceptance evidence across every affected consumer.

## Required Standard

The draft must cover, where relevant:

- final ownership and reusable boundaries rather than temporary gameplay
  policies hidden as permanent behavior;
- complete supported inputs, states, variants, and failure behavior;
- public, reflected, Blueprint, serialized, replay, and data compatibility;
- lifecycle, unbinding, GC, threading, and load-failure behavior;
- transactional mutation, rollback, RNG, event, snapshot, replay, and
  publication order;
- migration or import safety for persisted data and Unreal assets;
- focused code and test organization with self-contained translation units;
- every affected completed-package consumer and regression filter;
- current documentation and traceability updates;
- operational diagnostics needed to understand rejected or failed behavior.

Do not inflate scope with unrelated cleanup or speculative future systems. A
production draft is complete because its affected surface is covered, not
because it proposes a broad refactor.

## Validation

Map each requirement and material risk to observable proof. Include relevant
focused unit or Automation filters, failure injection, unchanged-state checks,
events/snapshots/replay assertions, and affected older package filters.

Require an Editor build for reflected C++ or Unreal asset changes. Require
normal and forced-Unity compilation when translation-unit independence or Unity
include bleed is a material risk. Judge Unreal Automation through exported
`index.json` counters and test entries, not process exit status alone.

Require real Blueprint lifecycle or actual-size PIE proof for claimed live
integration that native tests cannot establish. Add a full suite, evidence
root, hashes, independent acceptance, or publication gate only when the current
package or affected risk requires it.

## Approval Standard

A production draft is approval-ready when every accepted requirement and
affected contract has one authoritative implementation path, supported states
and failure paths are complete, all connected consumers are accounted for, the
write boundary is exhaustive, and validation can distinguish each material
regression from success.
