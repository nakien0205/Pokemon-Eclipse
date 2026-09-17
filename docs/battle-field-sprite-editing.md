# Battle field sprites

## Editor controls

Open `/Game/Art/Pokemon/DA_BattleFieldSprites` in the Content Browser.
`Default Sprites` maps each `Species.<Name>` to editable `Front` and `Back`
PaperFlipbook references. Change these references to choose another animation.
Animation frame timing, pivots, and sprite dimensions remain editable in their
Paper2D assets. The Battle GameMode's `Battle Field Sprite Catalog` property
selects the catalog.

FoundationMap reuses its two placed PaperFlipbookActors. The actor tags bind
them to their roles:

| Tag | Role | View |
| --- | --- | --- |
| `Battle.Field.PlayerPokemon` | Local player's active Pokemon | Back |
| `Battle.Field.OpponentPokemon` | Opponent's active Pokemon | Front |

Keep exactly one actor per tag. The tags must belong to different
PaperFlipbookActors. Placement, scale, rotation, and material overrides remain
on those existing actors.

## Runtime behavior

The initial validated battle presentation prepares both active species hidden.
The opponent Send-Out line and front-sprite reveal complete first, followed by
the player Send-Out line and back-sprite reveal. Both health panels follow their
matching reveal. The command menu remains unavailable until both checkpoints
finish. This sequence uses the starting snapshot only and does not invent
switch events. An unchanged refresh preserves the current animation time.

A confirmed voluntary switch hides and stops the outgoing animation when
the readable `Come back` line reaches its Recall Capture checkpoint. The
incoming animation is then assigned hidden and is restarted and revealed at the
Send-Out checkpoint. Mandatory replacement has only the Send-Out line and
reveal; it never invents an outgoing identity or recall step. Canceling or
rejecting a switch request never reaches this presentation change.

The native GameMode composes transitions only from validated snapshots and
switch events. Voluntary transitions require matching `LeftActiveSlot`,
`EnteredActiveSlot`, and `Switched` facts. Replacement requires matching
`EnteredActiveSlot` and `Switched` facts. The coordinator advances on bounded
timers without a feedback acknowledgement. C/X is ignored before a line is
readable; afterward either key skips only to the next safe checkpoint. If the
HUD does not report readability, the fallback first forces the full line, then
starts its hold. Missing catalog entries or invalid actor bindings use the
hidden-sprite fallback and never leave a stale unrelated species visible.

Project Settings -> Pokemon Solarus -> Battle Transition controls Battle
Animations On/Off and the five timing values. Animations Off preserves the same
ordered text and stable checkpoints with shorter readability/checkpoint holds.

## Authored trainer and camera shell

Open the five assets under
`/Game/Presentation/Battle/PokemonTransition/`:

- `BP_BattlePokemonPlayer` owns the visible player sprite and its anchors.
- `BP_BattlePokemonTrainer` owns the visible opposing trainer and its anchors.
- `BP_BattlePokemonTransitionPresenter` is the shared nonvisual controller.
- `BP_BattlePokemonBall` owns the closed ball, throw path, and flight playback.
- `BP_BattlePokemonExplosion` owns the three-stage release effect.

Each trainer exposes one feet-root, idle sprite, hand/ball attach anchor,
trainer framing anchor, and belt/storage fallback anchor. The ball separately
exposes its preview root, `BallFlight` sprite, release/impact anchor handles,
flipbook, flight duration, arc height, and easing. The explosion separately
exposes its `ReleaseBurst` sprite, flipbook, and duration. Each is a selectable
Blueprint actor with its own transform and real editor preview. The controller's
`On Transition Cue` event is the presentation-only extension point for later
authored animation, VFX, and audio work.

FoundationMap contains exactly one actor tagged
`Battle.PokemonTransition.Presenter`. Its instance-only `Battle Main Camera`
property references the existing camera, now labeled `BattleMainCamera`.
`Battle Switch Camera` references the separate `BattleSwitchCamera`. Transitions
blend the player view between these actors; neither actor's authored transform
is overwritten. Both sides currently share the switch view. Do not add another
controller. The controller binds `BattlePokemonPlayer` and, for trainer battles,
`BattlePokemonTrainer`, plus `Player Ball`, `Opponent Ball`, `Player Explosion`,
and `Opponent Explosion`. The corresponding Outliner actors are
`BattlePlayerBall`, `BattleOpponentBall`, `BattlePlayerExplosion`, and
`BattleOpponentExplosion`. These actors have no attachment parent.
This is the owner's 2026-09-15 replacement for the
former single-camera workflow; there is no longer a Camera Reveal Transform setting.

### Edit trainers and the transition view without PIE

1. Open FoundationMap. Both trainers have assigned preview flipbooks, `Visible`
   enabled, and `Hidden in Game` disabled in the saved editor assets. Camera
   previews also respect Hidden in Game, so leave it disabled while authoring.
   The presenter manages that flag at runtime, starting with inactive trainers
   hidden, without disabling their editor visibility.
2. Select `BattlePokemonPlayer` or `BattlePokemonTrainer` in the Outliner and
   move the actor to reposition that character and all of its anchors together.
   The actor gizmo is under the character's feet. Decrease actor Location Z to
   lower that character; the other character is unaffected.
3. Open the matching Blueprint to replace its `Presentation -> Trainer Idle
   Flipbook` or adjust its inherited `TrainerIdle` rotation/scale. Keep the
   sprite's local Location at zero so the actor root remains under its feet.
   Move the anchor properties using their viewport handles. Blueprint changes
   establish reusable defaults; FoundationMap actor transforms set this battle's
   placement.
4. Select `BattleSwitchCamera` in the Outliner to see its camera preview. Use its
   context menu's **Pilot** action to look through it and position the view.
   Stop piloting before navigating the ordinary editor viewport again, otherwise
   you will keep moving that camera. Save FoundationMap after authoring the shot.
5. Use `BattleMainCamera` the same way for normal battle framing. Its existing
   transform is preserved. The switch camera was seeded from the former player
   reveal pose; its final framing, like trainer size/height, is owner-authored.

The editor preview shows the trainers and the camera composition. It does not
play the complete battle transition; the owner tests that sequence in PIE.

The current owner-authored views use `/Game/Art/trainer/idle/emerald_back` for
the player and `/Game/Art/trainer/idle/emerald_front` for the opponent. Both
assignments and their actor transforms remain owner-editable. The owner-approved
closed-ball rotation is `/Game/Presentation/Battle/PokemonTransition/Ball/FB_PokeBallRotation`.
The independent `BP_BattlePokemonBall` assigns it under Class Defaults ->
Battle -> Ball. Select `BattlePlayerBall` or `BattleOpponentBall` to author one
side. Edit the inherited `BallFlight` scale/orientation to resize or turn the
art without moving its path. Move the actor to move the ball's authoring origin
and path together. Runtime hand/storage placement samples the corresponding
trainer anchor position only; it does not inherit trainer scale or rotation.
Flight begins at the ball's release anchor and ends at its impact anchor.
Under Battle -> Ball -> Anchors, move the release/open handles or enter X/Y/Z.
Hand/attach, framing, and belt/storage handles stay on the trainer under
Battle -> Pokemon Transition -> Anchors. All five remain editable on their
own placed actors.
`Battle -> Ball -> Timing -> Ball Flight Seconds` controls flight and rotation
duration. `Battle -> Ball -> Motion -> Ball Arc Height` controls the upward arc;
set it to zero for a straight path. The ball stops rotating at Ball Open and
hides at Pokemon Reveal. Battle Animations Off skips the extended flight.

The approved 12-frame source and transparent import atlas are under
`Game/SourceAssets/Presentation/Battle/PokemonTransition/Ball/`. The texture,
12 editable PaperSprites, and flipbook are under the matching Content Browser
`Ball/` folder. The atlas uses a hard alpha mask because the generated source
had a baked checkerboard. The imported sprite is a closed ball; an opening
animation is intentionally not used. At the release point, the closed ball now
disappears into the separately authored release burst described below.

## Release burst and dynamic Pokemon formation

The approved blocky pixel release effect is imported under
`/Game/Presentation/Battle/PokemonTransition/ReleaseBurst/`. Its
`FB_PokemonReleaseBurst` flipbook uses three distinct transparent cells in this
order: small flash, larger burst, and largest explosion. The shared
`BP_BattlePokemonExplosion` previews the effect through its inherited
`ReleaseBurst` component.

The ball uses its `BallOpenLocation` as the release-impact anchor;
the closed ball does not visibly open. Once the three-stage burst finishes, the
presenter forms the actual incoming field `PaperFlipbookComponent`. This means
every species/form keeps its resolved outline and the correct player-back or
opponent-front view instead of using one generic baked silhouette.

On `BattlePlayerExplosion` or `BattleOpponentExplosion`, edit Location,
Rotation, and Scale directly, or edit the `ReleaseBurst` component in
`BP_BattlePokemonExplosion`. Runtime preserves these authored values. If
moving the impact, align the ball's open handle and the explosion actor in the
editor. They are separately editable and do not move or resize each other.
Explosion defaults and placed-instance properties under Battle -> Explosion are:

- `Release Burst Flipbook`
- `Release Burst Seconds`

The presenter retains only formation settings under Battle -> Pokemon
Transition -> VFX:

- `Pokemon Formation Seconds`
- `Formation Start Scale`
- `Formation Start Tint`

`BallOpenLocation` now belongs to each independent ball actor. The trainer,
ball, and explosion retain separate position and presentation controls.
Battle Animations Off skips the extended burst/formation effect and keeps the
existing prompt transition and cleanup behavior.

## Source lookup and local assets

Use the standalone [PokeAPI sprites index](registry/source-indexes/pokeapi-sprites.md)
for the full repository. The local source root is
`%USERPROFILE%\Downloads\Solaris\sprites`. Numeric IDs below were checked
against the companion PokeAPI `data/v2/csv/pokemon.csv`.

Source paths are relative to
`sprites/pokemon/versions/generation-v/black-white/animated/`:

| Species | Front GIF | Back GIF | Current party |
| --- | --- | --- | --- |
| Charizard | `6.gif` | `back/6.gif` | Player |
| Venusaur | `3.gif` | `back/3.gif` | Player and opponent |
| Blastoise | `9.gif` | `back/9.gif` | Player |
| Gyarados | `130.gif` | `back/130.gif` | Opponent |
| Ninetales | `38.gif` | `back/38.gif` | Opponent |

The default catalog contains both views for each species. Existing Charizard,
Venusaur, and Blastoise assets are reused. Gyarados and Ninetales default views
use the existing importer destination convention:
`/Game/Art/Pokemon/<Species>/<Front|Back>/FB_<Species>_<Front|Back>_Idle`.

Source checksums for the four new import inputs:

| Relative source | SHA-256 |
| --- | --- |
| `130.gif` | `aabf473658eb23dc43e546d0483c4cfcb3af6748dece6826ac8fcace42547e61` |
| `back/130.gif` | `71b7dda58956a43615d000538b23ae79c8c2a5c5a2a00a6546a4a842a72402c6` |
| `38.gif` | `ae06aa67222c99af707931807823456c6c140fe736eebd5dbca1e3160c2551f6` |
| `back/38.gif` | `4098dcf1114daafcd990669ae42c7d459cc8c614b161e43fcd38ef923ca4a824` |

The catalog, imported Paper2D assets, and source atlases are local and excluded
from Git under `Game/Content/Art/Pokemon/` and `Game/SourceAssets/Pokemon/`.
See the [external asset registry](registry/external-assets.yaml) for authorized
use. This local source tree has no `.git` metadata; its commit is unknown.

## Validation checkpoint

2026-09-15: the normal Editor Development build passed. The focused non-PIE
Automation export at
`Game/Saved/Automation/Step8FieldSprites-2026-09-15-0001/index.json` reports
8 succeeded, 0 warnings, 0 failed, and 0 not run. This includes both new field
tests and six existing switch/feedback regressions. The four new animation
imports and catalog save succeeded. Owner PIE acceptance was still pending at
that checkpoint.

2026-09-15: the functional transition foundation normal Editor build passed.
The focused non-PIE Automation export at
`Game/Saved/Automation/SwitchTransitionFunctional-20260915-170352/index.json`
reports 16 succeeded, 0 succeeded with warnings, 0 failed, 0 not run, and 0 in
process. It covers the eight coordinator/runtime transition tests, both field
sprite tests, the existing switch runtime test, two switch-feedback tests, and
three Step 3 feedback-order regressions. Owner PIE acceptance remained pending at
the time of this export.

2026-09-15: owner completed the FoundationMap PIE pass and reported no errors.
The functional transition foundation is concluded and accepted for this
implementation slice.

2026-09-15: the Slice 3 authored presenter normal Editor build and Blueprint
compile with warnings treated as errors passed. The focused non-PIE Automation
export at
`Game/Saved/Automation/SwitchTransitionPresenter-20260915-175920/index.json`
reports 17 succeeded, 0 succeeded with warnings, 0 failed, 0 not run, and 0 in
process. It includes the new authored Blueprint/map/camera/fallback binding test
and all 16 transition/field/switch regressions from the accepted functional
foundation. Owner PIE acceptance was recorded separately below.

2026-09-16: the project owner confirmed the Slice 3 FoundationMap PIE check
as passed and accepted. Slice 3 is finished. This acceptance covers the
authored trainer/camera presentation shell and its integration with the
completed functional transition foundation. Slice 4 recall/materialization
VFX, SFX, and cry content remain separate and are not included in this
acceptance.

2026-09-16: Slice 4 audio integration is implemented for owner PIE review. The
four transition cues and five current playable Pokemon cries are real,
owner-previewable SoundWave assets under
`/Game/Presentation/Battle/PokemonTransition/Audio/` and are assigned in the
presenter Blueprint Class Defaults. Recall Conversion and Recall Capture remain
intentional silent fallbacks. The no-visible-Poke-Ball fallback also remains
intentional. VFX and material authoring are deferred and no VFX content was
created in this slice.

The `PokemonSolarusEditor Win64 Development` build and the presenter Blueprint
compile with warnings treated as errors passed. The focused non-PIE Automation
export at
`Game/Saved/Automation/SwitchTransitionVFXAudio-20260916-104208/index.json`
reports 21 succeeded, 0 succeeded with warnings, 0 failed, 0 not run, and 0 in
process. It covers cue order, Recall Capture/Pokemon Reveal synchronization,
Animations Off, skip cleanup, missing-audio fallback, non-blocking tails,
teardown, authored SoundWave assignments, and the existing transition, camera,
field-sprite, switch, and feedback regressions.

2026-09-16: the project owner previewed all nine SoundWave assets, confirmed the
audio content is correct, completed the FoundationMap PIE check, and accepted
the Slice 4 audio integration. The owner noted that the presentation currently
feels fast but accepted it without requesting a timing change. Battle Animations
was verified enabled in the saved Project Settings at acceptance. The absent
world Poke Ball and materialization VFX remain intentional deferred content and
are not part of this acceptance.

Pacing remains manually owner-editable. Global text/checkpoint holds and the
Battle Animations toggle are under Project Settings -> Pokemon Solarus -> Battle
Transition. Camera reveal, ball flight, camera return, and easing are under
Class Defaults -> Battle -> Pokemon Transition -> Presentation in both
`BP_BattlePokemonPlayer` and `BP_BattlePokemonTrainer`. Restart PIE after changing
Project Settings because each transition coordinator copies those values when
it is created.

## Owner PIE check

1. Open FoundationMap and start PIE. Both sprites and health panels should begin
   hidden. The opponent Send-Out line should appear first; Venusaur's front
   animation and panel reveal before the player Send-Out line. Charizard's back
   animation and panel reveal second. Commands become available only afterward.
2. During either initial line, press C or X before the full line is readable. It
   must do nothing. After readability, press C or X; it may advance only to the
   next stable checkpoint. Repeat once without input and confirm it advances
   automatically.
3. Open Pokemon, choose Blastoise, and confirm. Charizard remains visible while
   `Come back, Charizard!` is being revealed, then hides at Recall Capture.
   `Go! Blastoise!` follows automatically; Blastoise appears and starts its back
   animation at the Send-Out checkpoint. No feedback acknowledgement is needed.
4. Switch to Venusaur, then back to Charizard. Confirm the correct default back
   animations. Exercise both C and X after readability, and confirm each skips
   only one checkpoint. Cancel a choice and try a disabled/current-active choice;
   neither field animation should change.
5. Defeat Jack's Venusaur and Gyarados. Confirm the mandatory front animations
   become Gyarados, then Ninetales, during their Send-Out lines without a Recall
   line or stale outgoing sprite.
6. Let a player Pokemon faint and select a legal replacement. Confirm there is
   no Recall line and its back animation and health panel reveal at Send-Out.
7. Disable Battle Animations under Project Settings -> Pokemon Solarus -> Battle
   Transition, restart the battle, and repeat initial deployment and one switch.
   Ordering and text remain intact, but the holds are shorter. Restore the setting
   afterward if normal timing is desired.

Fail if a sprite is wrong, missing after send-out, frozen, shiny/female despite
the default mapping, appears before its checkpoint, remains stale after recall,
or disagrees with the active health-panel name after send-out. Also fail if a
command is usable during initial deployment, a replacement shows Recall, or C/X
skips unreadable text or more than one checkpoint. Report the outgoing/incoming
names, message on screen, timing mode, and whether C or X was used. A short
recording of a failed transition is useful evidence.

## Slice 3 owner PIE check

2026-09-15 editor-preview/camera correction: the normal Editor Development build
and presenter Blueprint compile pass. Final Automation export
`Game/Saved/Automation/SwitchCameraPreview-20260915-04/index.json` reports
18 succeeded, zero warnings, failures, not-run, or in-process tests. It covers
saved previews/two-camera bindings, camera target restoration without transform
changes, runtime visibility, Animations Off, and existing transition/field/switch
regressions. Earlier correction runs exposed test-fixture setup and visibility
assertion issues; this final export supersedes them. Computer-use inspection
confirmed both trainer sprites in the level viewport and switch camera preview.
No agent PIE execution or acceptance was performed. Final composition is still
owner-authored.

1. Open FoundationMap. Confirm `BattlePokemonPlayer` and `BattlePokemonTrainer`
   are both visible without PIE and separately selectable at their feet. Select
   `BattlePokemonTransitionController` and verify its Player/Trainer actor
   bindings plus `Battle Main Camera -> BattleMainCamera` and
   `Battle Switch Camera -> BattleSwitchCamera`.
2. Start PIE. During the opponent's initial Send-Out line, the front-facing
   blue-cap trainer should appear on the opponent side, the view should blend
   to the authored switch camera, and Venusaur should reveal at the normal
   Pokemon Reveal checkpoint. No Poké Ball image, VFX, SFX, or cry is expected.
3. The camera must return to the exact normal battle framing before the player's
   initial Send-Out leg begins. The back-facing blue-cap trainer should then
   appear on the player side, the view should blend to the same authored switch
   camera, and Charizard should reveal at its normal checkpoint. The view
   must return exactly again before commands become available.
4. Open Pokemon and switch Charizard to Blastoise. Confirm the existing Recall
   and Send-Out text order remains unchanged. The player trainer should remain
   the back-facing view; the outgoing sprite should hide at Recall Capture, the
   incoming sprite should reveal at Pokemon Reveal, and the camera should return
   before command control resumes. With no ball visual, the belt/storage,
   attach, release, and open stages must not stall or show the Bag icon.
5. Defeat an opponent Pokemon and replace a fainted player Pokemon. Each forced
   replacement must remain Send-Out-only, show the correct side trainer, reveal
   the correct incoming sprite, restore the camera, and resume without a deadlock.
6. Disable Battle Animations in Project Settings, restart the battle, and repeat
   one initial deployment and one voluntary switch. Text ordering and all stable
   field states must remain correct; the view must stay on BattleMainCamera.
   Restore the setting afterward if desired.

Fail if the wrong trainer orientation appears, either trainer persists after its
leg, the camera jumps to or remains at an incorrect transform, the normal view
drifts after repeated transitions, a Poké Ball/Bag icon appears, text/checkpoint
ordering changes, the wrong Pokemon sprite is shown, or Battle input resumes
before the camera return completes. Report the transition type, side, outgoing
and incoming Pokemon, last readable line, camera state, and whether Animations
was On or Off. A short recording is preferred for any camera or timing failure.

## Slice 4 audio owner PIE check

VFX remains deferred, so no tendrils, energy mass, silhouette, bloom, or other
new visual effect is expected in this check.

1. Before PIE, open
   `/Game/Presentation/Battle/PokemonTransition/Audio/` in the Content Browser.
   Confirm four SFX and five cry assets are visible as SoundWaves and can be
   opened and previewed. Select `BP_BattlePokemonTransitionPresenter` and confirm
   the same assets are editable under Class Defaults -> Battle -> Pokemon
   Transition -> Audio.
2. Start FoundationMap PIE with Battle Animations On. During both opponent and
   player initial Send-Out, hear the ball throw/whoosh before the opening burst,
   then the short materialization-energy cue. The reveal accent and the correct
   species cry must begin at Pokemon Reveal, not before it. The human player
   should hear the same non-spatial cue treatment for player and opponent legs.
   No visible Poke Ball is expected.
3. Voluntarily switch Charizard to Blastoise. Charizard must remain visible
   throughout Recall Charge, Recall Conversion, and Recall Transfer, and hide
   only at Recall Capture. Recall Conversion and Recall Capture are currently
   silent by owner decision. Blastoise must remain hidden until Pokemon Reveal;
   its reveal accent and Blastoise cry begin at that reveal checkpoint.
4. Repeat a switch and use C once, then X once, only after each line becomes
   readable. Each key may advance only to the existing safe checkpoint. Any
   temporary throw/open/materialization sound must not remain stuck or restart;
   a reveal accent or cry already started may finish as a harmless tail. The
   sprite state, camera, and input lock must still resolve normally.
5. Disable Battle Animations in Project Settings -> Pokemon Solarus -> Battle
   Transition, restart PIE, and repeat initial deployment plus one voluntary
   switch. The abbreviated path must keep the same capture/reveal ordering and
   correct cries, omit the extended materialization cue, show no new VFX, and
   return control without waiting for audio tails. Restore the setting afterward.
6. Test missing-content fallback one assignment at a time: exit PIE, temporarily
   clear Ball Open Sound, then one active species cry in the presenter Class
   Defaults; save, restart PIE, and exercise the affected Send-Out. Each missing
   asset must be silent without blocking, changing sprite checkpoints, or
   locking input. Exit PIE and restore both assignments before acceptance.
7. Across the checks above, the view must return exactly to `BattleMainCamera`
   before command input resumes. Repeated switches must not drift the main or
   switch camera and must not leave a trainer, temporary audio component, or
   stale sprite behind. Ending PIE during a cue and starting a fresh PIE session
   must not continue old transition audio.

Fail if the outgoing sprite hides before Recall Capture, the incoming sprite or
cry occurs before Pokemon Reveal, a wrong cry plays, player/opponent cue treatment
differs to the human listener, a temporary cue loops or survives its checkpoint,
Animations Off plays the extended materialization cue, missing content blocks the
sequence, a visible Poke Ball or unapproved VFX appears, the camera fails to
restore, or input resumes late/never. Report side, outgoing/incoming Pokemon,
last readable line, cue heard, Animations setting, skip key, and camera state; a
short recording is preferred for any timing or audio failure.

## Current world-ball owner acceptance

The Slice 3 and Slice 4 checklists above record their earlier acceptance state;
their "no visible ball" expectation was correct then and is superseded for this
new ball-flight slice. The owner completed this PIE check and reported `PIE
pass` on 2026-09-16. Keep the checklist below as the repeatable verification
procedure after changing anchors, scale, orientation, arc height, or timing.

1. In the Content Browser, open
   `/Game/Presentation/Battle/PokemonTransition/Ball/FB_PokeBallRotation`.
   Confirm all 12 closed-ball frames are visible without a checkerboard and
   the whole red/white shell tumbles. Open `BP_BattlePokemonBall` and confirm
   its `BallFlight` preview. In FoundationMap select each independent ball
   actor and confirm its authored origin previews at the matching trainer hand.
2. Start FoundationMap PIE with Battle Animations On. Watch opponent Venusaur
   and then player Charizard initial deployment. Each trainer should show the
   same closed-ball sprite at the hand, release it with the existing throw
   sound, and send it along an upward arc to that side's authored Ball Open
   anchor. The ball rotates during flight, stops at Ball Open, and disappears
   when the Pokemon is revealed. Trainer/camera, text, cries, and input timing
   should remain as previously accepted.
3. Switch Charizard to Blastoise. The outgoing Charizard remains until Recall
   Capture. The new ball should be visible for Blastoise's Send-Out leg; it
   should not leave a stale sprite or a stuck ball after reveal. Repeat a
   switch with C or X after the text is readable; a skip must settle the ball
   and Pokemon at the same safe checkpoint without keeping the rotation alive.
4. Check a faint replacement. It should have only the incoming ball flight,
   with no new Recall leg. Disable Battle Animations, restart PIE, and check
   one initial send-out plus one voluntary switch. The abbreviated path must
   reach the correct reveal promptly, without an extended rotating flight.

Fail if checkerboard pixels show, the sprite faces edge-on or appears backward
from the authored camera, the ball is too large/small or off the throw path,
rotation continues after Ball Open, a skipped or Animations-Off transition
leaves a ball behind, or control returns before the camera and field sprite
settle. Report the side, transition type, Animations setting, and a short
recording or screenshot if framing or masking looks wrong. Size, component
orientation, anchors, arc height, and flight time remain owner-editable in the
independent ball Blueprint and on the two placed ball actors in FoundationMap.

## Release burst owner PIE check

The owner reported `PIE pass` and accepted this slice as successful on
2026-09-16. Build, Blueprint compile, editor-preview, and non-PIE Automation also
passed. Keep the following checklist for repeat verification after changes.

1. Before PIE, open
   `/Game/Presentation/Battle/PokemonTransition/ReleaseBurst/T_PokemonReleaseBurst`
   or `FB_PokemonReleaseBurst`. Confirm three transparent blocky stages are
   visible in order: small flash, larger burst, largest explosion. Select
   `BP_BattlePokemonExplosion` and confirm its `ReleaseBurst` preview
   and explosion defaults are editable. The presenter retains formation settings.
2. Start FoundationMap PIE with Battle Animations On. Watch Venusaur's initial
   opponent Send-Out and Charizard's player Send-Out. The closed ball must reach
   the authored release point, disappear into the three-stage explosion without
   opening, and then form Venusaur's front sprite or Charizard's back sprite from
   a small cyan-white form into its normal size and color.
3. Switch Charizard to Blastoise, then exercise Gyarados and Ninetales through
   opponent replacement if practical. Each effect must form the actual incoming
   species outline and correct side view; it must not reuse Charizard's shape or
   a generic Pokemon silhouette.
4. Repeat one voluntary switch using C or X only after the line is readable.
   The skip must land on the normal incoming sprite with no burst, tint, scale,
   ball, or stale outgoing sprite left behind.
5. Disable Battle Animations, restart PIE, and repeat one initial Send-Out and
   one voluntary switch. The extended three-stage burst/formation must be
   skipped, while the correct incoming Pokemon, cry, camera return, and input
   timing still settle normally. Restore the setting afterward.

Fail if the shell hinges or opens, any of the three burst stages is missing or
out of order, transparency shows a box/checkerboard, formation uses the wrong
species or side view, the final sprite stays scaled/tinted/frozen, skip leaves a
temporary visual behind, or the battle fails to regain control. Report the
side, incoming Pokemon, Animations setting, and a short recording of the failure.

2026-09-16 validation: `PokemonSolarusEditor Win64 Development` passed; the
presenter Blueprint compiled with warnings treated as errors; editor inspection
confirmed the five imported ReleaseBurst assets and transparent three-stage
preview. `Game/Saved/Automation/BattleReleaseVFX-20260916-02/index.json` reports
15 succeeded, 0 succeeded with warnings, 0 failed, 0 not run, and 0 in process.
The tests cover the release atlas cells/material, saved presenter binding,
ball-to-burst handoff, use of the actual incoming sprite, scale/tint restoration,
Animations Off, skip/cleanup, coordinator/runtime, audio, camera, and existing
ball regressions. Codex did not run or inspect PIE.
