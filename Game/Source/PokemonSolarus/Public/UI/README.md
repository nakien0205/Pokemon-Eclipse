# Public Battle UI Contracts

This folder contains the native public contracts used by Battle presentation, input, and HUD composition.

Use it to identify the presentation contract before changing its implementation under `Private/UI/`.

## Routing

### Display-ready HUD state

* `BattleHUDDisplayState.h`

Defines the display-ready state passed into the Battle HUD, including health and top-level command presentation.

Start here when the shape of data delivered to the HUD must change.

### Battle state → presentation adaptation

* `BattlePresentationAdapter.h`

Stateless boundary for converting observer-safe Battle snapshots into display-ready UI state.

Use this when changing what authoritative Battle information is projected for presentation.

### Top-level command UI

* `BattleCommandWidget.h`

Public contract for local Fight / Bag / Pokémon / Run focus, navigation, availability, and command-request signals.

The widget does not own Battle-core state.

### Battle Bag

* `BattleBagFlowState.h`
* `BattleBagWidget.h`

These define the observer-safe item/party projection and the Bag-local browsing
and party-target intent boundary. Bag target selection stays in the Bag widget;
the Pokemon target picker is reserved for switching and replacement.

### Root HUD

* `BattleHUDWidget.h`

Public HUD facade and lifecycle contract.

Use it for complete HUD-state application, child presentation coordination, command-menu forwarding, and HUD readiness.

Its Pokemon-transition line contract reports readability, accepts checkpoint
skip requests, and controls health-panel visibility without owning transition
timing or Battle facts.

### Pokemon transition presentation

* `BattlePokemonTransitionPresenter.h`
* `BattlePokemonTransitionAudioSettings.h`
* `BattlePokemonTrainerActor.h`
* `BattlePokemonBallActor.h`
* `BattlePokemonExplosionActor.h`
* `BattlePokemonTransitionPresenterActor.h`
* `BattlePokemonTransitionSettings.h`

The presenter is a narrow UObject adapter around the private shared field-sprite
presentation and the one tagged authored presenter placed in FoundationMap.
`ABattlePokemonTrainerActor` owns one Blueprint-editable, editor-visible
trainer/player sprite, its feet-root, hand/framing/storage anchors, and side
camera timing. Separate player
and opponent Blueprint assets derive from it. `ABattlePokemonTransitionPresenterActor`
coordinates shared camera blending, actor bindings, semantic
cue dispatch, and owner-editable audio assignments.
`ABattlePokemonBallActor` independently owns the
closed-ball preview, release/impact anchors, arc, flight timing, and playback.
`ABattlePokemonExplosionActor` independently owns the release-burst preview,
duration, placement, size, and rotation. FoundationMap binds a separate ball
and explosion for each side; neither is attached to a trainer or controller.
Transition SoundWaves are
real Content Browser assets assigned on the presenter Blueprint defaults; the
audio settings map species IDs to the five current playable Pokemon cries. Its
`BattleCamera` (displayed as Battle Main Camera) and
`BattleSwitchCamera` references bind the two directly editable map cameras.
Transitions do not overwrite their transforms. The settings expose the prototype Animations On/Off choice and
five validated text/checkpoint timing values under Project Settings -> Pokemon
Solarus -> Battle Transition. Each active coordinator receives an immutable
timing copy.

### Move effects and hit reactions

* `BattleMoveEffectPresenterActor.h`
* `BattlePokemonHitReactionActor.h`

`ABattleMoveEffectPresenterActor` is placed once in FoundationMap (tag
`Battle.MoveEffect.Presenter`). Its per-instance `Effects` list binds a move
name and attacker side to an effect camera, optional follow-up camera shots
(each with a start time), the placed effect actors, and a duration. It shows
and restarts those actors, switches the view through the shots, and reports
when the effect ends. `ABattlePokemonHitReactionActor` (tag
`Battle.HitReaction.Presenter`) flashes and shakes the damaged field Pokemon;
flash colour, count, shake distance, swings, and duration are editable on it.

### Player controller and input

* `BattlePlayerController.h`

Owns local Battle input/HUD integration.

Start here for Enhanced Input routing, HUD ownership, or local controller-to-widget interaction.

### GameMode composition

* `BattleGameMode.h`

Public composition/orchestration contract for creating and advancing the local Battle runtime and connecting it to presentation.

Battle mechanics remain owned by Battle-core contracts.

### Pokémon health panel

* `BattlePokemonHealthPanel.h`

Public visual health-panel contract.

Use it for display and visual HP animation behavior, not authoritative HP calculation.

## Presentation flow

```text
Battle runtime snapshot / decision
        ↓
BattlePresentationAdapter
        ↓
BattleHUDDisplayState
        ↓
BattleHUDWidget / BattleCommandWidget / BattlePokemonHealthPanel
        ↓
UMG presentation
```

`BattlePlayerController` supplies local input/HUD ownership, while `BattleGameMode` composes the Battle runtime around this presentation flow.

## Related directories

* `../Battle/` — authoritative Battle public contracts.
* `../../Private/UI/` — implementations of these UI contracts.
* `../../Private/Tests/` — functional presentation/UI tests.
* `Game/Content/UI/Battle/` — authored UMG/content assets.

## Do not read by default

Do not inspect every `UPROPERTY`, every widget implementation, or Battle UMG asset merely to understand the public presentation boundary.

Choose the contract above that matches the task, then follow it into `Private/UI/` only when implementation details are needed.
