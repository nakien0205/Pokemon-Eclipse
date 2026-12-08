# Battle field and transition editing

## Field Pokemon

`/Game/Art/Pokemon/DA_BattleFieldSprites` maps `Species.<Name>` to editable
front and back PaperFlipbooks. FoundationMap uses exactly two placed
PaperFlipbookActors:

| Tag | View |
| --- | --- |
| `Battle.Field.PlayerPokemon` | Back |
| `Battle.Field.OpponentPokemon` | Front |

Keep one different actor for each tag. Actor transform, scale, rotation, and
material overrides remain authored on the placed actor.

## Independent transition actors

FoundationMap contains the nonvisual
`Battle.PokemonTransition.Presenter` and separate placed actors for player and
opponent trainer, ball, and release burst. Trainers own trainer art and their
anchors; balls own flight path, flipbook, duration, and arc; explosions own the
burst flipbook, duration, and transform. They are independently selectable and
must not be attached to each other.

Use `BattleMainCamera` for normal framing and `BattleSwitchCamera` for
transition framing. Their transforms remain owner-authored. The presenter binds
the cameras and six presentation actors; it does not own their presentation
values.

## Runtime contract

Initial send-out reveals opponent front then player back. A confirmed voluntary
switch recalls the outgoing sprite before revealing the incoming one; a
mandatory replacement only reveals the incoming sprite. Cancelled or rejected
switches do not change field presentation. Missing catalog or actor bindings
fail closed by leaving the sprite hidden.

`Project Settings → Pokemon Solarus → Battle Transition` owns the animation
toggle and timing. Animations Off keeps ordered text/checkpoints while skipping
extended presentation.

The closed ball uses `FB_PokeBallRotation`. It disappears at its impact anchor;
`FB_PokemonReleaseBurst` then plays its three stages and the resolved incoming
field sprite forms. The ball does not use an opening animation.

## Move effects and hit reactions

FoundationMap's Outliner folder `BattleMoveVFX` holds `BattleMoveEffectPresenter`
and `BattleHitReaction`. On the presenter, each `Effects` entry names a move
(`Move.Flamethrower`), the attacking side, the effect camera, optional
`Follow Up Shots` (a camera and a start time each, cut to in turn), the placed
effect actors, and a duration. The listed actors stay visible in the editor and are
shown in game only while their effect plays. The Niagara systems read the
`StartTime` and `LoopDuration` user parameters the presenter sets. HP changes
for that message wait until the effect ends, and C/X is ignored meanwhile.
The Battle text box (`Border_BattleTextBox` in `WBP_BattleHUD`) hides while
the effect plays and returns with its message afterwards; the Designer view
is unchanged.

Each move's actors live in `BattleMoveVFX/<Move>`. Per-move cameras, actors,
assets, and rebuild scripts are documented in
`move-presentation/moves/<MoveName>.md` (for example `IceBeam.md`); find a
move's file with `rg --files docs/editor-guides/battle/move-presentation/moves`.

`BattleHitReaction` flashes and shakes any field Pokemon that loses HP. Edit its
flash colour, flash count, shake distance, swings, and duration on the placed
actor. Animations Off skips both move effects and hit reactions.

## Editing and validation

Edit shared defaults in the relevant Blueprint; edit a FoundationMap instance
when the change is map-specific. Keep preview assets visible in the editor.
Compile changed Blueprints and run focused non-PIE validation. The owner alone
performs PIE and accepts timing, framing, and appearance.

See `docs/asset-pipeline/source-indexes/pokeapi-sprites.md` and
`docs/asset-pipeline/external-assets.yaml` before working with local sprite sources.
