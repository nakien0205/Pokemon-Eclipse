# Ranged camera family

`Attacker (1.2-1.8 s: charge, release) → Target (1.0-1.2 s: impact) → Main`

Ice Beam, Water Pulse, and Flamethrower all use this sequence; only the
effect differs.

- **Player:** over the user's shoulder, then the opponent's front, with the
  impact entering from the left.
- **Opponent:** the opponent's front as the beam leaves toward the camera,
  then the player's Pokemon from behind as the beam arrives from the right and
  bursts on it. This matches USUM's opponent Ice Beam.
- **Variants:**
  - On-target, Bolt, Erupt: a short Attacker (eyes glow, a pose), then Target.
  - Drain: Target first (orbs leave), then User (orbs arrive, heal sparkle).
  - Volley and other multi-hit moves: the first hit plays in full; later hits
    flash on Main.

`moves/IceBeam.md` holds the placed Ranged cameras for both sides; start new
Ranged moves from them.

## VFX families

| VFX family | Shape and elements |
| --- | --- |
| Beam | Muzzle glow, continuous core and outer ribbon, streak particles, impact burst |
| Stream | Noisy cone of puffs or droplets, widening with distance, splash on impact |
| Pulse | Expanding rings or waves travelling to the target |
| Orb | One thrown ball or blade with a trail and an impact burst |
| Volley | Several small projectiles; each hit flashes |
| Bolt | Lightning from the user or from the sky onto the target |
| On-target | The effect forms on the target with no travel |
| Erupt | The effect rises from the ground or falls onto the target |
| Drain | Orbs flow from the target to the user, then a heal sparkle |

## Moves (67)

Defined moves in `Game/SourceData/Battle/Initial/moves.json` that use this
family. Add a row when a move is defined; a move with its own presentation
also gets a file in `moves/`.

| Move | Type | Category | VFX family | Notes |
| --- | --- | --- | --- | --- |
| Absorb | Grass | Special | Drain |  |
| Acid Spray | Poison | Special | Stream |  |
| Air Slash | Flying | Special | Orb |  |
| Aura Sphere | Fighting | Special | Orb |  |
| Aurora Beam | Ice | Special | Beam |  |
| Barrage | Normal | Physical | Volley | multi-hit |
| Bone Rush | Ground | Physical | Volley | multi-hit |
| Bonemerang | Ground | Physical | Orb | multi-hit |
| Bubble Beam | Water | Special | Stream |  |
| Bug Buzz | Bug | Special | Pulse |  |
| Bullet Seed | Grass | Physical | Volley | multi-hit |
| Confusion | Psychic | Special | On-target |  |
| Dark Pulse | Dark | Special | Pulse |  |
| Discharge | Electric | Special | Bolt |  |
| Dragon Breath | Dragon | Special | Stream |  |
| Dragon Pulse | Dragon | Special | Pulse |  |
| Dragon Rage | Dragon | Special | Stream |  |
| Earth Power | Ground | Special | Erupt |  |
| Egg Bomb | Normal | Physical | Orb |  |
| Ember | Fire | Special | Orb |  |
| Extrasensory | Psychic | Special | On-target |  |
| Fire Blast | Fire | Special | Orb |  |
| Flamethrower | Fire | Special | Stream | **built** |
| Flash Cannon | Steel | Special | Beam |  |
| Giga Drain | Grass | Special | Drain |  |
| Gunk Shot | Poison | Physical | Orb |  |
| Hydro Pump | Water | Special | Stream |  |
| Hyper Beam | Normal | Special | Beam | recharge turn |
| Ice Beam | Ice | Special | Beam | **built** |
| Ice Shard | Ice | Physical | Orb |  |
| Icicle Crash | Ice | Physical | Erupt |  |
| Icicle Spear | Ice | Physical | Volley | multi-hit |
| Inferno | Fire | Special | Erupt |  |
| Leaf Tornado | Grass | Special | Erupt |  |
| Magical Leaf | Grass | Special | Volley |  |
| Magnet Bomb | Steel | Physical | Orb |  |
| Mega Drain | Grass | Special | Drain |  |
| Mirror Shot | Steel | Special | Beam |  |
| Mud Bomb | Ground | Special | Orb |  |
| Mud Shot | Ground | Special | Orb |  |
| Mud-Slap | Ground | Special | Orb |  |
| Night Shade | Ghost | Special | On-target |  |
| Pin Missile | Bug | Physical | Volley | multi-hit |
| Poison Sting | Poison | Physical | Orb |  |
| Power Gem | Rock | Special | Beam |  |
| Psybeam | Psychic | Special | Beam |  |
| Psychic | Psychic | Special | On-target |  |
| Rock Blast | Rock | Physical | Volley | multi-hit |
| Rock Throw | Rock | Physical | Orb |  |
| Rock Tomb | Rock | Physical | Erupt |  |
| Seed Bomb | Grass | Physical | Orb |  |
| Shadow Ball | Ghost | Special | Orb |  |
| Shock Wave | Electric | Special | Bolt |  |
| Signal Beam | Bug | Special | Beam |  |
| Sludge | Poison | Special | Orb |  |
| Sludge Bomb | Poison | Special | Orb |  |
| Smog | Poison | Special | Stream |  |
| Sonic Boom | Normal | Special | Pulse |  |
| Spike Cannon | Normal | Physical | Volley | multi-hit |
| Swift | Normal | Special | Volley | spread move |
| Thunder | Electric | Special | Bolt |  |
| Thunder Shock | Electric | Special | Bolt |  |
| Thunderbolt | Electric | Special | Bolt |  |
| Vacuum Wave | Fighting | Special | Pulse |  |
| Water Gun | Water | Special | Stream |  |
| Water Pulse | Water | Special | Pulse |  |
| Zap Cannon | Electric | Special | Orb |  |
