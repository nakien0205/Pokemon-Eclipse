# Switch, Recall, and Send-Out Animation GDD

**Status:** Draft for owner review  
**Development mode:** PLAYABLE  
**Scope:** Separately scoped Battle presentation feature  
**Roadmap relationship:** This feature is not part of Step 8. Step 8 remains an indefinitely open refinement lane.  
**Architecture decision:** ADR not required  
**Related current documents:** [Active state](../../production/session-state/active.md), [Systems index](systems-index.md), [Battle HUD UX](../ux/battle-hud.md), and [Battle field sprite editing](../../docs/editor-guides/battle/field-and-transition.md)

The owner approved the following gameplay decisions on 2026-09-15:

- recall and send-out text/animation phases chain automatically without a
  mandatory acknowledgement press;
- initial deployment is opponent-first with controlled overlap into player
  preparation and without overlapping ball openings or cries;
- Confirm or Cancel may skip eligible presentation after the active line is
  readable, and every skip lands on a stable checkpoint.

### 2026-09-15 owner camera and editor-visibility amendment

The owner explicitly replaced the single-camera authoring restriction: rename
the existing camera `BattleMainCamera`, add `BattleSwitchCamera`, and blend the
view to the switch camera for transitions before restoring the main view.
Both camera actors remain directly editable/pilotable in FoundationMap; runtime
presentation must not overwrite their authored transforms. The current two
sides share the switch view. This amendment supersedes older single-camera and
per-side camera-transform wording below, including acceptance criterion 7; it
does not authorize a shot library or change any gameplay/sequence checkpoint.

Both trainer sprites must be visible in the level editor without PIE. All
player-visible content needs a real preview in its appropriate authoring view
(level/Blueprint viewport, WBP Designer, or asset/material preview). Runtime
visibility gates must preserve those editor previews. Final height, scale and
camera composition remain owner-editable and owner-approved.

### 2026-09-16 owner release-VFX amendment

The owner replaced the earlier visible ball-opening direction. The closed ball
now reaches the release point, disappears in an explosion, and does not hinge or
open. The approved readable order is: small blocky cyan-white flash, larger
blocky burst, largest blocky explosion, then formation of the actual incoming
Pokemon field sprite. Formation must use the resolved front or back sprite for
that species/form, so it cannot be one baked generic silhouette sequence.

The existing internal `Ball Open` cue and `BallOpenLocation` name remain a
compatibility seam for timing and placement; visually they mean release impact,
not an opening shell. This amendment supersedes visible-opening, generic energy
mass, and generic silhouette wording below where those conflict.

## 1. Overview

This feature defines the player-visible presentation used when a trainer recalls
an active Pokemon and/or sends a Pokemon onto the battlefield.

The system is composed from two reusable sequences:

1. **Recall Sequence** — converts the current Pokemon into cyan-white energy and
   returns that energy to its Poke Ball.
2. **Send-Out Sequence** — throws or presents a Poke Ball, releases cyan-white
   energy, forms the selected Pokemon, and settles it into its normal field idle.

The three required uses are:

| Situation | Recall Sequence | Send-Out Sequence |
|---|---:|---:|
| Voluntary switch | Yes | Yes |
| Fainted replacement | No | Yes |
| Initial battle deployment | No | Yes |

The player and opposing trainer use the same behavioral sequence and cue
contract. Their exact trainer pose, camera framing, ball path, timing offsets,
and composition remain independently owner-editable.

The current playable implementation uses the existing `BattleMainCamera` for
normal battle and a separately authored `BattleSwitchCamera` for transitions,
as required by the owner amendment above.

## 2. Player Experience Goal

A switch should feel like a fast physical exchange rather than an immediate
sprite replacement:

- the outgoing Pokemon visibly converts into energy;
- the trainer participates in the exchange;
- the new ball travels with readable curvature, spin, and weight;
- the incoming Pokemon visibly forms from cyan-white energy;
- the sequence returns control promptly and never becomes a long repeated
  cinematic.

The visual direction uses Pokemon Gamma Emerald as general presentation
inspiration: visible trainers, expressive ball motion, a stronger camera, and
animated 2D characters in a 3D battlefield. It must not copy Gamma Emerald's
exact choreography or implementation.

The recall and materialization language is anime-inspired:

- an extremely bright white-hot core;
- cyan or light-blue bloom around the core;
- luminous energy tendrils and branching trails;
- soft, flowing motion resembling liquid lightning;
- a brief glowing Pokemon-shaped silhouette before the normal sprite appears.

The effect must read as Pokemon energy, not a digital glitch and not a Mega
Evolution transformation.

## 3. Scope

### 3.1 In scope

- voluntary player switching;
- voluntary opponent switching;
- player replacement after fainting;
- opponent replacement after fainting;
- initial player and opponent trainer deployment;
- Recall and Send-Out phase composition;
- battle text timing;
- presentation input locking and completion;
- use of the current camera for trainer reveals and returns;
- conceptual trainer states and required cue points;
- Poke Ball flight and release cue requirements;
- recall and materialization VFX/SFX cue timing;
- Pokemon cry timing;
- integration with the current dynamic field sprite system;
- safe skipping, Battle Animations Off behavior, and missing-content fallbacks;
- world-space anchor requirements;
- an extension seam for future alternate camera viewpoints.

### 3.2 Out of scope

- move animations;
- move-specific VFX, SFX, camera choreography, hit timing, misses, immunity,
  targeting, or multi-hit presentation;
- implementation code, Blueprint Graphs, materials, Niagara systems, animation
  assets, sprites, meshes, textures, sounds, or camera assets;
- redesigning switching legality, replacement choice, turn order, fainting, or
  BattleEngine rules;
- changing BattleEngine event/replay ownership;
- redesigning the Battle HUD or party-selection UI;
- alternate-camera shot libraries for the first playable version;
- bespoke wild-Pokemon entrance choreography. A future non-trainer presentation
  may reuse Send-Out without a trainer or thrown ball.

## 4. Existing Project Compatibility

The design fits the current Battle architecture:

- BattleEngine remains the sole authority for switch legality, active battler
  identity, fainting, replacement requirements, turn state, event order, and
  replay facts.
- The Battle presentation coordinator, currently `ABattleGameMode`, receives
  confirmed BattleEngine results, coordinates HUD messaging, blocks subsequent
  presentation/gameplay progression, and resumes the battle when presentation
  is complete.
- `BattlePokemonFieldPresentation` remains responsible for resolving and
  applying side-appropriate Pokemon field sprites, controlling their visibility,
  and starting their normal idle playback.
- The existing field-sprite catalog remains the source for species/form front
  and back animations.
- Player-side field presentation uses the back sprite; opponent-side field
  presentation uses the front sprite.

The current authoritative switch is completed before its presentation begins.
This GDD preserves that boundary.

Initial deployment is different: both starting Pokemon already exist in the
validated starting battle snapshot. The presentation coordinator creates an
initial-deployment presentation request from that snapshot. It must not invent
a BattleEngine switch event.

## 5. Authority and Ownership

### 5.1 BattleEngine-authoritative information

The following facts come only from BattleEngine or its validated observer-safe
projection:

- whether a switch or replacement is legal;
- which side is switching;
- the outgoing battler identity;
- the incoming battler identity;
- species and form;
- the active slot after the transition;
- whether the cause is voluntary switching, faint replacement, or battle setup;
- faint and replacement requirements;
- event ordering and subsequent effects;
- HP, status, and all other battle state;
- whether battle flow may logically continue.

Presentation must never choose a different Pokemon, change the active slot,
re-run switch legality, or publish substitute battle facts.

### 5.2 Presentation-only information

The following state is local to presentation:

- whether Recall and/or Send-Out is currently playing;
- current presentation phase and checkpoint;
- trainer visual state;
- temporary Poke Ball visual state;
- camera movement and framing;
- VFX and SFX cue state;
- temporary field-sprite visibility;
- ball path, spin, and opening location;
- timing offsets and overlap;
- whether a skip has been requested;
- whether optional visual/audio tails are still playing;
- whether the required presentation completion gate has been reached.

Presentation cues are not BattleEngine events and are not part of the
authoritative replay stream.

### 5.3 Presentation owner

The Battle presentation coordinator owns the complete sequence request,
phase ordering, input lock, safe skip behavior, failure fallback, and final
completion acknowledgement.

Individual presenters may own one atomic responsibility:

- the HUD owns battle-message display;
- the trainer presenter owns trainer visual states and trainer anchors;
- the ball presenter owns ball visibility, flight, spin, and opening cues;
- the Pokemon field presenter owns field sprite selection, visibility, and idle
  playback;
- the camera presenter owns movement of the current battle camera;
- VFX and SFX presenters consume semantic cues without owning battle state.

This is a conceptual responsibility split. This GDD does not require a specific
C++ class, Blueprint asset, Niagara graph, material, or audio implementation.

## 6. Common Presentation Request

Every use supplies one presentation request with enough information to compose
the common sequences:

- side: Player or Opponent;
- cause: VoluntarySwitch, FaintReplacement, or InitialDeployment;
- outgoing identity, when Recall is required;
- incoming identity;
- authoritative incoming species/form sprite selection;
- whether a trainer and Poke Ball presentation are available;
- semantic recall and send-out message intents;
- the normal camera destination to restore;
- side-specific world anchors;
- presentation settings, including animation/skip policy.

The cause determines composition:

- `VoluntarySwitch` requests Recall followed by Send-Out.
- `FaintReplacement` requests Send-Out only.
- `InitialDeployment` requests Send-Out only.

These names express design concepts. They do not require a particular reflected
enum or public runtime contract.

## 7. Gameplay Trigger and Locking

### 7.1 Voluntary switch

The sequence begins only after BattleEngine has accepted and applied the switch
and the presentation layer has verified the expected switch transition facts:
`LeftActiveSlot`, `EnteredActiveSlot`, and `Switched`. These existing events are
the gameplay trigger evidence; this feature does not add an animation-start
event to BattleEngine.

The party-selection UI closes when the selection is accepted. Commands remain
hidden while the sequence plays.

### 7.2 Fainted replacement

The existing faint presentation completes first. The outgoing Pokemon has
already fainted and left the field. After the replacement choice is accepted
and BattleEngine applies the replacement, the presentation layer verifies
`EnteredActiveSlot` and `Switched`, then begins Send-Out directly. A normal
`LeftActiveSlot` recall trigger is neither required nor fabricated because the
fainted Pokemon has already left the field. Recall must not play.

For the opponent's current fixed-next-slot replacement, Send-Out begins after
the authoritative replacement is applied, without opening a player choice.

### 7.3 Initial deployment

Initial deployment begins after battle introduction messaging has reached its
deployment point and the validated starting snapshot is available, but before
the first actionable command request is exposed.

Opponent deployment begins first. The player trainer may begin preparing during
the harmless visual tail of the opponent's materialization, but the two ball
openings and cries must remain individually readable.

### 7.4 Lock duration

The presentation lock begins when the confirmed presentation request is
accepted. During the lock:

- command, move, party, bag, and target-selection input is unavailable;
- no later BattleEngine decision is requested from the player;
- no second switch presentation may begin;
- only normal battle-text controls and the eligible animation-skip input are
  accepted;
- already-resolved authoritative follow-up facts remain queued for ordered
  presentation.

The lock ends only when the sequence reaches Required Completion as defined in
Section 12.

## 8. Textbox Behavior

Text is driven by semantic message intent and the project's localization/text
authority. Example wording such as `Charizard, come back!` or `Go! Pikachu!` is
illustrative and must not be hardcoded by this GDD.

### 8.1 Voluntary switch

1. The recall/switching message appears first.
2. Text reveal, camera reveal, and early trainer preparation may overlap.
3. When the recall line and required Recall phase are complete, the textbox
   automatically advances to the send-out message.
4. No acknowledgement press is required between Recall and Send-Out.
5. The send-out message remains during the throw and materialization.
6. When Required Completion is reached, the textbox automatically yields to the
   next queued battle message or normal battle UI.

### 8.2 Fainted replacement

The replacement-selection prompt closes after a legal selection is accepted.
The send-out message appears and Send-Out begins. No recall message is shown.

### 8.3 Initial deployment

The battle introduction yields to the opponent's semantic send-out message,
then the player's semantic send-out message. Exact wording remains controlled by
the text/localization authority.

### 8.4 Opponent switching

Opponent messages express the same facts but need not copy the player's wording.
They may identify the opposing trainer, the withdrawn Pokemon, or the incoming
Pokemon according to the existing localized message style.

### 8.5 Text input during the sequence

- While a line is still revealing, existing text-reveal behavior is preserved.
- Once the active line is fully readable, Confirm or Cancel may request an
  eligible presentation skip.
- A button press is never required merely to advance from recall text to
  send-out text or to finish the sequence.

## 9. Recall Sequence

Recall is used only when a living active Pokemon is voluntarily withdrawn.

### 9.1 Recall phases

#### A. Recall message and camera reveal

- The semantic recall message starts.
- The existing battle camera begins moving backward or otherwise reframing to
  reveal the relevant trainer.
- The first playable version uses movement of the existing camera only.
- The Pokemon remains visible and continues its existing idle at phase start.

#### B. Trainer recall preparation

- The trainer transitions from Idle toward the owner-authored recall pose.
- The recall Poke Ball is visible at the configured trainer hand anchor.
- The conceptual pose supports a raised right arm of approximately 90 degrees,
  but the exact pose, handedness, spacing, and timing remain owner-controlled.
- Recall energy cannot begin before the ball/recall anchor is valid or its
  fallback has been selected.

#### C. Pokemon energy conversion

- The current Pokemon begins losing its normal colors.
- It becomes a white-hot luminous core with cyan/light-blue outer bloom.
- The form must remain recognizable briefly as it converts; this is not a
  simple opacity fade.
- Luminous tendrils or branching trails begin pulling energy toward the ball.
- The recall VFX and recall SFX start from the same semantic conversion cue.

#### D. Recall capture

- Energy finishes entering the Poke Ball.
- The outgoing normal field sprite is hidden no later than this checkpoint.
- Any luminous proxy or effect that temporarily represents the converting
  Pokemon also clears or finishes its non-blocking tail.
- The Poke Ball visually reaches its captured/closed state.
- Recall is now complete; the outgoing Pokemon must not reappear.

#### E. Ball exchange

- The trainer lowers the recalled ball toward the belt/storage anchor.
- The recalled ball is stored or disappears at that anchor.
- The selected Pokemon's ball is retrieved as part of one fast continuous
  action.
- Ball storage and retrieval may overlap the last harmless recall VFX/SFX tail.
- The exact character motion remains an owner-controlled visual decision.

### 9.2 Recall interruption rule

Energy conversion through Recall Capture is an atomic visual transaction. A
skip request during it is deferred to the Recall Capture checkpoint. The
sequence must never leave a partially converted normal sprite or an outgoing
Pokemon still visible after capture.

## 10. Send-Out Sequence

Send-Out is shared by voluntary switching, faint replacement, and initial
deployment.

### 10.1 Send-Out phases

#### A. Trainer preparation

- For voluntary switching, this begins from Ball Exchange.
- For faint replacement or initial deployment, the trainer begins from Idle or
  the appropriate introduction pose and prepares the selected ball.
- The camera may begin or continue its trainer reveal.
- The incoming Pokemon's field sprite may be resolved and assigned while hidden,
  but it is not yet visually materialized.

#### B. Throw release

- The trainer enters the owner-authored throw state.
- The Poke Ball detaches from the trainer hand at the semantic Throw Released
  cue, not at an arbitrary timer unrelated to the animation.
- The ball travels toward a side-appropriate world-space release location.
- Its path must have a readable arc or curve, spin, and sense of weight.
- The first playable version does not require physical simulation.
- Player and opponent trajectories may be composed differently.

#### C. Ball release explosion

- At the legacy Ball Open cue, flight ends and the closed ball disappears into
  its release explosion. No hinged or separated-shell opening is shown.
- The release VFX and release SFX begin together at this cue.
- The explosion plays the three approved blocky cyan-white stages in order:
  small flash, larger burst, and largest explosion.

#### D. Dynamic Pokemon formation

- After the largest explosion, the actual resolved incoming field sprite becomes
  visible as a small cyan-white form and grows back to its authored size and
  color.
- Player presentation uses the authoritative back sprite and opponent
  presentation uses the authoritative front sprite.
- The effect must preserve the incoming species/form outline dynamically. A
  generic baked Pokemon silhouette is not an acceptable replacement.

#### E. Pokemon reveal and cry

- The luminous silhouette resolves into the normal side-appropriate Pokemon
  field sprite.
- The field animation restarts from its normal idle entry point and becomes
  visible.
- The incoming Pokemon's cry begins at this reveal checkpoint.
- The cry may overlap dissipating bloom, harmless VFX tails, trainer follow-
  through, and camera return.
- The cry does not need to finish before control returns, but it must have been
  started or explicitly skipped because its asset is unavailable.

#### F. Settle and return

- The trainer returns toward Idle.
- The current camera returns to the normal battle viewpoint.
- Non-obscuring VFX and SFX tails may finish during the return.
- The incoming Pokemon remains visible in normal idle.

### 10.2 Send-Out interruption rule

Ball Opening through Pokemon Reveal is an atomic visual transaction. A skip
request during it advances to Pokemon Reveal and applies all required stable
state. It must never leave the authoritative incoming Pokemon hidden, leave only
a glowing proxy on the field, or keep the ball suspended indefinitely.

## 11. Scenario Sequences

### 11.1 Player voluntary switch

1. Player selects a legal reserve Pokemon.
2. BattleEngine applies the switch and publishes its authoritative transition
   facts.
3. Presentation lock remains active; party UI and commands are unavailable.
4. Recall message appears while the current camera reveals the player trainer.
5. Player trainer prepares Recall.
6. Outgoing Pokemon converts to energy and is captured.
7. The outgoing field sprite becomes hidden.
8. Player trainer exchanges balls.
9. Send-out message automatically replaces the recall message.
10. Player trainer throws the incoming ball.
11. Ball opens; energy gathers and forms the incoming silhouette.
12. The incoming back sprite is revealed in idle and its cry begins.
13. Trainer and camera return to normal.
14. Presentation reaches Required Completion and battle flow resumes.

### 11.2 Opponent voluntary switch

The opponent uses the same phase ordering and completion rules. Differences are
limited to side-specific presentation:

- opponent-specific semantic text;
- opponent trainer and world anchors;
- opponent-appropriate camera movement using the same current camera;
- an independently authored throw path and composition;
- the incoming Pokemon's front sprite.

The opponent is not required to mirror the player's screen composition.

### 11.3 Player faint replacement

1. Existing faint/removal presentation completes.
2. Mandatory replacement selection appears.
3. Player selects a legal replacement.
4. BattleEngine applies the replacement.
5. Replacement UI closes and the send-out message appears.
6. Camera reveals the player trainer as needed.
7. Trainer prepares and throws the selected ball.
8. Send-Out materialization completes.
9. The incoming back sprite is revealed, idle starts, and the cry begins.
10. Camera returns and battle flow resumes after Required Completion.

There is no Recall phase, no recall message, and no ball-storage action for the
fainted Pokemon.

### 11.4 Opponent faint replacement

After the previous opponent Pokemon's faint/removal presentation and the
authoritative fixed replacement, the opponent trainer performs Send-Out only.
The new front sprite is revealed at the common Pokemon Reveal checkpoint.

### 11.5 Initial battle deployment

1. Battle introduction reaches the deployment point.
2. Starting active identities come from the validated initial snapshot.
3. Opponent send-out message and trainer preparation begin.
4. Opponent throw, materialization, front-sprite reveal, and cry occur.
5. During the opponent's harmless bloom/settle tail, the player trainer may
   begin preparing.
6. Player send-out message becomes active.
7. Player throw, materialization, back-sprite reveal, and cry occur.
8. Trainer states and the current camera return to normal battle composition.
9. The first actionable battle decision becomes available.

The ball openings remain distinct. The cries do not overlap. The player-side
preparation overlap exists only to shorten the total intro without sacrificing
readability.

## 12. Required Completion

Gameplay is allowed to continue only after all required conditions are true:

- the authoritative incoming species/form has been applied to the correct field
  side, or the missing-sprite fallback has completed;
- the incoming field actor is in its required stable visibility state;
- normal idle playback has started when an animation is available;
- the outgoing Pokemon is no longer visible after Recall;
- no blocking ball, silhouette, or conversion proxy remains;
- the trainer is at Idle or a stable non-blocking return state;
- the current camera has returned to the normal battle viewpoint or an approved
  equivalent stable framing;
- required semantic battle text has completed its automatic phase transition;
- the cry has started, or its missing-content fallback has been recorded;
- every blocking cue has completed or taken its defined fallback path;
- any skip request has been resolved at a safe checkpoint.

The following may continue after Required Completion when they do not obscure
choices or imply an unfinished state:

- a short bloom fade;
- harmless energy particles;
- a non-blocking sound tail;
- the remaining Pokemon cry;
- minor trainer idle settling.

Later authoritative effects retain event order. For example, entry hazards or
an immediate entry faint are not presented before the incoming Pokemon has at
least reached Pokemon Reveal. Materialization first establishes who entered;
subsequent damage, status, ability, faint, and replacement presentation then
follows the authoritative event order.

## 13. Dynamic Pokemon Sprite Integration

The current field-sprite system remains the source of normal Pokemon visuals.

### 13.1 Resolution

- Resolve the incoming animation from authoritative species/form data.
- Use the player back animation for the player field actor.
- Use the opponent front animation for the opponent field actor.
- Use the existing map-authored tagged field actors and spawn positions.
- Do not substitute a hardcoded showcase Pokemon or a screen-space image.

### 13.2 Recall

- The outgoing normal sprite remains the represented Pokemon until conversion
  begins.
- During conversion it may be visually transformed, masked, or represented by a
  presentation proxy; the implementation technique is not defined here.
- At Recall Capture, the outgoing normal field sprite is hidden and stopped.

### 13.3 Send-Out

- The incoming animation may be assigned while the field actor is hidden.
- The luminous mass and silhouette occupy the authoritative spawn position.
- At Pokemon Reveal, the normal field sprite becomes visible and starts or
  restarts its idle playback.
- The visual reveal must not change authoritative active identity.

### 13.4 HUD consistency

This GDD does not redesign health-panel motion or styling. During the transition,
presentation may use the existing before/after snapshots to avoid showing a
wrong identity. By Required Completion, every visible HUD identity, HP value,
status, and field sprite must agree with the authoritative post-transition
projection.

## 14. Trainer Presentation States

Trainer states are conceptual presentation states, not a requirement for a
specific animation system or enum.

| State | Purpose | Required semantic cue or result |
|---|---|---|
| Idle | Stable battle presence | Trainer may enter a new sequence |
| Recall Prepare | Raises and aims the recall ball | Recall anchor is valid |
| Recall Hold | Holds through energy capture | Recall Capture may complete |
| Ball Exchange | Stores recalled ball and retrieves selected ball | Throw ball is ready |
| Throw Prepare | Builds readable wind-up | Ball remains attached to hand |
| Throw Release | Releases the ball | Ball flight begins at release cue |
| Throw Follow-Through | Sells weight and direction | May overlap ball flight/release |
| Return to Idle | Restores stable trainer presentation | Required or non-blocking settle |

Faint replacement and initial deployment start at Throw Prepare and do not need
Recall Prepare, Recall Hold, or Ball Exchange.

Exact poses, frames, handedness, expression, easing, and motion style are owner-
controlled visual decisions.

## 15. World-Space Anchors

All important visual cues are authored around world-space subjects rather than
one fixed screen composition.

Required semantic anchors are:

- **Trainer Hand / Ball Attach** — where a held ball is shown;
- **Trainer Belt / Ball Storage** — where the recalled ball is stored and the
  next ball is retrieved;
- **Ball Release** — the world transform at throw release;
- **Ball Open** — the intended opening point above or near the battlefield;
- **Current Pokemon** — source region for recall conversion;
- **Pokemon Spawn** — destination for materialization and normal field idle;
- **Battlefield Reference** — shared basis for side-relative path and camera
  tuning;
- **Trainer Framing** — camera target/reference for trainer reveal;
- **Normal Battle Camera** — stable destination restored at sequence end.

Player and opponent provide independent anchor sets. Missing optional anchors
use explicit side-specific fallbacks; they must not silently reuse an unrelated
screen coordinate.

## 16. Camera Requirements and Extension Seam

### 16.1 First playable version

- Use `BattleMainCamera` and `BattleSwitchCamera` as authored level actors.
- Begin from the normal battle viewpoint.
- Blend to the switch view, authored to make the acting trainer readable.
- Keep the Pokemon, throw path, or materialization readable according to the
  current phase.
- Return to the normal battle viewpoint before Required Completion.
- Do not move either camera actor or require a shot library.

Player and opponent currently use the same switch camera, with independently
editable blend durations. More viewpoints are not part of this change.

### 16.2 Future alternate viewpoints

The sequence exposes semantic camera moments rather than depending on one
hardcoded shot:

- Reveal Trainer;
- Follow or Frame Ball Flight;
- Frame Materialization;
- Return to Battle.

The current implementation maps these moments to blends between the two cameras.
A future camera presentation provider may select alternate viewpoints for the
same moments. Recall, ball, materialization, sprite, and audio cues remain bound
to world-space anchors and do not need to be rebuilt.

Camera selection remains presentation-only. It cannot change switch timing,
BattleEngine state, event order, or Required Completion semantics.

## 17. VFX and SFX Cue Contract

This section defines semantic timing only. It does not design assets, Niagara
graphs, materials, or sounds.

| Cue | Starts when | Must finish before | May overlap |
|---|---|---|---|
| Recall Charge | Trainer recall anchor is ready and conversion begins | Recall Capture | Text reveal, camera movement |
| Recall Conversion | Pokemon begins turning into energy | Outgoing sprite is finally removed | Recall SFX, trainer hold |
| Recall Transfer | Energy begins moving toward ball | Recall Capture | Conversion and bloom |
| Recall Capture | Final energy reaches ball | Ball Exchange/Send-Out may fully proceed | Non-blocking recall tails |
| Ball Throw | Ball detaches from hand | Ball Opened | Follow-through, camera movement, throw SFX |
| Ball Open | Closed ball reaches release point and explodes | Dynamic formation can begin | Release SFX and blocky burst |
| Materialization Tendrils | Compatibility cue after the explosion | Pokemon formation is underway | Materialization SFX and camera framing |
| Energy Mass | Optional compatibility cue | Pokemon formation is underway | Release tail |
| Pokemon Silhouette | Actual incoming field sprite begins forming | Normal sprite reveal | Cyan-white tint and cry lead-in if authored |
| Pokemon Reveal | Actual sprite reaches its normal presentation | Required Completion | Cry, VFX decay, camera return |
| Cry | Pokemon Reveal checkpoint | Does not block completion after starting | Reveal, return, harmless tails |

Required cues must report completion or use a bounded fallback. Optional visual
and audio tails never hold the battle indefinitely.

## 18. Timing and Pacing

Timings are prototype targets, not frame-accurate mandates.

| Portion | Approximate target |
|---|---:|
| Camera reveal and trainer preparation | 0.25-0.60 s |
| Recall conversion and capture | 0.45-0.85 s |
| Ball exchange | 0.25-0.50 s |
| Throw flight | 0.40-0.80 s |
| Release, gathering, and silhouette | 0.50-0.95 s |
| Reveal, settle, and camera return | 0.30-0.65 s |

Desired total targets with normal text speed are:

- voluntary switch: approximately 2.8-4.0 seconds;
- faint replacement after selection: approximately 1.7-2.8 seconds;
- each initial send-out: approximately 1.5-2.6 seconds;
- complete two-trainer initial deployment: approximately 3.0-4.5 seconds due
  to controlled overlap.

The sequence stays responsive by overlapping:

- text reveal with camera reveal and trainer preparation;
- recall tails with ball storage;
- ball flight with trainer follow-through and camera movement;
- materialization tails with cry, trainer return, and camera return;
- player preparation with the harmless tail of opponent initial deployment.

Ball openings, Pokemon reveals, and cries must not overlap so heavily that side
ownership or identity becomes unclear.

## 19. Skip and Battle Animations Off

### 19.1 Manual skip

After the active text line is fully readable, Confirm or Cancel may request a
skip. A skip advances to the next safe checkpoint rather than canceling state.

Safe checkpoints are:

- Recall Capture;
- Ball Opened, if flight is being skipped;
- Pokemon Reveal;
- Required Completion.

If skip is requested during an atomic phase, it is remembered and applied at
that phase's next safe checkpoint.

Skipping must always:

- hide a recalled outgoing Pokemon;
- apply and reveal the correct incoming sprite;
- clear blocking proxies/VFX;
- restore the trainer to a stable state;
- restore the current camera;
- start the incoming cry when available;
- complete text phase transitions;
- release the presentation lock exactly once.

### 19.2 Battle Animations Off

Battle Animations Off retains a short, readable state transition rather than
making Pokemon pop silently between states.

The abbreviated path retains:

- semantic recall/send-out text;
- immediate outgoing sprite removal when Recall applies;
- a brief trainer/ball send-out cue when available;
- correct incoming sprite application and reveal;
- the incoming Pokemon cry;
- normal completion and event ordering.

It omits or minimizes:

- camera excursion;
- extended trainer choreography;
- detailed ball exchange;
- long curved flight;
- extended conversion tendrils, energy gathering, and bloom tails.

The abbreviated path uses the same stable checkpoints and cannot bypass
authoritative state synchronization.

## 20. Missing Content and Failure Behavior

A missing presentation asset must degrade quality but must not deadlock battle
flow or display the wrong Pokemon.

| Missing item | Required fallback |
|---|---|
| Trainer visual | Keep trainer absent; use side-specific world throw/recall fallback anchors |
| Trainer state/animation | Hold Idle or stable pose; advance using the semantic cue fallback |
| Trainer hand anchor | Use configured side-specific ball release fallback |
| Belt/storage anchor | Hide/store ball at a side-specific fallback point |
| Poke Ball visual | Run recall/materialization from the appropriate Pokemon/spawn anchors without a visible ball |
| Recall VFX | Hide outgoing sprite at Recall Capture after the minimum readable text/timing cue |
| Materialization VFX | Reveal incoming sprite at Pokemon Reveal after the minimum readable text/timing cue |
| SFX | Continue silently and record the missing cue diagnostically |
| Cry | Continue after recording the missing cue diagnostically |
| Camera anchor/movement | Keep or restore the normal battle camera |
| Completion callback | Use the cue's bounded timeout/fallback and advance once |
| Incoming sprite mapping | Never show another Pokemon; leave the field actor hidden, keep authoritative HUD identity, report the validation defect, and complete without deadlock |

Missing required sprite data is a content-validation failure even though runtime
must recover safely. It is not permission to invent a placeholder or silently
show a stale sprite.

## 21. Interruption and Recovery

Normal gameplay cannot cancel a running sequence. It may only request a safe
skip.

If battle presentation is torn down because the battle/map is ending:

- clear temporary ball, silhouette, VFX, and SFX presentation;
- release camera ownership and restore a stable camera when the world remains;
- return trainer presentation to a stable state;
- clear the pending sequence without publishing BattleEngine facts;
- ensure input is not left locked by a destroyed presentation owner.

If the authoritative result includes immediate post-entry damage or fainting,
the incoming Pokemon first reaches Pokemon Reveal. The queued damage/faint
presentation then runs in authoritative order. The switch sequence must not
pretend the Pokemon survived or suppress the later replacement requirement.

## 22. Presentation Tuning Knobs

The following values must remain owner-editable in the appropriate Unreal
Editor presentation asset, Designer, Graph, or Class Defaults:

- camera reveal and return transforms;
- camera movement duration and easing;
- trainer state assets and state timing;
- trainer hand, belt, and framing anchors;
- ball path control points, curvature, spin, scale, and duration;
- ball opening location;
- recall conversion duration;
- tendril, energy-mass, silhouette, bloom, and decay timing;
- VFX/SFX cue assets and offsets;
- cry offset around Pokemon Reveal;
- side-specific player/opponent composition;
- controlled overlap in initial deployment;
- safe timeout values for optional presentation cues;
- Battle Animations Off timing.

Code must not overwrite these visual choices with hidden presentation constants.

## 23. Acceptance Criteria

1. One reusable Recall Sequence and one reusable Send-Out Sequence compose all
   three required scenarios; there are not three independent implementations.
2. A confirmed voluntary player switch presents recall, ball exchange, throw,
   materialization, reveal, cry, and return in the defined order.
3. A confirmed voluntary opponent switch uses the same behavior contract with
   opponent-specific composition and the front sprite.
4. Player and opponent faint replacement skip Recall and use Send-Out only.
5. Initial deployment uses authoritative starting snapshot identities rather
   than fabricated switch events.
6. Initial deployment presents the opponent first, allows player preparation
   during the opponent's harmless visual tail, and keeps openings and cries
   readable.
7. The playable version uses the two editor-authored camera actors without
   overwriting their transforms, and both trainers are visible outside PIE.
8. The normal battle camera is restored before Required Completion.
9. Text and animation phases automatically chain without mandatory
   acknowledgement presses.
10. Commands and later battle decisions remain locked until Required Completion.
11. The logically active incoming Pokemon may precede visual materialization,
    but no subsequent gameplay presentation overtakes Pokemon Reveal.
12. The outgoing Pokemon disappears at Recall Capture and cannot reappear.
13. The incoming authoritative species/form uses the correct back/front dynamic
    field sprite and enters normal idle at Pokemon Reveal.
14. The incoming cry starts at Pokemon Reveal and may overlap non-blocking tails.
15. Manual skip is accepted only after text is readable and always lands on a
    stable checkpoint.
16. Battle Animations Off retains a short readable state transition, correct
    sprite synchronization, and cry.
17. Missing trainer, ball, VFX, SFX, cry, camera, or completion content follows a
    bounded fallback and never deadlocks battle flow.
18. Missing incoming sprite data never displays the wrong or stale Pokemon.
19. Camera cues and VFX placement use semantic world-space anchors, allowing
    future alternate viewpoints without rebuilding Recall or Send-Out.
20. BattleEngine authority, switching rules, event ordering, and replay
    semantics remain unchanged.
21. All presentation appearance and timing remain owner-editable.
22. No move-animation behavior or assets are introduced by this feature.

## 24. Validation Expectations for Future Implementation

This GDD does not authorize implementation. When implementation is separately
approved, focused non-PIE validation should prove:

- request composition for voluntary switch, faint replacement, and initial
  deployment;
- side-correct dynamic sprite resolution;
- phase order and one-time completion;
- logical-active versus visual-reveal gating;
- automatic text progression;
- input lock and release;
- safe skip from every atomic phase;
- Battle Animations Off behavior;
- every missing-content fallback;
- camera restoration;
- preservation of queued authoritative post-switch event order.

Player-facing acceptance must then be performed by the owner in real PIE. The
agent must provide exact setup, actions, expected results, failure conditions,
and requested evidence, but must not start, control, inspect, or claim PIE.

## 25. Architecture Decision

**ADR not required.**

The feature fits the existing presentation boundary. BattleEngine remains
authoritative and completes switching/replacement before presentation. The
existing Battle presentation coordinator continues to own HUD sequencing,
input gating, presentation completion, and resumption of battle flow. New
trainer, ball, VFX/SFX, and camera cues are presentation-only consumers of
confirmed facts.

An ADR would be required only if a later implementation proposes one of the
following fundamental changes:

- BattleEngine waits for or owns animation completion;
- presentation lifecycle cues become authoritative replay events;
- switch state is mutated by presentation;
- completion acknowledgement semantics become a broadly consumed cross-system
  contract outside the current presentation owner;
- camera/VFX systems become authoritative dependencies of battle simulation.

None of those changes is required or recommended by this GDD.

## 26. Open Questions

There are no unresolved functional decisions blocking this GDD.

The following are owner-controlled prototype/tuning decisions for later asset
authoring and implementation approval:

- exact trainer poses and animation style;
- precise player/opponent camera offsets;
- exact ball curves, spin, and perceived weight;
- final VFX shapes, density, bloom, and color tuning;
- final SFX and cry mix;
- final timing within the target ranges;
- whether future presentation adds optional alternate camera viewpoints.

## 27. References

- [Anime blue-white materialization appearance](https://s2.dmcdn.net/v/NAird1enUiXVGooAM/x720)
- [Anime Pokemon recall beam composition](https://archives.bulbagarden.net/media/upload/7/71/Dawn_recalling_Piplup.png)
- [Pokemon Gamma Emerald trainer-visible throw presentation](https://www.24vids.com/video/people-were-requesting-that-we-see-the-trainer-while-throwing-a-ball-i-didnt-p-tw-1914264726411923936)
- [Pokemon Gamma Emerald curved Poke Ball trajectory](https://www.24vids.com/video/i-listened-to-some-more-feedback-but-this-time-on-the-poke-ball-throwing-p-tw-1913134931863101774)
