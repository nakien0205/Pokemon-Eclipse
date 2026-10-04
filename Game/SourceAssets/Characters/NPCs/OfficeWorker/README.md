# Office worker NPC - historical standing design drafts

The owner approved the completed first NPC sprite package on 2026-10-03.
The authoritative static sprites and accepted v2 animations are now in
`C:/Users/phong/Downloads/Solaris/characters/office_workder/`.
All future character sprite sources belong under
`C:/Users/phong/Downloads/Solaris/characters/<character>/`; see
`docs/asset-pipeline/character-sprites.md`. Files and notes below are earlier
drafts, not the current source of truth.

## Historical 64x64 draft

The owner requested preserving the fuller office-worker reference detail on
an actual 64x64 canvas for subsequent animation. The 32x32 reduction and the
1254x1254 copy do not satisfy this current requirement.

- `OfficeWorker_Front_64x64_v1.png`: actual 64x64 RGBA front standing frame.
- `OfficeWorker_Front_64x64_Preview_v1.png`: 4x nearest-neighbour review only.
- `OfficeWorker_Front_64x64_v1.prompt.txt`: exact built-in image-generation prompt.
- `OfficeWorker_Front_64x64_GenerationSource_v1.png`: generated intermediate.

The character occupies x=14..48 and y=4..59; the canvas has four empty rows
above and below. Future frames must keep the 64x64 canvas and the soles on
the same y=60 boundary. Visible palette: 30 colours; alpha is only 0 or 255.
Both the native PNG and review enlargement also exist in
`C:/Users/phong/Downloads/`.

This is one standing design frame. Directional views, animation, separate
editing layers, and Unreal import have not been created.

## Earlier drafts

2026-10-03. Original adult male NPC, black hair, office clothing, exhausted.
The owner replaced the first detailed treatment with the compact proportions
and simple colour shapes of `C:/Users/phong/Downloads/ref_emerald_front.png`.

- `OfficeWorker_Front_Concept_v2.png`: revised concept, created with the built-in image generator; 1254x1254 RGBA.
- `OfficeWorker_Front_Concept_v2.prompt.txt`: exact revised generation prompt.
- `OfficeWorker_Front_Design_v1.png`: earlier detailed design, rejected by the owner.
- `OfficeWorker_32x32_Piskel_Review_v2.png`: screenshot of the revised native-canvas draft in Piskel.

Piskel source is saved locally in the in-app browser as
`OfficeWorker_Front_32x32_Draft_v2`. The .piskel download did not return a
verified file, so there is no exported .piskel or native 32x32 PNG in this folder.
The editor tab is preserved.

To reconstruct the draft: import Concept_v2 as one spritesheet frame of
640x960 with offset 320,160; resize its content to 20x30 without smoothing;
expand the canvas to 32x32 with content resizing disabled and the centre anchor.

Status: visual draft awaiting owner feedback. The current source has one
composite art layer. Final palette and transparency cleanup, separate editing
layers, direction views, animation, and Unreal import remain unfinished.
