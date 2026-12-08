# Bite camera family

`Main (0.3 s: user springs) → Target (0.8-1.0 s: jaws close, type burst) → Main`

In USUM, Bite and Ice Fang cut straight to the target with the jaws
closing; there is no Attacker close-up. Fire, Ice, Thunder, and Poison Fang
reuse this sequence and change only the burst at the bite. Fire Fang, Ice
Fang, and Thunder Fang are planned (see their files in `moves/`).

## VFX families

| VFX family | Shape and elements |
| --- | --- |
| Fang | Two jaw plates close on the target, bite flash, type particles |

## Moves (6)

Defined moves in `Game/SourceData/Battle/Initial/moves.json` that use this
family. Add a row when a move is defined; a move with its own presentation
also gets a file in `moves/`.

| Move | Type | Category | VFX family | Notes |
| --- | --- | --- | --- | --- |
| Bite | Dark | Physical | Fang |  |
| Crunch | Dark | Physical | Fang |  |
| Hyper Fang | Normal | Physical | Fang |  |
| Leech Life | Bug | Physical | Fang | drains HP |
| Poison Fang | Poison | Physical | Fang | type burst at impact |
| Super Fang | Normal | Physical | Fang |  |
