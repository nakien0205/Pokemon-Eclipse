# Textbox debug carousel

The StartTown textbox test menu lives in `/Game/UI/Overworld/Debug/WBP_TextboxDebugMenu`.
The local player opens or closes it with **F9**. It previews every texture in the
`TextboxTextures` array as a circular list: the current choice is large and
centered, and the previous and next choices are smaller, blurred and placed
on the sides. The initial three textures are ordered 1, 2, 3; the initial
view is 3, 1, 2. The displayed order is driven by the array length. For a
ten-entry list, Right on entry 10 returns to entry 1 and Left on entry 1
returns to entry 10.

Use the on-screen arrow buttons or keyboard Left/Right to browse. Click Apply
or press C while the menu is open to apply its central preview. F9 or Escape
closes the menu. Opening the menu pauses movement; closing it restores movement
unless an NPC conversation is still active. Buttons are not keyboard-focusable,
so the separate player input routes keep these keys available after clicks.

`PreviewIndex` is temporary menu state. Opening the menu initializes it from
the currently applied zero-based `AppliedVariantIndex`. Left and Right only
change the preview. **Apply** broadcasts `OnVariantApplied(PreviewIndex)`;
the owning conversation system then changes the actual NPC textbox and keeps
that selection for later conversations. Closing without Apply keeps the last
applied textbox. `OnCloseRequested` lets the owning input system close the
menu after F9 or Escape. The menu does not own world input or NPC state.

The three Image widgets, navigation buttons, Apply button, sizes, positions,
colors and brushes are editable in WBP Designer. The side Image brushes use
independent editable material instances of `M_TextboxPreviewBlur`; each has a
`PreviewTexture` and `BlurRadiusUV` parameter. Their Designer previews use
the real third and second texture respectively; the center Image uses the
real first texture. The menu replaces those brush resources with the
appropriate current array textures while running. No PIE is needed to see
the initial carousel composition or tune its appearance.

Source PNGs are in `C:/Users/phong/Downloads/Solaris/Textbox/`. The imported
textures are under `/Game/UI/Overworld/Dialogue/Textures/` as `T_Textbox_1`,
`T_Textbox_2` and `T_Textbox_3`. They share a 1672x941 transparent canvas.

## Focused non-PIE check

Compile and reopen `WBP_TextboxDebugMenu` in Unreal Editor. Confirm that its
Designer shows the real P3/P1/P2 image order, a visible Apply button, and
independent selectable Image and Button widgets. Check the three saved
textures and the two blur material instances. Inspect the Graph for
`RefreshPreviews`, circular Left/Right navigation, the Apply dispatcher and
the close dispatcher. This establishes saved editor structure and compile
health; it does not claim runtime input or NPC textbox behavior.

The saved Graph wiring, three real preview resources, both callback connections
and array-length wrap operations passed focused editor checks on 2026-10-03.
The rendered Designer view was inspected. Evidence is in
`production/evidence/worker-dialogue-20261003/`. The owner reported "PIE pass"
after the textbox corrections on 2026-10-03, then reported another "PIE pass"
for the subsequent NPC C-to-advance adjustment recorded in `npc-dialogue.md`.

## Owner PIE check

In StartTown, talk to the worker and note the current textbox. Press F9 and
confirm the P3/P1/P2 carousel appears with P1 large in the center. Press
Right repeatedly: P2, P3, then P1 must become centered. Press Left from P1:
P3 must become centered. Move to P2, close the menu without Apply, reopen it,
and confirm the center returns to the last applied choice. Center P2 again,
press Apply, and confirm the active NPC textbox changes to P2 while the
conversation remains valid. Close and reopen; P2 should now be centered.
Check that F9 and Escape close the menu, and that the side previews are
visibly blurred and smaller than the center. If the list is expanded for
testing, confirm navigation wraps based on the new list length (including
10 to 1 and 1 to 10 for ten entries). Report any missing image, wrong order,
failure to wrap, Apply mismatch, close failure, or textbox change without
Apply, with the observed step and relevant log error.

Codex does not start, control or inspect PIE. The owner performs this check
and reports acceptance or failure.
