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

## Editing and validation

Edit shared defaults in the relevant Blueprint; edit a FoundationMap instance
when the change is map-specific. Keep preview assets visible in the editor.
Compile changed Blueprints and run focused non-PIE validation. The owner alone
performs PIE and accepts timing, framing, and appearance.

See `docs/asset-pipeline/source-indexes/pokeapi-sprites.md` and
`docs/asset-pipeline/external-assets.yaml` before working with local sprite sources.
