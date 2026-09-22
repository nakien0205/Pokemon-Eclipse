# ADR-0003: Bounded Uniform Singles Opponent Policy

## Status

Accepted

ADR-0005 superseded this ADR's public operation name and uniform-selection
semantics on 2026-09-22. Its remaining candidate, ownership, transaction,
publication, replay, failure, and stale-retry decisions remain in force.

## Date

2026-09-07

## Engine Compatibility

| Field | Value |
|---|---|
| **Engine** | Unreal Engine 5.8.1 |
| **Domain** | Core |
| **Knowledge Risk** | HIGH — model coverage only |
| **Documentation Evidence** | VERIFIED |
| **References Last Verified** | 2026-08-19 |
| **References Consulted** | `VERSION.md`, `breaking-changes.md`, `deprecated-apis.md`, `UE.md` |
| **Version-Sensitive APIs Used** | None |
| **Verification Required** | Focused native tests, a normal Editor build, and the complete Step 1 PIE battle |

## ADR Dependencies

| Field | Value |
|---|---|
| **Depends On** | ADR-0001 and ADR-0002 |
| **Enables** | The Step 1 temporary opponent selection |
| **Blocks** | Opponent-policy implementation until this ADR is accepted |
| **Ordering Note** | The presentation-composition ADR remains separate and may be completed independently |

## Context

### Problem Statement

After the player's decision is accepted, BattleEngine must choose one legal
opponent move and lock the turn.

The existing general selector and decision-submission paths are insufficient:

- `IBattleActionSelector` validates a completed choice but does not own opponent
  candidate order, selection RNG, atomic publication, or retries.
- `SubmitDecision` and `SubmitDecisionBatch` can record rejected submissions and
  rejection resolutions. The accepted GDD requires a failed opponent operation
  to publish nothing.
- Existing RNG transactions require an action identity. No action identity
  exists before both decisions lock the queue.

A separate, small BattleEngine operation is therefore required.

### Constraints

- Support only the current Singles battle with one opponent request.
- Support only opponent Fight decisions.
- Keep BattleEngine as the only Battle-state and RNG owner.
- Preserve the player's accepted decision if opponent selection fails.
- Accept exactly 1–4 complete candidates.
- Expose no accepted player decision or private Battle state to the policy
  input.
- Do not introduce strategic AI, multiple requests, or a general policy
  framework.
- Do not add Charizard-, Venusaur-, or move-specific runtime branches.

### Requirements

- Preserve equipped move-slot order and stable target order.
- Select Struggle without RNG when it is the sole candidate.
- Use exactly one semantic uniform draw for 2–4 candidates.
- Publish selection, acceptance, RNG, events, resolution history,
  replay-visible state, and queue locking atomically.
- Permit at most one fresh attempt following an initial stale attempt.
- Return the exact typed GDD error without publishing a rejected operation.

## Decision

### 1. Add one bounded public BattleEngine operation

BattleEngine exposes one synchronous operation equivalent to:

```cpp
FBattleOpponentPolicyResult RunSingleOpponentUniformPolicy();
```

It is valid only when:

- the Battle is in its selecting phase;
- the player's decision has already been accepted;
- exactly one current opponent request exists;
- that request belongs to an Enemy AI opponent; and
- the request is for one Singles battler.

There is no public opponent-policy interface, injected strategy, scoring
system, or policy registry.

### 2. Build one private, immutable policy input

The operation privately constructs an input containing:

- exact Battle and state-version identity;
- decision owner;
- acting battler;
- active slot;
- the exact engine-created request;
- the matching opponent-filtered snapshot; and
- 1–4 complete legal Fight decisions.

The candidate storage uses a fixed four-entry capacity with a private count and
checked append operation. An attempted fifth entry is rejected before any write
beyond capacity.

Ordinary candidates are ordered by:

1. ascending equipped Move Slot Index;
2. stable active-target order when explicit targeting is required.

Automatically targeted moves produce one no-target candidate.

When Struggle is the only legal move, `C[0]` contains Struggle and its explicit
sole-opponent target. It has no equipped Move Slot Index.

The input exposes no mutable state, RNG object, raw core snapshot, or accepted
player decision.

### 3. Keep uniform selection private

For candidate count `N`:

- `N = 1`: select `C[0]` without creating an RNG transaction.
- `N = 2–4`: make exactly one unbiased semantic draw over `[0, N - 1]` and
  select `C[index]`.

The operation never reorders, filters, clamps, truncates, merges, or retries
candidate indices.

The private selection function is the only intentional upgrade seam. Strategic
AI may replace it during its later milestone without changing BattleEngine's
state, RNG, validation, or publication ownership.

### 4. Add a separate pre-action RNG transaction

Add a dedicated decision-selection transaction contract to `IBattleRandom` and
its production and test implementations.

This transaction:

- is identified by the exact decision-selection operation and resolution;
- does not require or invent an `FActionId`;
- keeps draws and trace changes private until commit;
- publishes its position and trace exactly once on successful commit;
- leaves the parent stream unchanged on rollback or failed commit; and
- cannot be used as a nested transaction.

Existing action-scoped RNG transaction APIs and semantics remain unchanged.

### 5. Use a selecting-phase commit plan

A function-local opponent-policy commit plan owns copied values only:

- expected state and request identities;
- expected RNG, event, resolution, and queue counters;
- the selected decision;
- the staged RNG transaction, when required;
- the prepared locked-action queue;
- state and counter deltas;
- ordered events; and
- the accepted resolution.

It retains no raw pointers or non-owning views across mutation.

Before RNG commit, the operation completes:

- candidate construction;
- decision legality checks;
- combined-selection validation;
- queue construction;
- event and resolution construction; and
- required container preparation or reservation.

Immediately before commit, it rechecks the exact state version, request, owner,
battler, slot, counters, accepted player decision, and RNG parent identity.

RNG commit is the final normally fallible operation. After it succeeds,
applying the prepared state changes has no normal recoverable failure path.

The implementation must not copy the complete Battle state to obtain rollback.

### 6. Publish one successful transition

Success publishes, in canonical order:

1. `OpponentDecisionSelected`;
2. `DecisionAccepted`;
3. existing queue-construction events, when present;
4. one `ActionOrderLocked` event per locked action.

The selected opponent decision is appended once to accepted and submitted
decision history. The prepared queue, state version, counters, resolution,
events, and RNG trace are then exposed together.

The operation returns the same accepted resolution that it appends.

Later action execution remains under ADR-0002 and cannot roll back this
completed opponent operation.

### 7. Publish nothing on failure

Failure returns `FBattleOpponentPolicyResult` with exactly one applicable code:

1. `InvalidOpponentCandidateCount`
2. `OpponentPolicyWrongOwner`
3. `OpponentPolicyIllegalTarget`
4. `OpponentPolicyStale`
5. `OpponentPolicyRandomFailure`
6. `OpponentPolicyRejected`
7. `OpponentPolicyInternalFailure`

A failed attempt publishes no:

- opponent decision;
- state-version change;
- RNG progress or trace;
- event;
- resolution;
- replay-visible value; or
- queue lock.

The operation does not call the existing mutating submission functions.

### 8. Allow only one stale retry

One public call may execute at most two private attempts.

Only an initial `OpponentPolicyStale` result permits a fresh attempt. Before
retrying, BattleEngine verifies that:

- a current opponent request still exists; and
- the same accepted player decision remains valid.

The fresh attempt rebuilds its complete input.

Another stale result or any other error halts automatic advancement. No
fallback policy runs.

If the refreshed state no longer requires an opponent decision, the call
returns a successful `NoDecisionRequired` status without starting another
policy attempt.

### 9. Preserve replay schema 6

`OpponentDecisionSelected` is appended to the event enum. The current serializer
already encodes event type through one `uint8`, so this addition does not change
the serialized layout.

Replay schema remains version 6.

The known-event validator and focused event/replay tests must be updated. A
later change to replay fields or encoding would require its own deliberate
schema bump under ADR-0002.

### Architecture Diagram

```text
Player decision accepted
        |
        v
Current opponent request
        |
        v
Private filtered input + 1–4 ordered Fight candidates
        |
        v
Uniform selection
  N=1: no RNG
  N=2–4: private pre-action RNG transaction
        |
        v
Prepare decision + queue + events + resolution
        |
        v
Final identity check
        |
   stale/failure ----------------> publish nothing
        |
        v
Commit RNG, decision, queue, events, resolution and replay state
```

### Key Interfaces

```cpp
enum class EBattleOpponentPolicyError : uint8
{
    None,
    InvalidOpponentCandidateCount,
    OpponentPolicyWrongOwner,
    OpponentPolicyIllegalTarget,
    OpponentPolicyStale,
    OpponentPolicyRandomFailure,
    OpponentPolicyRejected,
    OpponentPolicyInternalFailure
};

class FBattleOpponentPolicyResult
{
    // Accepted, NoDecisionRequired, or Failed.
    // Failed results expose one typed error.
    // Accepted results expose the committed resolution.
};

class FBattleEngine
{
public:
    [[nodiscard]]
    FBattleOpponentPolicyResult RunSingleOpponentUniformPolicy();
};
```

Exact private type and member names may be refined without changing this
boundary.

## Alternatives Considered

### Extend `IBattleActionSelector` and call `SubmitDecision`

- **Pros:** Reuses existing public APIs.
- **Cons:** Does not provide the required candidate order or RNG ownership, and
  submission can publish rejected work.
- **Rejection Reason:** It cannot provide the required atomic failure behavior.

### Build a general strategic-policy framework now

- **Pros:** Could support later AI policies immediately.
- **Cons:** Adds strategy interfaces, scoring, configuration, and multi-policy
  behavior before they are needed.
- **Rejection Reason:** Strategic AI belongs to roadmap Step 7.

### Reuse the action-scoped RNG transaction with an invalid or early action ID

- **Pros:** Avoids adding a transaction contract.
- **Cons:** Misrepresents an action that does not yet exist and violates current
  RNG identity checks.
- **Rejection Reason:** The operation requires a real pre-action transaction
  identity.

## Consequences

### Positive

- Makes the current battle playable with deterministic opponent choice.
- Preserves BattleEngine authority and replay behavior.
- Keeps strategic AI out of Step 1.
- Provides one clear later replacement seam.

### Negative

- Adds one public operation/result contract.
- Adds a separate RNG transaction path to production and test RNG
  implementations.
- Adds one event type.
- The operation supports only one Singles opponent Fight request.

### Risks

- **Partial publication:** Mitigated by complete preparation, capacity
  reservation, final identity recheck, and transactional RNG.
- **Player-choice information leak:** Mitigated by constructing input only from
  the opponent-filtered snapshot and testing its contents.
- **Fifth candidate:** Mitigated by checked fixed-capacity construction.
- **Duplicate retry publication:** Mitigated by complete rollback and a hard
  two-attempt limit.
- **Replay drift:** Mitigated by deterministic replay comparison and focused
  event serialization tests.

## GDD Requirements Addressed

| GDD System | Requirement | How This ADR Addresses It |
|---|---|---|
| `four-move-battle-selection.md` | Temporary uniform selection from an ordered, complete 1–4 candidate view | Defines fixed candidate construction and the exact uniform rule |
| `four-move-battle-selection.md` | BattleEngine owns selection RNG, validation, acceptance, queue locking, trace, replay, and rollback | Defines one BattleEngine-owned staged operation |
| `four-move-battle-selection.md` | One fresh attempt may follow an initial stale attempt | Defines the hard retry limit and zero-publication stale behavior |
| `four-move-battle-selection.md` | Strategic AI and later multi-request policies are deferred | Excludes them explicitly |

## Performance Implications

- **CPU:** One bounded operation over at most four candidates.
- **Memory:** Small function-local candidate and commit values.
- **Load Time:** None.
- **Network:** None; local single-player only.

## Migration Plan

1. Add the public error/result contract in a focused opponent-policy header.
2. Add the single operation to `BattleEngine.h`.
3. Add the separate decision-selection transaction contract to
   `BattleRandom.h`.
4. Implement the complete workflow in a new focused
   `BattleEngineOpponentPolicy.cpp`; do not add another responsibility to the
   existing large decision-flow file.
5. Append and validate `OpponentDecisionSelected`.
6. Add focused opponent-policy and atomic opponent-policy tests.
7. Run the relevant RNG, event, decision, and replay regression filters.
8. Build `PokemonSolarusEditor Win64 Development`.
9. Verify the completed turn in FoundationMap PIE when Step 1 integration is
   ready.

## Validation Criteria

- Candidate order follows Move Slot Index and stable target order.
- Candidate counts 1–4 construct successfully; zero and a fifth candidate fail
  before RNG.
- Struggle is selected without RNG.
- Every candidate index for `N = 2`, `3`, and `4` is selectable through exactly
  one semantic draw.
- The input contains no accepted player choice or private Battle state.
- Every typed error follows the GDD precedence and publishes nothing.
- An initial stale attempt may produce one fresh attempt; a second stale attempt
  halts.
- Success publishes the selected decision, RNG trace, events, resolution,
  replay values, and queue once.
- Equal seeds and decisions produce equal opponent choices and canonical replay
  bytes.
- Existing action-scoped RNG transaction behavior remains unchanged.
- The Editor target builds successfully.
- The complete Step 1 battle works in PIE.

## Related Decisions

- ADR-0001: Data-Driven Battle Runtime and Fail-Closed HUD Presentation
- ADR-0002: Battle Encounter Runtime Authority and Atomic Resolution Commit
- `design/gdd/four-move-battle-selection.md`
