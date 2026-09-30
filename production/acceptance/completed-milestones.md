# Completed Milestones

This is the compact, tracked record of completed project milestones. It records
only durable outcome and owner-acceptance facts. Local session logs are
transient diagnostics and are deleted when the session ends.

## Battle baseline and completed steps

- **2026-09-02 — Reusable one-Pokemon battle:** Owner accepted the playable
  Charizard-versus-Venusaur battle baseline in FoundationMap.
- **2026-09-09 — Step 1:** Four-move battle selection, Move Details, Battle
  Info behavior, and the bounded uniform opponent policy were accepted.
- **2026-09-10 — Step 3:** First Battle Item flow, including Hyper Potion
  targeting and event-derived feedback, was owner-accepted in PIE.
- **2026-09-11 — Step 4:** Fifty-Pokemon switching set was owner-accepted in
  PIE.
- **2026-09-11 — Step 5:** Move Pools for Selected Pokemon was owner-accepted
  in PIE.
- **2026-09-12 — Step 6A:** Major status, Confusion, stat-stage, residual, and
  feedback slice was owner-accepted in PIE.
- **2026-09-22 — Step 7:** Bounded strategic Singles opponent Fight choice was
  reactivated, implemented, and owner-reported as passing PIE. The linked
  Editor build and 50 focused and affected Automation tests passed after the
  active-opponent knowledge correction. The earlier 2026-09-12 pause is closed.

## Step 8 refinement acceptances

- **2026-09-13 — Battle Info:** Stat-stage projection and reusable
  `WBP_BattleInfo` port were owner-accepted; opponent exact HP remains hidden
  and ally exact HP remains visible.
- **2026-09-13 — Bag:** In-menu target flow and corrected event-derived
  medicine feedback were owner-accepted.
- **2026-09-15–16 — Battle transition:** Dynamic field sprites, closed-ball
  flight, release burst, independent trainer/ball/explosion actors, and
  transition audio were owner-accepted in PIE.
- **2026-09-19 — StartTown:** Continuous keyboard and gamepad movement were
  owner-accepted in PIE.

## Production content batch acceptances

- **2026-09-27 — National Dex 001–151 Ability Batch 2:** The owner reported
  all ten implemented Ability behaviors passed PIE. The focused Batch 2 and
  Batch 1 Automation filters passed (15/15 and 10/10). The broader required
  Automation filter remains blocked by two existing expectations outside the
  approved write set; this records the owner’s PIE acceptance only, not a
  fully green Production validation gate.
- **2026-09-24 — National Dex 051–150 Part 2, Batch 3:** Ten major-status
  secondary moves were imported and passed focused host tests, Editor builds,
  and connected Automation. The owner reported a PIE pass. This accepts Batch
  3 only; Part 2 remains incomplete.
- **2026-09-25 — National Dex 051–150 Part 2, Batch 8:** Soft-Boiled and Slack
  Off passed owner-run PIE. This accepts Batch 8 only; Part 2 remains
  incomplete.
- **2026-09-26 — Defined move presentation gap:** The owner reported PIE
  approval for the 50-row presentation check. This accepts presentation
  coverage only; Part 2 situational feedback and full battle-use acceptance
  remain open.

## Scope boundary

This record does not authorize new work. Use
`production/session-state/active.md` for the active milestone and
`design/gdd/systems-index.md` for the current roadmap.
