# Step 7 — Strategic Opponent AI

> **Status:** Approved — owner-accepted 2026-09-22
> **Implementation:** Complete — owner-reported PIE pass 2026-09-22
> **Mode:** PLAYABLE
> **Decision source:** The owner delegated the bounded Step 7 behavior decision
> to Codex on 2026-09-22.
> **Depends on:** Completed Steps 5 and 6, the accepted Four-Move Battle
> Selection contract, and the existing BattleEngine opponent-policy boundary.
> **Scope:** One strategic Fight-choice policy for the current Singles Enemy AI.

## Goal

Replace uniform opponent move choice with a small, understandable policy that
can make useful matchup, major-status, and stat-stage decisions without owning
Battle rules or reading hidden player information.

The policy must feel meaningfully more deliberate in the current playable
battle while remaining easy to extend with later scoring rules. It is not a
general AI framework.

## Player-Facing Result

The opponent should:

* use its strongest known super-effective attack when one exists;
* otherwise use a useful major status before an ordinary attack;
* otherwise make one useful supported setup or debuff choice;
* otherwise use its strongest known attack; and
* vary only when two or more legal choices are exactly tied.

The opponent must never choose an illegal move, inspect the player's submitted
but unresolved choice, or use facts hidden from an opponent observer.

## Core Ownership Boundary

`FBattleEngine` remains the sole owner of:

* legal decision construction and target legality;
* authoritative Battle state and state versions;
* transactions and random-number generation;
* decision acceptance and action-order locking;
* events, resolution history, replay, outcomes, and rollback; and
* stale-request detection and its one permitted fresh retry.

Step 7 replaces only the candidate-selection rule inside the existing opponent
operation. The strategic scorer returns a candidate index or a typed failure.
It cannot mutate Battle state, submit a decision, create an action, publish an
event, or own an RNG object.

There is one authoritative strategic path. Implementation must not retain a
uniform compatibility wrapper, create a policy registry, or add a second
opponent controller.

## Policy Input

The policy receives one immutable input built by BattleEngine:

* the exact current opponent decision request;
* the ordered, complete set of one to four legal Fight decisions;
* the matching opponent-filtered Battle snapshot;
* the acting battler's authored move definitions; and
* catalog definitions required to interpret those visible facts.

Candidates retain the existing order: equipped Move Slot Index first, then
stable legal-target order. Struggle remains the sole `C[0]` system candidate
when no ordinary move is legal.

### Permitted knowledge

The scorer may use:

* the opponent's own active battler, moves, types, and public Battle stages;
* public active opponents, species, level, HP, major status, and stat stages;
* public weather, terrain, rooms, side conditions, and hazards;
* the current request's legal moves and targets; and
* observer-safe move and per-target effectiveness knowledge.

### Forbidden knowledge

The scorer must not use:

* the player's accepted but unresolved decision;
* hidden player reserves, moves, held items, Abilities, or permanent stats;
* raw authoritative state outside the filtered policy input;
* private volatile-condition state that the snapshot does not expose; or
* future turns, simulated outcomes, learned behavior, or external history.

Unknown required information contributes no strategic preference. It does not
make a legal candidate invalid and does not permit unfiltered state access.

## Target Interpretation

Target-dependent scoring follows these rules:

1. An explicit active-target identity must match its observed target.
2. A `Self` move uses the acting battler as its scoring target.
3. In the current Singles format, `FixedOpponentSpreadSet` uses the sole public
   active opponent when exactly one such battler exists.
4. Other automatic-target classes remain legal, but any preference requiring
   an unidentified battler target contributes zero.
5. A missing target-dependent fact never rejects the whole policy operation.

This rule does not change move targeting. BattleEngine remains authoritative
for the targets affected when the selected action executes.

## Selection Rule

Every legal candidate receives one lexicographically compared score:

`(StrategicTier, TierValue, TierAccuracy, OffensiveValue, Priority, SecondaryUtility)`

Higher values are better. A field is consulted only when every earlier field
is equal. Exact equality across the complete score forms the top tie set.

### Strategic tiers

| Tier | Meaning | Qualification |
|---:|---|---|
| 3 | Strong super-effective damage | A damaging move has known effectiveness greater than `1` and ties the highest `OffensiveValue` among all legal damaging candidates |
| 2 | Useful major status | A Status-category move can apply one supported major status to an identified target |
| 1 | Useful stage change | A Status-category move can make one supported, relevant stage change under the limits below |
| 0 | Fallback | Every other legal candidate |

This ordering means the best known attack beats setup or status when that best
attack is also super-effective. A weaker super-effective move does not outrank a
stronger neutral move merely because of its effectiveness label. When no best
attack is super-effective, a useful major status can beat neutral or resisted
damage, and one useful setup or debuff can do the same. Unsupported or already
wasted effects fall back to tier `0`.

## Offensive Value

For a damaging move with identified effectiveness:

`OffensiveValue = Power × AccuracyFactor × STAB × TypeEffectiveness`

Where:

* `Power` is the authored positive move power.
* `AccuracyFactor` is `1/1` when current hit rules bypass accuracy or make the
  move always hit. Otherwise it is
  `min(CurrentEffectiveAccuracy, 100) / 100`, including supported public
  weather and accuracy-stage rules.
* `STAB` is `3/2` when the move type matches either of the acting battler's
  types; otherwise it is `1/1`.
* `TypeEffectiveness` is the exact known observer-safe multiplier.

The calculation uses checked rational arithmetic. It does not estimate final
damage, inspect permanent Attack or Defense stats, predict a knockout, or draw
damage variance. Unknown effectiveness gives that candidate an offensive value
of zero. An unrepresentable calculation or malformed catalog data fails the
policy operation rather than silently changing the formula.

## Major-Status Utility

Only a Status-category move whose supported primary effect applies a canonical
major status can receive tier `2`.

The target must have no current major status, and observer-visible rules must
show that the requested status can apply. Type immunity, Powder immunity,
weather, terrain, Safeguard, and other visible prevention use existing Battle
rule helpers. If prevention cannot be determined from permitted facts, the move
receives no major-status utility.

Useful statuses rank as follows:

| TierValue | Status |
|---:|---|
| 5 | Sleep |
| 4 | Toxic |
| 3 | Burn or Paralysis |
| 2 | Poison |

Equal status ranks compare `TierAccuracy`, then the remaining score fields.
Freeze is not proactively scored because the current catalog has no supported
Status-category move that directly applies it.

Confusion, Flinch, trapping, and other volatile conditions receive no strategic
status tier in this slice because the filtered snapshot does not expose enough
state to determine whether repeating them is useful. They may still appear as
legal moves or secondary effects.

## Stat-Stage Utility

Only a Status-category move with a certain primary `ModifyStatStage` effect can
receive tier `1`.

The first slice supports:

* a self-targeted `Attack` or `SpecialAttack` increase of at least `+2`, only
  while that stage is exactly `0` and a current legal damaging move uses the
  matching category; and
* an identified opponent's `Defense` or `SpecialDefense` decrease of at least
  `-1`, only while that stage is exactly `0` and a current legal damaging move
  uses the matching category.

`TierValue` is the absolute applied stage magnitude after normal stage bounds.
`TierAccuracy` breaks an equal tier value. This permits one readable setup or
debuff choice without repeatedly maximizing stages. Speed, Accuracy, Evasion,
and unsupported multi-stat behavior receive no strategic tier in this slice.

## Remaining Score Fields

Within the same strategic tier:

1. `TierValue` compares status rank or supported stage magnitude.
2. `TierAccuracy` compares the current exact hit chance for tier `2` or tier
   `1`; it is zero for tiers that do not use it.
3. `OffensiveValue` compares damaging candidates through the exact formula.
4. `Priority` prefers the higher authored action priority when offensive values
   are equal.
5. `SecondaryUtility` prefers a currently useful supported secondary major
   status or stage effect, only after equal offense and priority. For each
   candidate, it is the greatest exact value among:
   `MajorStatusRank × authored effect chance` and
   `absolute applicable stage magnitude × authored effect chance`.

Unsupported effects contribute zero. No rule may branch on a species, named
move, showcase party slot, or current matchup.

## Selection RNG

* One legal candidate is selected without a policy-choice draw.
* One unique highest-scoring candidate is selected without a policy-choice draw.
* An exact top tie uses exactly one replayable uniform draw across only the
  tied candidate indices, preserving their existing candidate order.
* A policy-choice draw and any later action-order speed-tie draw are distinct
  semantic draws. Queue construction may still consume its existing required
  RNG even when the policy choice itself is unique.

If the tie draw fails, the operation fails with the existing typed opponent
policy random error. It does not fall back to the first candidate or to uniform
selection across lower-scoring candidates.

## Atomicity and Failure

The existing opponent operation's validation, lazy RNG transaction, commit
plan, final identity check, publication order, and one stale retry remain in
force.

Scoring or selection failure publishes no opponent decision, state version,
RNG progress, event, resolution, replay record, accepted selection, allowance
change, or queue lock. The already accepted player decision remains intact.

The policy never retries a non-stale failure and never runs a second policy as
a fallback.

## Current Playable Examples

These examples prove generic rules; they must not become runtime special cases.

* Venusaur facing Charizard has no super-effective attack. If Charizard has no
  major status and Sleep is visibly applicable, Sleep Powder ranks above
  Poison Powder and ordinary damage. Once Charizard has a major status, those
  status moves receive no utility and the best offensive candidate wins.
* Gyarados facing Charizard chooses super-effective Aqua Tail over Leer. When
  no super-effective attack exists, Leer may receive one stage-change
  preference while the identified target's Defense is exactly `0`.
* Ninetales facing Venusaur chooses super-effective Flamethrower over Nasty
  Plot. Against a target with no known super-effective weakness, Nasty Plot may
  receive one setup preference while Ninetales's Special Attack stage is `0`.
* Confuse Ray remains legal but receives no strategic bonus in this slice.

## Required Architecture Follow-Up

Accepted ADR-0003 currently requires uniform selection for two to four
candidates and explicitly excludes strategic AI. Before implementation, a
compact successor ADR must supersede only those selection and RNG semantics.

The successor must preserve the established legal-candidate, observer-filter,
BattleEngine ownership, atomic publication, stale retry, event, replay, and
failure boundaries. No production-wide architecture or public policy framework
is required.

## Minimum Affected Contracts

Implementation is expected to affect only:

* the focused private strategic scoring responsibility;
* the existing BattleEngine opponent-policy selection seam;
* the public operation name and its direct callers so the name matches its
  strategic responsibility; and
* focused scorer, opponent-policy, atomicity, RNG, replay, and affected runtime
  flow tests.

The exact file map belongs in the later implementation draft. This design does
not authorize code changes.

## Required Validation After Implementation Authorization

Automated evidence must cover:

* legal candidates only and unchanged candidate order;
* each strategic tier and its fallbacks;
* wasted, immune, prevented, unknown, and unsupported effects;
* explicit target, `Self`, sole-opponent automatic target, and unknown
  automatic-target handling;
* checked offensive comparison without permanent-stat or player-choice access;
* unique-best selection with no policy-choice draw;
* exact-top ties with one replayable uniform draw;
* scorer and RNG failures with no authoritative mutation or publication;
* the existing one-stale-retry behavior;
* event, replay, and action-queue ordering; and
* affected Fight, Bag, switching, transition, and feedback runtime callers.

Validation also requires the relevant Unreal Automation filters and a normal
`PokemonSolarusEditor Win64 Development` build. Exported Automation
`index.json` counters and per-test states, not process exit alone, are the test
authority.

The user alone performs PIE. The PIE expectation is that each current opponent
demonstrates the examples above without illegal actions, repeated wasted setup,
hidden-information behavior, stalled turns, or changed Battle feedback order.

## Acceptance Criteria

Step 7A is complete only when:

* the accepted successor ADR and implementation match this scoring contract;
* the uniform selector has one authoritative strategic replacement;
* all focused build and Automation evidence passes;
* no visual, UI, audio, asset, or unrelated Battle behavior changed; and
* the user accepts the opponent's real battle behavior in PIE.

## Out of Scope

* voluntary strategic switching or strategic mandatory replacement;
* doubles, multi-request opponents, allies, or partner AI;
* knockout prediction or full damage simulation;
* reading the player's selected action or hidden party information;
* Confusion-aware, volatile-aware, hazard, field, room, item, Ability, healing,
  protection, redirection, forced-switch, or resource-preservation strategy;
* trainer personalities, difficulty profiles, authored weights, or per-species
  policy data;
* minimax, search trees, machine learning, adaptive behavior, or telemetry;
* UI, visual, animation, VFX, SFX, or asset changes; and
* unrelated BattleEngine cleanup or general AI infrastructure.

Later work may add one independently approved scoring rule at a time through
the private scorer. Future requirements do not enter the current implementation
until separately authorized.
