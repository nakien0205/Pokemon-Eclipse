# ADR-0005: Bounded Strategic Singles Opponent Policy

## Status

Accepted

Owner accepted on 2026-09-22. Implemented under separate authorization on
2026-09-22. After the active-opponent knowledge correction, the linked Editor
build and focused and affected Automation passed; the owner reported PIE pass
on 2026-09-22.

## Date

2026-09-22

## Architecture Mode

Prototype - evolutionary minimum for Step 7 Strategic Opponent AI

## Decision Scope

- **Current outcome:** The current Singles Enemy AI chooses a legal Fight move
  through the approved Step 7 strategic scoring rule instead of uniform random
  selection.
- **In scope:** Replace ADR-0003's private uniform candidate-selection rule,
  rename the public operation to match its strategic responsibility, and
  preserve deterministic tie selection inside the existing atomic opponent
  operation.
- **Out of scope:** Switching strategy, doubles or multiple opponent requests,
  trainer personalities, policy registries, public strategy interfaces,
  search trees, learned behavior, hidden-information access, and unrelated
  BattleEngine changes.
- **Version-sensitive engine dependency:** None.

## Context

The owner-approved Step 7 GDD requires the current opponent to make bounded,
readable matchup, major-status, and stat-stage choices. ADR-0003 deliberately
made uniform selection temporary and identified its private selector as the
strategic upgrade seam.

The existing opponent operation already owns legal candidate construction,
observer filtering, lazy pre-action RNG, final validation, atomic publication,
replay, and one stale retry. Replacing that operation or adding a parallel AI
controller would duplicate authority. The required decision is therefore only
how strategic selection replaces uniform selection inside the existing
operation.

Upon acceptance, this ADR supersedes only these ADR-0003 decisions:

- the public operation name `RunSingleOpponentUniformPolicy`; and
- the temporary Step 1 prohibition on strategic AI and a scoring system, only
  to permit the one private strategic selector defined here; and
- section 3's uniform draw across every candidate when `N = 2-4`.

ADR-0003's bans on a public opponent-policy interface, injected strategies,
and a policy registry remain authoritative. This ADR does not broaden the
private scorer into any of those public or multi-policy forms.

All other accepted ADR-0003 ownership, candidate construction, transaction,
publication, replay, failure, and stale-retry decisions remain authoritative.

## Locked Constraints

- `FBattleEngine` remains the sole owner of Battle state, legal decisions,
  target legality, RNG transactions, decision acceptance, action-order
  locking, events, resolutions, replay, rollback, and stale retries.
- The policy receives only the exact current request, its ordered legal Fight
  candidates, the matching opponent-filtered snapshot, the acting battler's
  authored move definitions, and catalog definitions needed to interpret
  observer-visible facts.
- Candidate order remains equipped Move Slot Index followed by stable legal
  target order. Struggle remains the sole `C[0]` candidate when required.
- The accepted player choice, raw authoritative state, hidden player facts,
  and private volatile state are forbidden policy inputs.
- One authoritative strategic path replaces uniform selection. There is no
  uniform fallback, second controller, policy registry, or content-specific
  branch.
- Existing event order, replay schema, selecting-phase commit plan, lazy RNG
  transaction, and one-stale-retry limit remain unchanged.

## Decision

Rename the existing public operation to:

```cpp
FBattleOpponentPolicyResult RunSingleOpponentStrategicPolicy();
```

The renamed operation preserves the current preconditions, result contract,
call timing, atomic commit path, and direct runtime consumers. The former
uniform operation is removed rather than retained as a wrapper.

Inside that operation, replace the private uniform selector with one focused
private strategic-selection responsibility. It receives immutable policy
input, evaluates every legal candidate with the approved lexicographic score,
and returns one candidate index or one existing typed opponent-policy failure.

The score is:

`(StrategicTier, TierValue, TierAccuracy, OffensiveValue, Priority, SecondaryUtility)`

Fields compare from left to right; a later field is considered only when every
earlier field is equal. The scorer implements only the qualifications,
observer-visible rules, checked rational offensive value, status ranks,
supported stage rules, target interpretation, and secondary utility defined
by the approved Step 7 GDD. Unknown or unsupported information contributes no
preference. It never invalidates an otherwise legal candidate.

### Ownership and Flow

```text
Current Enemy-AI Fight request
        |
        v
FBattleEngine builds filtered snapshot + ordered legal candidates
        |
        v
Private strategic selector scores every candidate
        |
        +-- unique best / sole candidate --> selected index, no policy draw
        |
        +-- exact top tie --> one staged uniform draw over tied indices only
        |
        v
Existing validation + queue preparation + final identity check
        |
   failure/stale -------------------------> publish nothing
        |
        v
Existing atomic RNG/state/event/resolution/replay commit
```

The private selector may use the BattleEngine-created lazy decision-selection
RNG transaction only to resolve an exact top tie. It does not create, commit,
retain, or own an RNG object. Queue construction may independently consume its
existing action-order draw through the same staged transaction.

### Current Contract

- One legal candidate or one unique highest score selects without a
  policy-choice draw.
- An exact equality across the complete score creates the top tie set.
- One top tie consumes exactly one replayable uniform draw over only the tied
  candidate indices, preserving their existing order.
- Lower-scoring candidates never enter the tie draw.
- Policy-choice and action-order speed-tie draws retain distinct semantic
  purposes.
- The exact-top-tie draw uses the new stable replay-visible purpose
  `Rule.Step7.OpponentStrategicTieSelection`. The superseded
  `Rule.Step1.OpponentUniformSelection` purpose is removed with the uniform
  selector and is not reused as a compatibility alias. This changes the
  canonical trace value for this policy draw without changing replay schema 6.
- Automatic targets are interpreted only for scoring: explicit targets must
  match, `Self` uses the acting battler, and the current Singles
  `FixedOpponentSpreadSet` uses the sole public active opponent. Other
  unidentified automatic targets remain legal but receive zero
  target-dependent preference.
- The selector cannot mutate Battle state, submit a decision, construct an
  action, publish an event, or access the accepted player decision.

### Failure Behavior

- Malformed catalog data, unrepresentable checked arithmetic, inconsistent
  policy input, or another scoring failure returns the applicable existing
  typed opponent-policy failure.
- A required tie draw failure returns
  `OpponentPolicyRandomFailure`.
- Failure never falls back to the first candidate, all-candidate uniform
  selection, or a second policy.
- Any scoring, selection, queue preparation, final identity, or RNG commit
  failure preserves the already accepted player decision and publishes no
  opponent decision, state version, RNG progress, event, resolution, replay
  record, allowance change, or queue lock.
- Only the existing initial stale result may trigger one complete fresh
  attempt. Non-stale failures are terminal for that call.

## Upgrade Seam

- **Likely trigger:** A later accepted milestone adds one observer-safe scoring
  rule, such as useful volatile-state or recovery awareness.
- **Stable boundary:** BattleEngine continues to construct legal candidates and
  filtered input, own RNG and authoritative mutation, and atomically publish
  the selected decision.
- **Replaceable/additive side:** Add or revise one private score component in
  the strategic selector without introducing another controller or changing
  current callers.
- **Compatibility proof:** Retain focused tests proving legal candidate order,
  forbidden-information exclusion, deterministic unique-best and exact-tie
  behavior, atomic rollback, stale retry, event/replay order, and unchanged
  runtime callers.

This seam passes the no-scrap test: another accepted score rule changes only
the private scoring side. It does not move state authority, alter unrelated
consumers, or require a parallel policy implementation.

## Alternatives Considered

| Alternative | Why not now |
|---|---|
| Keep uniform selection as a fallback or compatibility wrapper | Creates two normal selection paths, permits silent behavior changes after scorer failure, and violates the approved single authoritative replacement. |
| Add public strategies, a policy registry, difficulty profiles, or authored scoring weights | Adds unused framework and public contracts for future features outside the current playable milestone. |

## Consequences and Risks

- **Positive:** The current opponent makes deliberate generic move choices
  while all established BattleEngine authority and atomicity remain intact.
- **Positive:** Unique best choices consume no policy RNG; only exact top ties
  vary, remain replayable, and preserve candidate order.
- **Trade-off:** The AI deliberately ignores unsupported tactics and unknown
  information, so some legal moves receive no strategic preference.
- **Risk and containment:** A scorer could accidentally consume hidden state.
  Construct its input only from the opponent-filtered projection and verify
  the forbidden fields through focused tests.
- **Risk and containment:** Score overflow or approximate comparison could
  change ordering. Use checked rational arithmetic and fail atomically instead
  of clamping, rounding, or silently reordering.
- **Risk and containment:** Renaming a public operation can miss a direct
  caller. Search and update all direct callers, then run the affected Fight,
  Bag, switching, transition, feedback, replay, and opponent-policy filters.

## Validation Criteria

- Focused scorer tests prove all four strategic tiers, complete score ordering,
  supported status and stage rules, fallback behavior, exact ties, and checked
  arithmetic failures.
- Input and target tests prove legal candidates only, unchanged candidate
  order, explicit, `Self`, sole-opponent spread, and unknown automatic-target
  handling without private-state or accepted-player-choice access.
- RNG tests prove no policy draw for one or one unique best candidate and one
  replayable uniform draw over only exact top ties. That draw uses
  `Rule.Step7.OpponentStrategicTieSelection`; unique selections expose no
  policy-choice purpose, and any action-order speed-tie draw retains its
  existing separate purpose.
- Atomicity tests prove scoring and RNG failures publish nothing, preserve the
  player decision, and retain the existing one-stale-retry behavior.
- Runtime regression filters prove unchanged event, replay, action-queue,
  Fight, Bag, switching, transition, and feedback ordering.
- The relevant Unreal Automation filters pass with exported `index.json`
  counters and per-test states, followed by a normal
  `PokemonSolarusEditor Win64 Development` build.
- The user verifies in PIE that the current opponents demonstrate the approved
  matchup, status, and one-time setup examples without illegal actions,
  repeated wasted setup, hidden-information behavior, stalled turns, or
  changed Battle feedback order.

## Related Authorities

- `design/gdd/strategic-opponent-ai.md`
- `design/gdd/four-move-battle-selection.md`
- `docs/architecture/adr/adr-0001-data-driven-battle-runtime-and-fail-closed-hud.md`
- `docs/architecture/adr/adr-0002-battle-encounter-runtime-authority-and-atomic-resolution-commit.md`
- `docs/architecture/adr/adr-0003-bounded-uniform-singles-opponent-policy.md`
- `docs/architecture/architecture.yaml`
