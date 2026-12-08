# Debuff camera family

`User (0.8-1.0 s: gesture such as a cry, glare, or wag) → Target (0.8 s: falling streaks) → Main`

Stat drops on the target: Growl, Leer, Tail Whip, and similar. Roar, listed
here, ends on the target leaving instead of streaks.

## VFX families

| VFX family | Shape and elements |
| --- | --- |
| Debuff | The user's gesture, then falling streaks on the target |

## Moves (15)

Defined moves in `Game/SourceData/Battle/Initial/moves.json` that use this
family. Add a row when a move is defined; a move with its own presentation
also gets a file in `moves/`.

| Move | Type | Category | VFX family | Notes |
| --- | --- | --- | --- | --- |
| Baby-Doll Eyes | Fairy | Status | Debuff |  |
| Charm | Fairy | Status | Debuff |  |
| Fake Tears | Dark | Status | Debuff |  |
| Feather Dance | Flying | Status | Debuff |  |
| Growl | Normal | Status | Debuff | spread move |
| Kinesis | Psychic | Status | Debuff |  |
| Leer | Normal | Status | Debuff | spread move |
| Metal Sound | Steel | Status | Debuff |  |
| Roar | Normal | Status | Utility | switches out |
| Sand Attack | Ground | Status | Debuff |  |
| Scary Face | Normal | Status | Debuff |  |
| Screech | Normal | Status | Debuff |  |
| Smokescreen | Normal | Status | Debuff |  |
| Sweet Scent | Normal | Status | Debuff | spread move |
| Tail Whip | Normal | Status | Debuff | spread move |
