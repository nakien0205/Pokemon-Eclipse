# Effect design rules

Rules that make a move effect read, and the colour language per type. Shapes
per VFX family are in the family files under `../families/`.

## Rules that make an effect read

1. **Anticipation sells power.** Charge at the user before releasing. Stronger
   moves get a longer charge, a bigger glow, and a darker backdrop.
2. **Impact is the payoff.** The impact is the largest, brightest moment and
   sits on the target, in its close-up shot.
3. **Grade the world for focus.** Darken, tint, or swap the background for
   most moves (USUM examples in `usum-reference.md`).
4. **One readable shape per family.** A beam is a continuous ribbon, a pulse is
   expanding rings, a fang is two jaws closing. The type changes the colour
   and the small particles, not the core shape.
5. **Residue lingers briefly.** Smoke after fire, frost after ice, and sparks
   after electricity linger into the return shot and then fade.
6. **Stat changes have a fixed language.** A rise shows warm streaks rising
   around the Pokemon; a fall shows cool streaks falling. A sharp change uses
   more and faster streaks. Use the same look for every move.
7. **Keep flashes gentle.** Avoid rapid full-screen strobing. Limit
   full-screen white to one short pulse per move.

## Family variants

- **Elemental contact:** Fire Punch, Ice Fang, and similar moves are Strike or
  Fang plus a type burst at impact.
- **Multi-hit:** the first hit plays the full effect; later hits replay only
  the impact.
- **Two-turn:** the charge turn plays a Self aura style effect; the attack turn
  plays the attack family.

## Type colour language

Each type owns a palette and motif. Set the colours on material parameters,
not in the texture.

| Type | Palette | Motifs | Residue |
| --- | --- | --- | --- |
| Normal | White, pale grey | Impact stars, shock rings | Dust |
| Fire | Yellow core, orange body, red rim | Flame puffs, embers | Dark smoke |
| Water | Deep blue, cyan, white foam | Bubbles, rings, splashes | Droplets |
| Electric | Yellow, white core | Zigzag bolts, sparks | Crackle |
| Grass | Leaf green, lime | Leaves, seeds, sparkles | Floating leaves |
| Ice | Cyan, white core, deep blue rim | Shards, six-armed crystals | Frost mist |
| Fighting | Orange, red | Big impact stars, speed lines | Dust |
| Poison | Purple, magenta | Bubbles, sludge drops | Purple gas |
| Ground | Brown, ochre | Cracks, rocks, dust | Dust cloud |
| Flying | White, pale blue | Wind streaks, feathers | Swirling air |
| Psychic | Pink, violet | Rings, distortion waves | Shimmer |
| Bug | Lime, yellow-green | Wing glints, stingers | Small sparkles |
| Rock | Grey, tan | Stones, gravel | Gravel |
| Ghost | Violet, black | Wisps, shadow hands | Dark wisps |
| Dragon | Indigo, violet, teal | Draconic energy, scales | Violet sparks |
| Dark | Black, dark red | Jaws, claws, shadow | Black smoke |
| Steel | Silver, white glint | Metallic flashes, gears | Glints |
| Fairy | Pink, white | Hearts, sparkles, petals | Pink sparkles |
