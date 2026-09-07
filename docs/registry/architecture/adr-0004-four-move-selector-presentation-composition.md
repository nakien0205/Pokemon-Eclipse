# ADR-0004: Four-Move Selector Presentation Composition

## Status

Accepted

## Date

2026-09-07

## Architecture Mode

Prototype - evolutionary minimum for Four-Move Battle Selection

Version-sensitive engine dependency: None. This decision reuses the cooked
`UDataTable`, soft-reference, `FText`, and copied-runtime-value pattern already
accepted and implemented under ADR-0001. It selects no new engine API.

## Decision Scope

- **Current outcome:** The Step 1 selector and Move Details receive complete,
  observer-safe data for Swift, Earthquake, Vine Whip, and Struggle.
- **In scope:** Localized ordinary-move names and short descriptions, separate
  localized Struggle text, cooked composition, an immutable runtime display-
  facts lookup built from the engine's exact catalog, observer-safe
  effectiveness for displayed assigned moves, fail-closed projection, and the
  required ADR-0001 contract amendments.
- **Out of scope:** Move sprites, effects, animation, audio, audiovisual asset
  types or import pipelines, UI layout or styling, authoring the user-owned
  localized text, broader move pools, special effects, strategic AI, a general
  presentation framework, and Battle mechanics changes.

## Context

The accepted Four-Move Battle Selection GDD requires a presentation-composition
decision before implementation. ADR-0001 already establishes the cooked Battle
composition root, atomic runtime creation, immutable copied display data, and
fail-closed HUD application, but its current resolver supplies species names
only.

Step 1 adds three present gaps:

1. the selector needs immutable localized names and short descriptions for the
   three assigned ordinary Move IDs plus separate localized Struggle text;
2. the observer snapshot currently publishes effectiveness summaries only for
   legal Move IDs, while the accepted GDD also requires typed effectiveness for
   unavailable assigned moves whenever BattleEngine can independently determine
   a valid current target set; and
3. observed moves contain identity and PP, while the presentation adapter has
   no approved path to the Type, Category, Power, base PP, and accuracy facts
   required for ordinary move tiles and Details.

This ADR amends only ADR-0001's display-data storage, runtime-bundle, resolver,
and presentation-adapter contracts needed to close those gaps. Every unrelated
ADR-0001 decision remains in force.

## Locked Constraints

- BattleEngine remains the sole owner of Battle state, legality, targeting,
  PP, type effectiveness, and observer filtering.
- UI and presentation code may combine authoritative facts but may not
  calculate, infer, or change Battle mechanics.
- Gameplay move definitions remain free of localized UI text.
- The full `FBattleDefinitionCatalog` remains internal to Battle runtime and is
  not exposed through BattleEngine or passed into UI code.
- Any copied display facts come from the same validated catalog instance and
  catalog snapshot reference used to create BattleEngine.
- The current `IBattleRuntimeSource` composition boundary creates the engine and
  every required presentation dependency atomically.
- Packaged runtime code reads cooked Unreal assets and never reads loose JSON.
- Loaded rows and localized text are copied into immutable non-`UObject`
  runtime values; runtime resolvers retain no DataTable row pointers.
- One ordinary presentation record is shared by every assignment of the same
  Move ID. Blank slots and Struggle never create ordinary records.
- Struggle remains an engine-built system move and has no ordinary catalog row,
  equipped Move Slot identity, or ordinary presentation record.
- The last valid presentation remains unchanged after a later invalid update;
  input stays disabled until a complete current projection validates.
- Replay schema 6, existing Battle event ordering, and Battle transaction/RNG
  ownership remain unchanged.
- User-owned visual, audio, layout, styling, and localized-content decisions are
  not reopened by this ADR.

## Decision

### ADR-0001 amendment

This decision amends ADR-0001 as follows:

- Section 1's cooked presentation data gains the ordinary-move text table and
  the separate Struggle fields defined below.
- Section 2's atomic runtime bundle gains one immutable move display resolver
  containing localized text and the bounded catalog facts consumed by Step 1.
- Section 3's presentation adapter additionally consumes that resolver and the
  expanded population of the existing observer-safe effectiveness projection;
  it does not receive the complete catalog.
- ADR-0001 Sections 4 and 5, its species display-name resolver, HUD readiness,
  presentation-generation cache, failure visibility, cooking policy, and every
  unrelated contract remain unchanged.

### 1. Add one cooked ordinary-move text table to the existing composition root

The existing initial-runtime scenario row gains one soft reference to a cooked
ordinary-move presentation `UDataTable`. Its reflected row contract contains:

- one non-empty localized display name; and
- one non-empty localized short description.

The DataTable row name is converted to the stable `FMoveId`. The current
showcase contains exactly one logical record for each distinct assigned
ordinary Move ID: Swift, Earthquake, and Vine Whip. Both Earthquake assignments
resolve the same record.

The editable values follow ADR-0001's existing version-controlled JSON-to-
DataTable import path. Packaged runtime code consumes only the cooked table.
The exact user-owned localized strings remain an implementation input and are
not chosen here.

### 2. Store Struggle text separately at the bounded composition root

The initial-runtime scenario row gains one reflected Struggle presentation
value containing a localized display name and short description. Both fields
must be non-empty.

This value is not inserted into the ordinary move table, is not keyed by a fake
Move ID, and does not create a general system-message database. It is the one
bounded system presentation required by Step 1.

### 3. Add one immutable move display resolver to the runtime bundle

Runtime composition loads the scenario, ordinary-move table, Struggle text,
gameplay catalog, and setup as one operation. It validates the complete Step 1
composition before creating a usable bundle.

On success, it joins each required ordinary text row to the matching move in the
exact validated catalog instance passed to `FBattleEngine::TryCreate`. It copies
only the catalog facts consumed by Step 1 and adds one read-only move display
resolver to `FBattleRuntimeBundle`. The resolver also retains the exact catalog
snapshot reference used by the engine. The existing species display-name
resolver remains unchanged.

The resolver supports only the calls consumed now:

```cpp
struct FBattleMovePresentationText
{
    FText DisplayName;
    FText ShortDescription;
};

struct FBattleOrdinaryMoveDisplayFacts
{
    FMoveId MoveId;
    EPokemonType Type;
    EBattleMoveCategory Category;
    int32 Power;
    int32 BasePP;
    bool bAlwaysHits;
    int32 Accuracy;
    FBattleMovePresentationText Text;
};

class IBattleMoveDisplayResolver
{
public:
    virtual ~IBattleMoveDisplayResolver() = default;

    virtual FBattleSnapshotReference GetCatalogReference() const = 0;

    virtual bool TryResolveOrdinaryMove(
        FMoveId MoveId,
        FBattleOrdinaryMoveDisplayFacts& OutFacts) const = 0;

    virtual bool TryResolveStruggle(
        FBattleMovePresentationText& OutText) const = 0;
};
```

Exact type and member spelling may be refined during implementation without
changing the ownership or data boundary.

`FBattleRuntimeBundle::IsValid` requires this resolver. The presentation adapter
compares its catalog reference with `FBattleSnapshot::GetCatalogReference`
before resolving any move. A mismatch is `ContradictoryMoveData`.

Any load, conversion, join, validation, allocation, or engine-creation failure
resets the whole output bundle; no partially usable engine or presentation
dependency escapes. No resolver method returns the full catalog, mutable
definitions, effects, targeting rules, or other mechanics data.

### 4. Extend the existing observer projection population policy

No new effectiveness calculator or UI-facing Battle query is introduced.
BattleEngine continues to populate the existing typed effectiveness projection
inside the observer-filtered `FBattleSnapshot`.

For the current Singles request, BattleEngine visits the acting battler's
assigned ordinary moves in ascending authored Move Slot order:

- An explicitly targeted legal move uses its exact pairs from
  `FBattleDecisionRequest::GetLegalMoveTargets`.
- A legal Move ID listed by
  `FBattleDecisionRequest::GetAutomaticallyTargetedMoveIds` uses a private
  read-only BattleEngine call to `FBattleTargetResolver::TryBuildSelection`,
  built from the move's validated target class, the acting slot and battler,
  and the exact current structural position facts. The result's stable
  `AutomaticTargets` are the effectiveness target source. Absence from
  `GetLegalMoveTargets` must not by itself produce an empty target set or typed
  `Unknown`.
- For an unavailable move, that same read-only `TryBuildSelection` path
  determines target feasibility while ignoring only the move's availability
  restriction.
- If that target set is valid and observer-safe, BattleEngine supplies the typed
  summary and existing per-target knowledge.
- If no valid current target set can be determined independently, or privacy
  prevents a conclusion, BattleEngine supplies typed `Unknown`.

If a request marks an automatically targeted move legal but the pure selection
path fails, reports no legal target, or returns no `AutomaticTargets` for the
current deterministic target class, the request and target facts contradict.
Snapshot construction fails closed as `ContradictoryMoveData`; it does not
downgrade that legal move to `Unknown`.

The target-feasibility path may read authoritative Battle state and catalog
data but may not mutate state, spend PP, advance RNG, publish events, or expose
private identities. Presentation and UI code never query the type chart or
reconstruct targets.

For Step 1 Singles, stable identity is the acting `FBattlerId`, authored Move
Slot Index, and `FMoveId` already carried by the observed battler/request
composition. The existing effectiveness records remain keyed by Move ID within
that one acting battler. Duplicate Move IDs within one Pokemon remain invalid,
so no new serialized identity field is required.

This changes which assigned moves populate the existing arrays, not their
serialized shape. No event or replay field is added, replay schema remains 6,
and entries retain deterministic authored-slot and active-target ordering.
Consumers must stop treating presence in the effectiveness arrays as proof that
a move is legal; legal state comes only from the current decision request.

### 5. Build one complete selector or Details projection

The selector/Details presentation-adapter entry point receives the immutable
`IBattleMoveDisplayResolver` by const reference from the runtime bundle. It may
not fetch a global resolver, ask BattleEngine for its catalog, or receive the
full catalog. Exact adapter method spelling may be refined, but this dependency
is mandatory.

The presentation adapter constructs a candidate projection without mutating the
current HUD. For each displayed ordinary slot it matches:

- acting battler, authored Move Slot Index, and Move ID from the observer-safe
  assigned-move projection;
- Type, Category, Power, base PP, `bAlwaysHits`, numeric Accuracy, Move ID, and
  localized text from the immutable display resolver built from the engine's
  exact catalog and the cooked text source;
- current/max PP and typed effectiveness from the observer snapshot;
- legal state or exactly one typed unavailable reason from the current request.

The adapter first requires the resolver and observer snapshot to carry the same
catalog reference. It then requires the resolved Move ID to equal the requested
Move ID before combining the remaining sources.

Valid `bAlwaysHits` data becomes typed `AlwaysHits`. Otherwise Accuracy must be
from 1 through 100 and becomes typed `NumericPercent`. The adapter never treats
numeric zero as a display percentage.

For Struggle, the adapter combines the resolver's separate localized Struggle
text with the existing public immutable
`FBattleBuiltInMoveDefinitions::GetStruggle()` definition and the current
request. It does not request an ordinary row or invent an equipped Move Slot
identity.

Only after every displayed slot and Details value validates may the selector
session apply the complete candidate projection.

### Ownership and Flow

```text
Version-controlled localized source
        |
        v
Existing Editor import path
        |
        v
Cooked ordinary-move table + separate Struggle fields + exact catalog
        |
        v
Battle runtime source -- validates, joins, stamps, copies --> immutable move display resolver
        |
        +------------------------------+
                                       |
BattleEngine authoritative state       |
        |                              |
        v                              v
observer-safe assigned moves, PP, effectiveness, and request
        |
        v
BattlePresentationAdapter -- validates complete candidate projection
        |
        v
selector / Move Details atomic application
```

BattleEngine is the only writer of Battle facts. Runtime composition owns
loading and constructs the resolver from the exact catalog used to create the
engine. The resolver owns immutable localized text and a bounded copied
display-facts projection; it does not own or calculate mechanics. The adapter
owns validation and combination into display-ready values. Widgets own only
local presentation and input state.

### Current Contract

- Current ordinary records: Swift, Earthquake, and Vine Whip.
- Current system record: Struggle name and short description.
- Ordinary lookup key: `FMoveId`.
- Ordinary resolved facts: Move ID, Pokemon Type, Category, Power, base PP,
  `bAlwaysHits`, numeric Accuracy, localized name, and localized short
  description.
- Struggle mechanics source: the existing immutable built-in Struggle
  definition; the resolver supplies only its localized text.
- Catalog identity: the resolver's frozen catalog snapshot reference must equal
  the observer snapshot's catalog reference.
- Equipped identity used for cross-source validation: acting `FBattlerId` plus
  Move Slot Index plus `FMoveId`.
- Effectiveness values: `Unknown`, `NotApplicable`, `Neutral`,
  `NotVeryEffective`, `SuperEffective`, `Immune`, or `Varies`.
- Accuracy values: `AlwaysHits` or `NumericPercent(1..100)`.
- Legal and unavailable state source: the current engine-produced decision
  request only.
- Adapter dependency: the selector/Details builder receives the immutable move
  display resolver explicitly from the runtime bundle.
- Runtime creation and selector application are each all-or-nothing.

The runtime error boundary must carry the matching typed GDD error code and
identity data in addition to an internal diagnostic string. Exact result-type
spelling may be refined during implementation; a string-only error is not a
sufficient public contract for these failures.

### Failure Behavior

Runtime composition applies the GDD's error precedence and returns the first
applicable typed failure. Presentation-specific cases include:

- `MissingMovePresentation` when a required ordinary Move ID has no record;
- `EmptyMovePresentationText` when a required ordinary or Struggle field is
  empty;
- `InvalidMoveAccuracy` when catalog accuracy facts are invalid or
  contradictory; and
- `ContradictoryMoveData` when catalog, snapshot, request, resolver, battler, or
  slot facts disagree, including a catalog-reference or resolved-Move-ID
  mismatch.

Duplicate DataTable row identities fail import or load validation and cannot be
silently overwritten. A missing, failed, or incomplete resolver makes the
runtime bundle invalid.

During selector refresh, any missing, duplicated, invalid, empty, stale, or
contradictory required value rejects the whole candidate projection. The
selector-session owner then:

- cancels the pending Confirm gesture and resets its hold progress;
- closes Move Details or Battle Info;
- disables selector and command input;
- makes no selector-to-engine call; and
- changes no Battle state, PP, RNG, trace, event, or replay value.

If a valid Battle and selector presentation was already applied, it stays
visible and unchanged. If none was ever applied, the HUD and selector remain
hidden. Input is restored only by a later complete current projection that
validates through the normal accepted-update path.

Typed `Unknown` effectiveness is a valid BattleEngine result when target
feasibility or observer knowledge is insufficient. A missing or mismatched
effectiveness record for a displayed assigned ordinary move is instead a
fail-closed `ContradictoryMoveData` error.

## Upgrade Seam

- **Likely trigger:** Step 5 adds accepted move pools; Step 6 later adds accepted
  move effects or audiovisual presentation.
- **Stable boundary:** BattleEngine continues to own Battle facts and
  observer-safe effectiveness; the runtime source continues to derive the
  bounded immutable display projection from the exact engine catalog; the
  adapter continues to combine values by stable move and catalog identity.
- **Replaceable/additive side:** Step 5 adds validated ordinary text rows and
  corresponding display-fact records derived from the expanded catalog. A
  later accepted presentation system may add a separate bounded resolver for
  effects or audiovisual data without replacing the text resolver or moving
  Battle authority.
- **Compatibility proof:** Retain the current three ordinary records, separate
  Struggle behavior, fail-closed invariant matrix, deterministic effectiveness
  projection, Editor build, and complete Step 1 PIE battle as focused
  regression checks.

The seam passes the no-scrap test: broader move data is additive, and later
presentation work does not require changing current state ownership, current
text lookup, or unrelated consumers.

## Alternatives Considered

| Alternative | Why not now |
|---|---|
| Hardcode names and descriptions in widgets or selector code | Creates a second source of truth, bypasses localization and cooked composition, and must be removed when move pools expand. |
| Build a general per-move audiovisual asset and import framework | Adds unused visual, animation, audio, provenance, and pipeline contracts that do not help the current four-move selector. |

## Consequences and Risks

- **Positive:** Step 1 gains one small cooked text source, one immutable lookup
  boundary, and complete observer-safe selector facts without moving Battle
  authority into UI.
- **Positive:** Shared Earthquake text is authored and validated once.
- **Positive:** The adapter receives every required ordinary catalog fact
  without exposing BattleEngine's full catalog or changing replayed snapshots.
- **Trade-off:** The initial composition remains synchronously loaded and
  bounded to the current small FoundationMap battle, matching ADR-0001.
- **Trade-off:** The user-owned localized text must be supplied before the
  affected content and final playable acceptance can pass.
- **Risk and containment:** Soft references may work in Editor but be absent
  from a package. The composition-root reference, explicit cooked-directory
  policy, dependency audit, and packaged smoke proof contain this risk.
- **Risk and containment:** Expanding effectiveness population could be mistaken
  for expanded legality. The request remains the only legality source, and
  focused consumer tests enforce that separation.
- **Risk and containment:** Unavailable-move effectiveness could leak private
  information. BattleEngine returns `Unknown` unless its existing
  observer-filtered knowledge can support the result.
- **Risk and containment:** Cross-source drift could display the wrong move.
  Exact catalog reference, battler, slot, Move ID, request identity, PP,
  availability, and accuracy checks reject the complete projection before
  application.

## Validation Criteria

- The imported cooked composition contains exactly one usable ordinary record
  for Swift, Earthquake, and Vine Whip, and both Earthquake assignments resolve
  the same immutable record.
- Blank slots and Struggle require no ordinary record; Struggle resolves its
  separate non-empty localized fields.
- Missing table, failed soft load, missing record, duplicate identity, empty
  text, and incomplete runtime bundle fail atomically with the matching typed
  error and no usable output bundle.
- Runtime values retain no DataTable row pointer or mutable `UObject` data.
- Every ordinary resolver record is derived from the exact catalog instance
  passed to BattleEngine and exposes only the bounded Step 1 display facts.
- The adapter accepts matching catalog references and rejects a mismatched
  resolver/snapshot catalog reference as `ContradictoryMoveData` before applying
  any value.
- Vine Whip retains its explicitly targeted effectiveness source from exact
  `LegalMoveTargets` pairs.
- Legal Swift and Earthquake use the stable `AutomaticTargets` returned by the
  pure `FBattleTargetResolver::TryBuildSelection` path and receive deterministic
  summaries plus per-target knowledge even though they have no explicit
  move-target pairs.
- An unavailable assigned move receives its typed summary when an independent
  target set from that same read-only selection path is observer-safe;
  otherwise it receives `Unknown`.
- Explicit, automatic, and unavailable effectiveness projection performs no
  mutation, PP spending, RNG draw, event publication, or replay advancement.
- The adapter rejects mismatched catalog reference, resolved Move ID, battler,
  slot, request identity, PP bounds, legality/reason, resolver text, or accuracy
  typing as the required fail-closed error.
- A rejected projection changes no Battle state and makes zero
  selector-to-engine calls; prior valid presentation remains unchanged and
  input stays disabled.
- Existing effectiveness arrays retain deterministic authored-slot and target
  ordering, serialize with the unchanged layout, and keep replay schema 6.
- Existing species display-name lookup, initial HUD readiness, and
  request-plus-generation delivery behavior remain unchanged.
- `PokemonSolarusEditor Win64 Development` builds successfully after the C++
  contract changes.
- Focused runtime, resolver, snapshot, adapter, failure, cooking, and replay
  tests pass.
- The complete Step 1 battle works in FoundationMap PIE. Visual/layout
  acceptance remains exclusively the user's decision.

## Related Authorities

- `design/gdd/four-move-battle-selection.md`
- `production/session-state/active.md`
- `docs/registry/architecture/adr-0001-data-driven-battle-runtime-and-fail-closed-hud.md`
- `docs/registry/architecture/adr-0003-bounded-uniform-singles-opponent-policy.md`
- `docs/registry/architecture.yaml`
- `Game/Source/PokemonSolarus/Public/Battle/BattleRuntimeSource.h`
- `Game/Source/PokemonSolarus/Public/Battle/BattleSnapshot.h`
- `Game/Source/PokemonSolarus/Public/UI/BattlePresentationAdapter.h`
