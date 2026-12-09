# Quake camera family

`User (0.5 s: jump or stomp, backdrop black) → Field wide, high (2-3 s: shake, cracks, debris) → Main`

USUM swaps the ground for cracked earth and keeps the player on the left,
even when the opponent uses the move.

## VFX families

| VFX family | Shape and elements |
| --- | --- |
| Quake | The whole field shakes; cracks and debris |

## Moves (2)

Defined moves in `Game/SourceData/Battle/Initial/moves.json` that use this
family. Add a row when a move is defined; a move with its own presentation
also gets a file in `moves/`.

| Move | Type | Category | VFX family | Notes |
| --- | --- | --- | --- | --- |
| Earthquake | Ground | Physical | Quake | spread move; built and owner-accepted, own file (`../moves/Earthquake.md`) |
| Fissure | Ground | Physical | Quake |  |
