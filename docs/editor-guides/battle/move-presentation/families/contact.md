# Contact camera family

`Chase (0.5-0.7 s: user lunges) → Target (0.5-0.8 s: impact star) → Main (user back in place)`

USUM's Tackle and U-turn follow the user from behind as it dashes, then show
the target at impact. Multi-hit contact moves lunge once and repeat the impact.
Elemental contact moves (Fire Punch and similar) add a type burst at impact.
The attacker lunge is not built yet (see `reference/camera-stage.md`).

## VFX families

| VFX family | Shape and elements |
| --- | --- |
| Strike | The user lunges; impact star at the contact point (fist, foot, head, or body) |
| Cut | Arc slashes (claws, wings, blades) or point stabs (horn, beak, stinger) |
| Bind | A wrap or whip coils around the target, then squeezes |

## Moves (76)

Defined moves in `Game/SourceData/Battle/Initial/moves.json` that use this
family. Add a row when a move is defined; a move with its own presentation
also gets a file in `moves/`.

| Move | Type | Category | VFX family | Notes |
| --- | --- | --- | --- | --- |
| Aerial Ace | Flying | Physical | Cut |  |
| Aqua Jet | Water | Physical | Strike | type burst at impact |
| Aqua Tail | Water | Physical | Strike | type burst at impact |
| Astonish | Ghost | Physical | Strike |  |
| Body Slam | Normal | Physical | Strike |  |
| Bone Club | Ground | Physical | Strike | no contact: short lunge |
| Brick Break | Fighting | Physical | Strike |  |
| Bullet Punch | Steel | Physical | Strike |  |
| Close Combat | Fighting | Physical | Strike |  |
| Comet Punch | Normal | Physical | Strike | multi-hit |
| Constrict | Normal | Physical | Bind |  |
| Crush Claw | Normal | Physical | Cut |  |
| Dizzy Punch | Normal | Physical | Strike |  |
| Double Hit | Normal | Physical | Strike | multi-hit |
| Double Kick | Fighting | Physical | Strike | multi-hit |
| Double Slap | Normal | Physical | Strike | multi-hit |
| Double-Edge | Normal | Physical | Strike | recoil |
| Dragon Claw | Dragon | Physical | Cut |  |
| Dragon Rush | Dragon | Physical | Strike |  |
| Drill Peck | Flying | Physical | Cut |  |
| Dual Chop | Dragon | Physical | Strike | multi-hit |
| Dynamic Punch | Fighting | Physical | Strike |  |
| Extreme Speed | Normal | Physical | Strike |  |
| Feint Attack | Dark | Physical | Strike |  |
| Fire Punch | Fire | Physical | Strike | type burst at impact |
| Fury Attack | Normal | Physical | Cut | multi-hit |
| Fury Swipes | Normal | Physical | Cut | multi-hit |
| Guillotine | Normal | Physical | Cut |  |
| Headbutt | Normal | Physical | Strike |  |
| Heart Stamp | Psychic | Physical | Strike |  |
| High Horsepower | Ground | Physical | Strike |  |
| Horn Attack | Normal | Physical | Cut |  |
| Horn Drill | Normal | Physical | Cut |  |
| Ice Punch | Ice | Physical | Strike | type burst at impact |
| Iron Head | Steel | Physical | Strike |  |
| Iron Tail | Steel | Physical | Strike |  |
| Knock Off | Dark | Physical | Strike | item cue |
| Lick | Ghost | Physical | Strike |  |
| Mach Punch | Fighting | Physical | Strike |  |
| Mega Kick | Normal | Physical | Strike |  |
| Mega Punch | Normal | Physical | Strike |  |
| Megahorn | Bug | Physical | Cut |  |
| Metal Claw | Steel | Physical | Cut |  |
| Meteor Mash | Steel | Physical | Strike |  |
| Peck | Flying | Physical | Cut |  |
| Play Rough | Fairy | Physical | Strike |  |
| Poison Jab | Poison | Physical | Cut |  |
| Pound | Normal | Physical | Strike |  |
| Power Whip | Grass | Physical | Bind |  |
| Quick Attack | Normal | Physical | Strike |  |
| Rapid Spin | Normal | Physical | Strike |  |
| Razor Shell | Water | Physical | Cut |  |
| Rolling Kick | Fighting | Physical | Strike |  |
| Scratch | Normal | Physical | Cut |  |
| Seismic Toss | Fighting | Physical | Strike |  |
| Shadow Punch | Ghost | Physical | Strike |  |
| Slam | Normal | Physical | Strike |  |
| Spark | Electric | Physical | Strike | type burst at impact |
| Steamroller | Bug | Physical | Strike |  |
| Stomp | Normal | Physical | Strike |  |
| Strength | Normal | Physical | Strike |  |
| Submission | Fighting | Physical | Strike | recoil |
| Tackle | Normal | Physical | Strike |  |
| Take Down | Normal | Physical | Strike | recoil |
| Thief | Dark | Physical | Strike | item cue |
| Thunder Punch | Electric | Physical | Strike | type burst at impact |
| U-turn | Bug | Physical | Strike | switches out |
| Vice Grip | Normal | Physical | Cut |  |
| Vine Whip | Grass | Physical | Bind | **built**; Gen 8 style by owner request: target shot only, vines rise beside the target (`moves/VineWhip.md`) |
| Vital Throw | Fighting | Physical | Strike |  |
| Waterfall | Water | Physical | Strike | type burst at impact |
| Wild Charge | Electric | Physical | Strike | recoil; type burst at impact |
| Wing Attack | Flying | Physical | Cut |  |
| Wrap | Normal | Physical | Bind |  |
| X-Scissor | Bug | Physical | Cut |  |
| Zen Headbutt | Psychic | Physical | Strike |  |
