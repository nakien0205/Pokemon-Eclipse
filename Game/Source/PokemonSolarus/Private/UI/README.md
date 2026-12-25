# Battle UI Implementation

This folder contains the native implementation of the Battle presentation layer and its runtime composition/input wiring.

The presentation boundary is:

```text
BattleEngine owns mechanics and authoritative state
        ↓
observer-safe Battle snapshot / decision request
        ↓
BattlePresentationAdapter
        ↓
display-ready UI state
        ↓
HUD / command / health widgets
```

UI code must not become a second Battle-rules engine.

New presentation work starts in Unreal Editor: WBP Designer and Blueprint Graph.
The Bag's native adapter binds data to authored widgets and exposes a final
`OnBagPresentationUpdated` Graph hook. See
`docs/bag-wbp-editing.md` for its editable widgets and Class Defaults.

## Agent routing rule

Start with the implementation file that owns the presentation responsibility.

Do not read all UI files for every Battle UI issue, and do not move Battle legality, damage, targeting, availability, or other mechanics into UI code.

## Responsibility groups

### Battle state → display state

Start with:

* `BattlePresentationAdapter.cpp`
* `BattleDisplayTypeMapping.cpp` — maps a battle type to its display type and badge name

Use it when converting observer-safe Battle facts into display-ready command or HUD state, including typed unavailable reasons and display validation.

The adapter consumes Battle facts. It should not independently calculate Battle mechanics.

Public contract:

* `../../Public/UI/BattlePresentationAdapter.h`
* `../../Public/UI/BattleHUDDisplayState.h`

### Runtime composition and Battle advancement

Start with:

* `BattleGameMode.cpp`

This is the Battle runtime composition/orchestration boundary. It initializes the runtime source and Battle engine, connects the local player/controller, refreshes presentation, and coordinates Battle progression.

Use it for runtime wiring or the handoff between accepted UI requests and Battle operations.

Battle-rule authority remains in `Private/Battle/` / `Public/Battle/`, not in the GameMode.

### Active Pokemon field animations

`BattlePokemonFieldPresentation.cpp` resolves the active species/form through
the editor-authored `BattlePokemonFieldSpriteCatalog`, binds the two tagged map
actors, and applies stable hidden/reveal states requested by the transition
presenter. It contains no Battle rules, timers, text, or species-specific
branches. See `docs/battle-field-sprite-editing.md` for asset choices, tags, and
validation expectations.

`BattlePokemonTransitionCoordinator.cpp` owns only the Recall/Send-Out text and
checkpoint sequence. It consumes event-validated transition requests composed
by `BattleGameModePokemonTransition.cpp`, uses tokenized timers, and resumes the
GameMode exactly once after reaching a stable field state. The transient
`BattlePokemonTransitionPresenter` adapts coordinator checkpoints to the shared
field-sprite presentation and the tagged
`BP_BattlePokemonTransitionPresenter` controller in FoundationMap. The controller
blends the player view from `BattleMainCamera` to `BattleSwitchCamera`, binds the
separate `BP_BattlePokemonPlayer` and optional `BP_BattlePokemonTrainer` actors,
emits semantic Blueprint cues, and restores the main view before the coordinator
resumes Battle flow. Each visible actor owns its own editor-visible flipbook,
feet-root, and hand/framing/storage anchors.
`BattlePokemonBallActor.cpp` owns independent ball preview, release/impact
anchors, flight playback, and upward-arc travel.
`BattlePokemonExplosionActor.cpp` owns independent burst preview and playback.
`BattlePokemonTransitionPresenterActor.cpp` sequences these actors through
bindings and flight-completion callbacks. The ball starts at Throw, stops at
Ball Open, and hides at Reveal/cleanup. Reset cancels flight without emitting a
late completion cue. None owns Battle state or transition ordering. Text
and checkpoint timing is copied from Project Settings -> Pokemon Solarus ->
Battle Transition when a coordinator is created; camera/ball movement values
remain owner-editable on the owning Blueprint defaults and ball/explosion
instances. Camera transforms are authored
on the two camera actors, never moved by the presenter. Trainer runtime gates
use Hidden in Game so they do not remove the editor preview.

`BattlePokemonTransitionPresenterAudio.cpp` maps only the existing semantic
transition cues to the presenter Blueprint's owner-editable SoundWave settings.
`BattlePokemonTransitionAudioPlayback.cpp` owns transient 2D audio components:
checkpoint sounds are stopped on skip/reveal, reveal accents and cries may tail
after presentation completion, and teardown stops everything. Missing optional
assignments continue silently and never affect Battle facts or input ownership.

### Ordered special-effect feedback

Start with:

* `BattleGameModeSpecialEffectFeedback.cpp`

This translates supported public Battle events plus observer-safe before/after
snapshots into localized major-status, volatile-condition, stat-stage,
residual-damage, and faint feedback. It owns presentation ordering only; it
does not resolve effects.

The private `BattleEndTurnFeedbackQueue.h` stores the already-validated ordered
message and HP-animation steps while the existing feedback box waits for C/X.

`BattleFightActionFeedbackQueue.h` provides the same message-owned HP-animation
ordering for resolved Fight actions. Preliminary text such as Confusion checks
does not animate HP; direct move damage begins with the move announcement, and
Confusion self-hit damage begins with the self-hit announcement.

### Move effects and hit reactions

`BattleGameModeMoveEffect.cpp` plays an authored move effect on a "used move"
step when the tagged `BattleMoveEffectPresenterActor` has a binding for that
move and side; the presenter cuts through the binding's camera shots on its
own timers. The step's HP changes wait until the effect ends, and C/X stays
locked meanwhile. The Battle text box is hidden while the effect plays
(`BattleHUDWidgetMoveEffect.cpp`) and returns with the message when it ends.
Every HP loss then plays the tagged
`BattlePokemonHitReactionActor` on the damaged side. Animations Off skips both.
Implementations: `BattleMoveEffectPresenterActor.cpp`,
`BattlePokemonHitReactionActor.cpp`.

### Local input and HUD ownership

Start with:

* `BattlePlayerController.cpp`

Use it for:

* Enhanced Input wiring;
* Battle navigation/Confirm/Cancel routing;
* HUD creation and viewport ownership;
* local presentation readiness;
* forwarding input to the active HUD.

Input routing may select or request an action, but legality remains Battle-owned.

### Top-level command menu

Start with:

* `BattleCommandWidget.cpp`

This owns local Fight / Bag / Pokémon / Run menu behavior such as focus, cardinal navigation, Confirm handling, and emitted local command requests.

It intentionally does not read or mutate Battle-core state.

### Battle Bag and party targeting

Start with:

* `BattleBagWidget.cpp`
* `BattleGameModeBagFlow.cpp`

`BattleBagWidget` owns Medicine browsing, the in-Bag party-card focus state,
temporary rejection text, and exact use intents. `BattleGameModeBagFlow`
revalidates those intents against the current observer-safe request and hands
accepted decisions to BattleEngine. The widget displays legality results but
does not calculate item legality.

`BattleBagUseFeedback.cpp` validates the resolved `ItemUsed` and Medicine
effect events against the selected item and target, then formats feedback from
the item-display resolver and resolved target name. It must not contain fixed
item or Pokemon names.

`BattlePokemonTargetPickerWidget.cpp` is limited to voluntary switching and
mandatory replacement. Bag item targeting must not be routed through it.

### Root Battle HUD

Start with:

* `BattleHUDWidget.cpp`

Use it for:

* root HUD lifecycle;
* structural child binding;
* applying complete display state;
* command-widget facade behavior;
* health-panel coordination;
* presentation/input gating.

The HUD also exposes the active Pokemon-transition line lifecycle. C or X is a
transition skip only after the line is fully readable; before that point it is a
no-op. Ordinary feedback acknowledgement remains a separate path.

Do not place Battle mechanics here.

### Pokémon health presentation

Start with:

* `BattlePokemonHealthPanel.cpp`

Use it for health-panel display behavior and visual HP interpolation.

The panel presents authoritative HP values; visual animation must not mutate or redefine Battle HP.

## Related directories

* `Game/Source/PokemonSolarus/Public/UI/` — public contracts for these implementations.
* `Game/Source/PokemonSolarus/Public/Battle/` — authoritative Battle state/decision contracts consumed by presentation.
* `Game/Source/PokemonSolarus/Private/Battle/` — Battle mechanics/runtime implementation.
* `Game/Source/PokemonSolarus/Private/Tests/` — command UI, presentation-adapter, HUD lifecycle, and runtime-presentation tests.
* `Game/Content/UI/Battle/` — authored Battle UMG/content assets.

Current native code references assets such as:

* `WBP_BattleHUD.uasset`
* `WBP_BattleInfo.uasset`
* `WBP_BattleCommandUI.uasset`
* `WBP_BattlePokemonHealthPanel.uasset`

Inspect those assets only when the task actually concerns structural Blueprint bindings or user-requested presentation work.

## Presentation boundary

A useful ownership test is:

```text
Does this value answer "what is true in the Battle?"
    → BattleEngine / Battle contracts own it.

Does this value answer "how should an already-authoritative fact be exposed to the UI?"
    → presentation adapter / UI may own it.

Does this concern local focus, widget lifecycle, animation, or input forwarding?
    → UI may own it.
```

Do not infer mechanics from what happens to be displayed.

## Do not read by default

Do not automatically inspect:

* every file in `Private/Battle/`;
* Widget Blueprint visuals or art assets;
* UI reference art;
* unrelated input assets;
* all presentation tests.

For functional UI work, identify the native presentation seam first and inspect Blueprint/content assets only when the native contract requires it.
