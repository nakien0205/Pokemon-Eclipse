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

## StartTown exterior acceptance

- **2026-09-30 — Step 10 exterior:** The owner confirmed the corrected town
  exterior after the camera, fixed-house, roof, overlap, native ocean and Unreal
  sand handoff, then explicitly reported "PIE pass". Codex validation was
  editor-only; the owner performed PIE. This accepts the exterior slice;
  interiors and opening-story gameplay remain deferred.

## Character sprite acceptance

- **2026-10-03 — First NPC sprite:** The owner approved the office worker's
  Front, Back and Left 64x64 static sprites and corrected v2 SleepyClose, Yawn
  and Talk source animations. The package contains nine clips and 54 native
  frames; exact pixel continuity passed 54 frame checks and 306 comparisons.
  The three static PNGs are its sole pixel anchors. Source art is complete at
  `C:/Users/phong/Downloads/Solaris/characters/office_workder/`. This accepts
  the sprite package; walking, Unreal import and dialogue wiring are separate.
  All future character sprite source assets go under
  `C:/Users/phong/Downloads/Solaris/characters/<character>/`, as recorded in
  `docs/asset-pipeline/character-sprites.md`.

- **2026-10-03 — StartTown worker idle:** The owner reported "okay, PIE
  approve" for the placed `Worker_NPC` using `BP_Worker_NPC`. The accepted
  behavior plays three eye-closing actions followed by one yawn, with editable
  neutral pauses. Original actor placement and approved source art are preserved.
  Codex verified saved/reopened editor assets and Blueprint compilation; the
  owner performed PIE acceptance. Walking, dialogue and automatic direction
  changes remain deferred.

## NPC dialogue acceptance

- **2026-10-03 — Worker talking and textbox corrections:** The owner reported
  "PIE pass" after correcting the source-tail proportions and adding editable
  `TextboxAnchor` placement. The shared NPC talking behavior and F9 textbox
  testing remain bounded to the StartTown worker integration. Codex performed
  editor validation only. The owner subsequently reported "PIE pass" for the
  additional C-to-advance behavior: unfinished text is revealed first, and a
  later C advances a fully revealed message. Held-X timing remains owner tuning.

## Scope boundary

This record does not authorize new work. Use
`production/session-state/active.md` for the active milestone and
`design/gdd/systems-index.md` for the current roadmap.
