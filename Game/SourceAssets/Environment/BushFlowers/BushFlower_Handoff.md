# Bush and flower source assets

Created in the live Blender 5.2.0 LTS session on 2026-09-18.
Status: source assets ready for owner visual review; not owner-accepted.

## Deliverables

Paths below are relative to `Game/SourceAssets/Environment`.
Each asset folder contains its named `.blend`, `.fbx`, and `_Preview.png`.

| Asset | Folder | Editable mesh parts |
| --- | --- | --- |
| Bush_LeafCluster | Bushes/Bush_LeafCluster | 33 leaves: 13 lower, 11 middle, 9 upper |
| Flower_OrchidRed | Flowers/Flower_OrchidRed | 5 petals, column, throat, stem, 2 leaves |
| Flower_OrchidWhite | Flowers/Flower_OrchidWhite | 5 petals, column, throat, stem, 2 leaves |
| Flower_OrchidYellow | Flowers/Flower_OrchidYellow | 5 petals, column, throat, stem, 2 leaves |
| Flower_OrchidPurple | Flowers/Flower_OrchidPurple | 5 petals, column, throat, stem, 2 leaves |

`BushFlowers/BushFlower_Review.blend` is a combined review snapshot with separate
asset scenes and a labeled gallery. Edit the individual asset files for source
work. The gallery is not externally linked and does not automatically refresh
after changes to those individual files. The original empty scene and its
existing materials were retained in the review workspace.

The corrected flower review is now `Flowers/Orchid_Review.blend`, with
`Flowers/Orchid_Preview.png` and `Flowers/Orchid_Handoff.md`. Use that review for
the current flower pass; the older combined gallery is not the latest bush
or flower handoff.

## Authored direction

- Bushes contain no flowers. Each pointed, stepped leaf is its own mesh object.
- The upper leaves use the bright palette; the lower and middle leaves use the
  dark palette. Saved-camera surface sampling measured approximately 33.23%
  bright and 66.77% dark projected foliage area, using 280 x 280 first-hit rays.
  This is a view-dependent 1:2 balance, not an invariant from every angle.
- Flowers use the owner's five-petal silhouette and separate red, white,
  yellow, and purple palettes. Each variant owns its materials independently.
- White fill is warm off-white, with a muted yellow-gray edge and center.
  The outline, column, and inner petal markings share the variant accent.
- Stepped solid meshes and discrete face colors provide the pixel-like surface.
  The corrected petal rim is two authored mesh cells wide, retaining each
  variant's original outline color. It is not a screen-space shader guaranteeing
  two display pixels at every camera distance.
- The style is an interpretation informed by the in-session Gamma Emerald
  research and the owner's drawings. It does not establish Gamma Emerald's
  original asset construction method.

Colors can be edited in the named material Base Color inputs. The material
custom property `Palette_sRGB` records the initial authored color, not a live
binding. Object transforms, geometry, materials, cameras, and lights are editable.
No external texture images or generated raster sprites are required.

## Verification

All five final source files were reopened independently in live Blender after
saving. Each contains the expected mesh parts, materials, and UV layers.
All meshes are closed, have positive signed volume and non-degenerate faces,
and use unit object scale. No missing external images were found.
The lowest geometry of each asset is at Z=0. The bush is approximately
1.082 x 1.151 x 0.731 meters; each flower is approximately
0.458 x 0.283 x 0.599 meters in its authored pose.

FBX exports retain separate mesh objects and material slots; they exclude the
preview cameras, lights, and labels. Exports have not been imported into Unreal.
Individual rendered previews, the combined render, and live viewport checks
were inspected during authoring. Final visual acceptance belongs to the owner.

No map work, gameplay changes, Unreal import, PIE, or Git publication was done.
The existing modified Step 9 guide was preserved.

## Research continuity

The required ChatGPT Web / High research was completed within this task before
asset authoring. The same follow-up researcher was resumed for the requested
Gamma Emerald study. Visual references included the owner's two drawings and
the [Gamma Emerald official project gallery](https://undreamedpanic.itch.io/gamma-emerald-demo).

## Owner review

Open the review file or `BushFlower_Preview.png` to judge the leaf arrangement,
five-petal silhouette, four color treatments, and overall pixel style. Open an
individual source to select and adjust its parts. Acceptance of this source pass
does not imply later Unreal or gameplay acceptance.
