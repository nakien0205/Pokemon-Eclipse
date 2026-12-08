# Build pipeline

How a move's effect and cameras are built and placed, and the checklist per
move. The steps follow the Ice Beam layout (`Game/Tools/BattleVFX/IceBeam/`);
each script's header says how to run it.

## Steps

1. **Shape sheet:** a deterministic Python generator draws the move's pixel
   shapes into a sprite sheet. Channels: R holds the toon band
   (outline/body/core), G the thickness (drives the fade-away), and A the
   mask. Output: `Game/SourceAssets/Presentation/Battle/MoveVFX/<Move>/`.
2. **Material:** import the sheet and build `M_<Move>` on the shared toon
   layout from `M_FlameCloud`. The palette lives on material parameters
   (Outline/Body/Core, Brightness), so a family reuses one material layout.
3. **Niagara systems:** build `NS_<Move>` (user and travel) and
   `NS_<Move>Impact` (target) in the full editor. A commandlet saves stale
   compile data. Every emitter reads
   `frac((Engine.Time - User.StartTime) / User.LoopDuration)`, so the presenter
   drives one timeline and the editor preview loops. Keep a sparkle emitter
   first in each system: in UE 5.8 a crystal emitter built as the first
   emitter runs Disabled.
4. **Placement:** a placement script adds the effect actors and cameras under
   the FoundationMap Outliner folder `BattleMoveVFX/<Move>`. It adds one set
   per attacking side and one presenter entry per side, with the family's
   camera shots as `EffectCamera` plus `Follow Up Shots`.
5. **Backdrop (optional):** for a world grade, add a backdrop card or light as
   an extra effect actor. The presenter shows effect actors only while the
   effect plays, and they stay visible in the editor. Check post-process
   volumes before relying on them, because hiding a volume may not disable it.

## Placement rules

- The Pokemon are flat cards facing the main camera (-X). Put the impact
  70 units in front of the target card (toward the camera that sees the
  impact), or the card will clip the burst.
- Beams start at the user's mouth point (Flamethrower's
  `BattleFlamethrowerFlame` is the player-side anchor) and aim at the target's
  impact point.
- Effects must stay inside the frame of the shot that shows them. Check every
  phase in its own camera.

## Checklist per move

1. Find the move's family (`rg -n "^\| <Move> \|" ../families`) and read that
   family file: camera sequence and VFX shape.
2. Watch the USUM reference for the move, or for its family
   (`usum-reference.md`). Note the phase timing and the backdrop, not the art.
3. Reuse the family's sheet, material, and systems if they exist. Otherwise
   build the family first.
4. Set the type palette (`effect-design.md`) and the duration (within the
   family budget).
5. Place both sides and bind both presenter entries.
6. Render each shot in an editor capture and compare it with the reference
   frames.
7. Hand the PIE test to the owner. The owner accepts or asks for fixes.
8. Create or update `../moves/<MoveName>.md` (see the README in
   `move-presentation/` for its layout).
