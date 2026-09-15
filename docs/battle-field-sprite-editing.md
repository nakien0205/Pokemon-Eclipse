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
