# Battle Info reference redesign

The panel is authored in `/Game/UI/Battle/WBP_BattleInfo`. Its dialog background
is medium gray (#808080), as requested in the owner's follow-up. The existing
navigation controls are retained. The reference supplies layout
proportions, not colors. Weather, Field Effects, and Side Conditions retain their
existing widgets, text, styling, and data behavior.

## Continuation checkpoint — 2026-09-13

**Saved and validated without PIE; owner acceptance pending.** The combined render now
shows the existing HP gradient at the correct fraction. The missing fill was
resolved in the offscreen test: wait for material shader compilation after
Slate's first paint, then repaint before capture. Waiting only before the first
paint did not produce a complete capture. Each HP-state capture uses a fresh
transient WBP instance on a separate engine frame. The complete `ally.png`
capture is the layout evidence. Some later diagnostic images still omit static
text; those images are used only for their asserted HP pixels, not complete
page-presentation evidence.
No health-panel styling, material, or runtime binding
was changed to obtain the fill.

The accepted Battle Info in `production/session-state/active.md` predates this
redesign. This redesign still requires the owner's actual-size PIE acceptance.

Owner follow-up: use 200:80 for the sprite, restore the typing's original
aspect ratio, and choose a gray background so black outlines can be inspected.
The saved sprite slot is 200 x 80 at header position (0, 100). The sprite's
source is 40 x 30; the owner explicitly requested 200:80 after this distinction
was explained. Both type badges are 160 x 64, preserving their source 200:80
ratio and the owner's latest positions at (850, 104) and (1020, 104).
The dialog uses #808080 with a white brush tint. Existing material colors,
health-panel internals, stat rows and controls are preserved.
The offscreen color correction is complete: render linear RGB, explicitly
convert to sRGB BGRA8, then export PNG. The earlier gamma-corrected renderer
plus export washed out colors. The final capture matches the source sprite's
main orange exactly (214/99/66); sampled Fire badge is 255/69/34 versus source
255/68/34. No source texture, material color, or runtime tint changed.

Latest validation: normal Editor Development build succeeds. Export
`Game/Saved/Automation/Step8BattleInfoRedesign/Run12/index.json` reports one
passed test, zero failures/warnings. It checks existing bindings/page clearing
and six actual-WBP rendered HP states across separate frames: ally 37, 0, 77,
153 out of 153, and opponent 0 and 77 out of 153. Pixel coverage is 70, 0,
145, 288, 0 and 145 across a 289.12-pixel bar, within the antialiasing tolerance.
Images are in the same parent folder: `ally.png`, `ally-hp-0.png`,
`ally-hp-77.png`, `ally-hp-153.png`, `opponent-empty.png`, and
`opponent-damaged.png`. Run12 loads the saved final sizing/background edit in
a separate command-line editor process. The WBP compile succeeded; saving was
verified with `is_dirty` returning false. The live editor remains open.

The user authorized this redesign: Pokemon sprite left of the card, reused
health-panel design and behavior except both status backings, actual health,
supplied type badges and arrows, reference proportions scaled as closely as
possible to the current panel, white dots, and roughly 2 pixels between
adjacent arrow base endpoints. The later gray-background instruction supersedes
the initial instruction to keep black. Do not copy reference colors. The
three lower-right rows are excluded; preserve Weather, Field Effects and Side
Conditions. No commits, staging, branches, or agent PIE. Preserve unrelated
dirty work; the Git diff contains substantial work predating this request.

Reference: `C:/Users/phong/AppData/Local/Temp/codex-clipboard-0a3716d4-a2a0-40bf-b6d2-1822c6f09cd3.png`.
Original arrows: `C:/Users/phong/Downloads/Solaris/Gen 7 Icon/buff_arrow.png`
and `debuff_arrow.png`. Before-redesign asset backup:
`C:/Users/phong/AppData/Local/Temp/Solarus-BattleInfo-before-redesign-20260913/WBP_BattleInfo.uasset`.

Implemented and saved: WBP_BattleInfo header, actual type badges, seven stat
rows and 42 new WBP_BattleStatIndicator children; imported textures under
`/Game/UI/Battle/assets/StatStages/T_BuffArrow` and `T_DebuffArrow`.
The adapter supplies species identity; editable species-table/type-texture
defaults resolve presentation. The existing health panel receives current
health and level; opponent exact HP stays hidden. Stage counts switch authored
dot/buff/debuff children. The health panel's new default-true
`bShowStatusBackings` is disabled only in Battle Info. No BattleEngine changes.

Relevant source under `Game/Source/PokemonSolarus/`:

- `Public/UI/BattleInfoWidget.h` and `Private/UI/BattleInfoWidget.cpp`.
- `Public/UI/BattleHUDDisplayState.h` and `Private/UI/BattlePresentationAdapter.cpp`.
- `Public/UI/BattlePokemonHealthPanel.h` and `Private/UI/BattlePokemonHealthPanel.cpp`.
- `Private/Tests/BattleInfoRedesignTests.cpp` and
  `Private/Tests/BattleRuntimePresentationTests.cpp`.
- `PokemonSolarus.Build.cs`: editor-only rendering test dependencies.

Earlier validation: Editor Development build succeeded. Exported
`Game/Saved/Automation/Step8BattleInfoRedesign/Run2/index.json` reports seven
focused tests passed, zero failures/warnings. After the final arrow correction,
`Game/Saved/Automation/Step8BattleInfoRedesign/Run3/index.json` reports
`PokemonSolarus.UI.Battle.Info.ReferenceRedesign` passed, zero failures/warnings.
That version checked data/visibility and rendered without asserting HP-fill
pixels. The image path remains
`Game/Saved/Automation/Step8BattleInfoRedesign/ally.png` and is now overwritten
by the corrected rendered-pixel check.
Protected row properties and slots matched their pre-edit snapshot during
authoring; their own styling/data remain unchanged.

Avoid repeating resolved investigation: Run1 failed because an unarranged test
fixture used `IsVisible()`; the test now checks the visibility enum and Run2
passed. Its pre-paint shader compilation/texture streaming waits did not
restore the HP fill; the continuation adds the post-paint wait described above.

Original HP investigation evidence: ProgressBar_HP percent was correct, visibility Visible,
opacity 1, white fill tint, Mask style, LeftToRight direction. Its fill brush
uses the existing `/Game/UI/Battle/Materials/M_BattleHPGradient`; that material
was not changed. The child health panel has render scale 1.3 inside a dialog
scaled 0.8. Those authored settings are preserved.
The editor reported All Saved and no active PIE before closure for the test
build. This continuation changes this guide, the existing
`BattleInfoRedesignTests.cpp`, and `WBP_BattleInfo`. All other existing edits
are preserved. Before/after widget snapshots and an asset recovery copy are at
`C:/Users/phong/AppData/Local/Temp/Solarus-BattleInfo-final-layout-20260913/`.

### Reference comparison

The final 1920 x 1080 render was compared with the supplied reference. It keeps
the sprite left of the reused health card, type badges on its right, five left
stat rows and two right stat rows. The stat row spacing is about 77 pixels,
consistent with the reference's approximately 28 pixels at the roughly 2.8x
content scale. Card internals retain the reused design rather than copying
the reference's card styling. Labels and indicators remain separated without
overlap. The six-arrow row has 1-2 empty pixel columns between visible arrow
bounds (2-3 pixels between the endpoints), matching the requested roughly
2-pixel spacing after rasterization. Neutral positions remain white dots.

The dialog background was changed to gray by the owner's later instruction.
Navigation controls and Weather, Field Effects and Side Conditions widgets,
styling, slots and data behavior are unchanged. The reference's lower-right
content was not copied. The final asset snapshot changed exactly four widget
entries (dialog, sprite and two type badges); the other 78 entries match.

## Editable presentation

- `Canvas_PokemonHeader` owns the selected Pokemon sprite, health panel and two
  type badge images. The sprite is to the left of the health panel.
- `HealthPanel_SelectedPokemon` is an instance of the existing
  `WBP_BattlePokemonHealthPanel`, with **Show Status Backings** disabled.
  All other health-panel styling comes from that reusable widget. Ally exact HP
  is visible; opponent exact HP is hidden. Both receive current battle HP;
  the combined panel's visible fill is now checked in rendered pixels.
- `Species Definitions` and `Type Badge Textures` in Battle Info Class Defaults
  connect the selected public species identity to the authored species table
  and `/Game/UI/Battle/assets/TypeBadges` textures.
- Each stat row owns its label and six `WBP_BattleStatIndicator` instances.
  That child has a `Switch_Indicator`: white neutral dot, supplied buff image,
  supplied debuff image. Only the active switcher index changes at runtime.
- Indicator width is 58 local units. The original 64-pixel arrow images have
  48-pixel-wide visible bounds. Images have a 74-unit brush and horizontal
  render scale 74/58 to compensate for their 58-unit arranged width;
  drawing at 74 units gives a 55.5-unit base and
  a 2.5-unit gap. With the existing panel scale of 0.8, the gap is about 2 pixels
  at the 1920-wide design size. It scales with viewport DPI.
- `OnBattleInfoPresentationUpdated` is available in Graph after data binding.

The native changes are limited to the existing display adapter, selected-info
bindings, and the health panel's optional backing setting. BattleEngine,
decisions, RNG, input mappings and the protected condition rows are unchanged.

## Owner PIE check

1. Open `Game/PokemonSolarus.uproject` and FoundationMap. Start PIE yourself at
   1920 x 1080, then repeat the layout check at 1280 x 720. At the command menu,
   open Battle Info with V. Compare the sprite, health card, badges, labels,
   dots and spacing against the reference at actual size, allowing the owner's
   final 200:80 sprite choice. The gray dialog must reveal the black HP outline;
   navigation controls and three existing condition rows must retain their design.
2. After taking damage, reopen it. Ally numbers and HP-bar fraction must match
   current battle HP. Navigate to the opponent: its bar updates and exact HP
   stays hidden. Neither page displays a status backing.
3. Use Left/Right to switch pages. Sprite, name, level, types, HP and stat stages
   must all refer to the same selected Pokemon. Check both single and dual types.
4. Apply positive and negative stat changes through normal play. One image per
   stage replaces a dot; remaining positions stay white dots. At six stages all
   positions are arrows. Arrow bases should appear almost touching without
   overlapping. Returning to zero restores six dots.
5. Close using X or V. The prior command focus must return.

Fail the check if nonzero HP has no fill, the fraction disagrees with current
HP, opponent exact numbers or either backing appear, page data becomes mixed,
labels/arrows overlap, the excluded rows change, or close fails to restore focus.
Report the viewport size, selected Pokemon, observed HP/stages and pass/fail;
include an ally and opponent screenshot and a screenshot of any mismatch.
Acceptance remains with the owner; agent checks do not use PIE.
