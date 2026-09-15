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

The initial validated battle presentation selects both active species from the
catalog. An unchanged refresh preserves the current animation time.

A confirmed voluntary switch hides and stops the outgoing animation when
`Come back` begins. Acknowledging recall with C/X assigns, restarts, and reveals
the incoming animation with `Go!`. Mandatory replacement shows its incoming
animation immediately with `Go!` and has no recall step. Canceling or rejecting
a switch request never reaches this presentation change.

The native GameMode owns the existing switch event checks and feedback
acknowledgment. The private `BattlePokemonFieldPresentation` bridges those
checkpoints to Paper2D. It holds queued animations across garbage collection.
Missing catalog entries or invalid actor bindings produce an explicit
presentation failure instead of showing an unrelated species.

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
imports and catalog save succeeded. Owner PIE acceptance is still pending.

## Owner PIE check

1. Open FoundationMap and start PIE. Confirm Charizard back and Venusaur front
   idle animations appear in the usual positions.
2. Open Pokemon, choose Blastoise, and confirm. Charizard should disappear during
   `Come back, Charizard!`. Acknowledge with C or X: Blastoise should appear and
   start animating with `Go! Blastoise!`.
3. Switch to Venusaur, then back to Charizard. Confirm the correct default back
   animations and repeat the acknowledgment with both C and X.
4. Cancel a Pokemon choice and try a disabled/current-active choice. Neither
   field animation should change.
5. Defeat Jack's Venusaur and Gyarados. Confirm the mandatory front animations
   become Gyarados, then Ninetales, at their `Go!` messages without recall.
6. Let a player Pokemon faint and select a legal replacement. Its back animation
   should appear at `Go!` without recall.

Fail if a sprite is wrong, missing after send-out, frozen, shiny/female despite
the default mapping, or disagrees with the active health-panel name after
send-out. Report the outgoing/incoming names, message on screen, and whether C
or X was used. A short recording of a failed transition is useful evidence.
