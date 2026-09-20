# Ground grass depth variants

Created 2026-09-19 at the owner's request to retain both proposed treatments of
the small painted grass marks. These are variants of the existing turf sample.
The original `Alola_ground.blend`, ground textures, dirt and path samples are
unchanged. This pass uses the owner's circled image and existing motif/palette
as its form reference. It makes no new USUM or Gamma Emerald asset claim.

## Sources

| Variant | Editable source | Treatment |
| --- | --- | --- |
| Upright grass | `Ground_TurfUpright/Ground_TurfUpright.blend` | Solid stepped grass blades, 5–7.8 cm high, 5 mm thick. |
| Raised pixels | `Ground_TurfRaisedPixels/Ground_TurfRaisedPixels.blend` | Original pixel outlines extruded 3–22 mm above the surface. |

Both variants include a separate four-meter-square ground surface, packed and
external base-color PNG, FBX export, full-tile preview and close-up preview.
The base texture retains the existing broad green patches. The small painted
motifs are replaced by real geometry so the old flat marks do not remain below
the new details.

The original recipe places 380 motifs, including one exact overlap. There are
379 visible motifs after that overlap is resolved. The upright version has
1,137 separately editable blade objects; the raised version has 379 tuft objects
containing 2,615 closed pixel cells. Each tuft/pixel footprint follows the source
texture's final visible pixels, including wrapped tile-edge pixels.

## Editing

- Open a standalone source and expand its `_Assets` collection.
- `_Surface` is the ground plane. Its material owns the base image texture.
- `_GrassDetails` contains the independent blades or raised tufts. Hide this
  collection to inspect the base surface.
- Upright blades have individual origins at their roots and separate mesh
  data. Move, rotate or scale a blade directly; use Edit Mode to change its
  stepped outline. Custom `height_m` and `thickness_m` fields record creation
  dimensions; they are informational, not procedural controls.
- Raised tufts have separate origins and mesh data. Each pixel is a closed
  mesh island, editable in Edit Mode. Adjacent cells touch but are intentionally
  not welded. Select a top face to change relief height.
- `_GrassShade` materials retain the original RGB palette, converted to linear
  shader values. They are shared within a variant and separate between variants.
- Camera, world and light are preview aids. They are excluded from FBX exports.

The upright blades use the original motif positions. At tile edges their roots
are inset slightly to keep solid geometry inside the four-meter footprint.
The raised version preserves exact pixel footprints. Dense independently
editable parts are source-authoring assets; runtime batching and collision are
not configured here.

## Review and export

`Ground_GrassDepthReview.blend` is a side-by-side snapshot: upright on the left,
raised pixels on the right. It does not synchronize edits with the standalone
sources. Use the standalone sources for authoritative edits and exports.

`Ground_GrassDepthBuild.py` is the creation recipe. It requires the untouched
original source to be loaded and refuses to overwrite existing variant files.
`Ground_GrassDepthValidate.py` reopens both sources, checks mesh geometry, UVs,
scale, independent mesh data and tile bounds, refreshes FBX exports and previews,
and verifies reimported part names/counts, bounds, UVs and available materials
and textures. It does not claim palette equivalence after FBX import.

`Ground_GrassDepthValidation.json` records results. The ground planes are
intentionally open, single-face surfaces; all added detail meshes are closed
and have positive volume. Original source files are checked by SHA-256.

Both variants are ready for owner visual review. No owner acceptance, Unreal
import, map placement, collision, gameplay, PIE or Git publication is claimed.

## Third variant: scattered mix — 2026-09-19

`Ground_TurfMixed/Ground_TurfMixed.blend` combines both treatments across the
same four-meter tile. The owner selected scattered upright and raised-pixel
tufts, rather than putting both treatments in every tuft. A deterministic
shuffle (seed 919) selects 190 upright tufts and 189 raised-pixel tufts. Every
visible original motif position receives exactly one treatment.

The `_UprightBlades` collection contains 570 separately editable blades;
`_RaisedPixels` contains 189 separate raised tufts. The surface, materials,
texture, camera and light are independent copies. The two earlier variants
and the original two-variant review remain unchanged.

The mixed folder contains its standalone source, FBX, packed/external texture,
full preview, close-up, build manifest and validation results.
`Ground_TurfMixedBuild.py` creates the third version without overwriting it;
`Ground_TurfMixedValidate.py` checks only that version and verifies that the
prior variant files are unchanged. Source reopen, geometry, UVs, unit scale,
independent meshes, tile bounds, exclusive scatter coverage and FBX round-trip
checks passed for its 760 meshes. Visual acceptance remains with the owner.
