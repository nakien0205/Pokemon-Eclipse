# PokeAPI Sprites Asset Index

## Scope and checkout identity

This standalone sprite repository declares `https://github.com/PokeAPI/sprites.git`
and `https://github.com/PokeAPI/sprites` in `package.json`. The indexed local
copy has no `.git` directory, so no local remote, branch, commit, or Git
working-tree status can be established. Those URLs are package declarations,
not locally verified checkout metadata.

The source snapshot was indexed from the Project Owner's local asset staging
area on 2026-09-15. This project copy is a durable read-only routing reference;
it is not permission to import, commit, package, release, or redistribute the
indexed assets. See [`../external-assets.yaml`](../external-assets.yaml) for
the project's exact provenance and use-status decisions.

## Complete inventory

Every regular file and all 236 subdirectories beneath the source repository
root were recursively enumerated before its self-describing `ASSET_INDEX.md`
was added, including dotfiles. No hidden repository metadata was found. The
inventory baseline below excludes that source index to avoid a self-referential
byte total; the media totals are unaffected.

| Scope | Files | Bytes |
| --- | ---: | ---: |
| Repository baseline before the source index | 81,458 | 1,949,918,515 |
| Media assets in `sprites/` | 81,432 | 1,949,588,124 |
| Support files outside `sprites/` | 26 | 330,391 |

| Format | Files | Bytes | Role |
| --- | ---: | ---: | --- |
| PNG | 68,546 | 1,031,515,049 | Raster sprites, icons, artwork, badges, type marks |
| GIF | 11,740 | 875,343,649 | Animated battle sprites |
| SVG | 1,146 | 42,729,426 | Dream World vector sprites |

The format totals reconcile exactly to the asset total. No generated reports
or manifests are present. `.gitignore` identifies audit CSV/HTML/JSON outputs,
downloaded inputs, dependencies, and caches as generated or local-only
material.

## Repository roles

| Path | Files | Bytes | Role |
| --- | ---: | ---: | --- |
| `.github/workflows/static.yml` | 1 | 1,534 | Runs the audit and deploys the static site |
| `scripts/` | 12 | 168,153 | Asset maintenance, downloads, renaming, padding, audit, and index generation |
| `sprites/` | 81,432 | 1,949,588,124 | Canonical asset collection |
| `website/` | 7 | 126,686 | Static finder/dashboard source |
| Root documentation/configuration | 6 | 34,018 | README, contribution guide, license, package, Bower metadata |
| `.gitignore` | 1 | 652 | Ignore rules |

The workflow installs Pillow and Jinja2, runs
`python scripts/tracker/sprite_audit.py --category all --include-forms --build-index`,
then deploys `website/`. Thus the scripts and website are source; the audit
dashboard, CSV reports, and offline JSON index are generated outputs.

## Asset tree

| Path | Files | Bytes | Contents |
| --- | ---: | ---: | --- |
| `sprites/badges/` | 77 | 1,387,977 | Numbered badge images |
| `sprites/items/` | 2,035 | 2,051,498 | Item icons and presentation-specific variants |
| `sprites/pokemon/` | 78,852 | 1,944,910,161 | Default, alternate, and versioned creature sprites |
| `sprites/types/` | 468 | 1,238,488 | Versioned type marks |

### Items

`items/` has 898 default-directory PNGs (245,110 bytes), plus `berries/` 64,
`dream-world/` 336, `gen3/` 5, `gen5/` 583, `gen8/` 8, `gen9/` 56, and
`underground/` 85. Names use lowercase kebab case. Double hyphens are
meaningful contextual separators, such as bag versus held artwork.

### Creature sprites

| Path | Files | Bytes | Meaning |
| --- | ---: | ---: | --- |
| Direct `pokemon/` files | 1,542 | 2,217,633 | Default front PNGs, forms, eggs, substitute |
| `back/` | 3,304 | 4,097,026 | Rear view, including applicable female/shiny variants |
| `female/` | 105 | 90,971 | Only distinct female presentations |
| `shiny/` | 1,645 | 1,964,404 | Front shiny; nested `female/` is the intersection |
| `other/` | 13,372 | 1,413,926,703 | Alternate presentation families |
| `versions/` | 58,884 | 522,613,424 | Historical generation/version families |

The default front, back, and shiny directories each have 1,343 pure numeric
filenames. Their numeric coverage is `0..1025` and `10000..10326`, excluding
`10264..10271` and `10301`; named form files add further coverage. The large
break is an identifier-space boundary, not a contiguous missing range. Female,
shiny, back, and form paths are intentionally sparse; absence means that
rendition is not supplied.

### Alternate families

| Path | Files | Bytes | Format and organization |
| --- | ---: | ---: | --- |
| `other/dream-world/` | 1,146 | 42,729,426 | SVG; female variants where supplied |
| `other/home/` | 3,260 | 408,117,253 | PNG, nominal 512x512; shiny/female combinations |
| `other/official-artwork/` | 2,666 | 353,479,162 | PNG, nominal 475x475; custom shiny folder |
| `other/showdown/` | 6,300 | 609,600,862 | GIF; dimensions, frames, and delays vary; front/back/shiny/female combinations |

### Versioned creature sprites

The base version directory is front/default. `back/`, `shiny/`, `female/`, and
nested combinations describe variant axes. `animated/` normally contains GIFs;
Generation V animated icons are PNG.

| Generation | Files | Bytes | Version families |
| --- | ---: | ---: | --- |
| I | 3,322 | 1,796,295 | `red-blue`, `red-green-japan`, `yellow` |
| II | 7,198 | 6,606,722 | `crystal`, `gold`, `silver` |
| III | 7,112 | 69,886,326 | `emerald`, `firered-leafgreen`, `ruby-sapphire`, `icons` |
| IV | 12,341 | 85,491,741 | `diamond-pearl`, `heartgold-soulsilver`, `platinum`, `icons` |
| V | 12,967 | 272,626,588 | `black-white`, `icons` |
| VI | 8,972 | 29,708,020 | `omegaruby-alphasapphire`, `x-y`, `icons` |
| VII | 3,460 | 13,878,064 | `ultra-sun-ultra-moon`, `icons` |
| VIII | 1,873 | 13,378,331 | `brilliant-diamond-shining-pearl`, `icons` |
| IX | 1,639 | 29,241,337 | `scarlet-violet`, `champions` |

Documented common raster sizes are: Generation I 40x40/48x48/56x56 with 32x32
backs and 96x96 transparent variants; Generation II 40x40 and 96x96
transparent variants; III 64x64; IV 80x80; V 96x96; VI Omega Ruby/Alpha
Sapphire 120x120; VII 128x128; VIII Brilliant Diamond/Shining Pearl 256x256;
IX Scarlet/Violet 256x256 and Champions 128x128. These are family conventions,
not universal constraints: icons, transparent sprites, forms, and animation
vary.

### Type marks

Type marks exist only for generations III-IX: III 90, IV 54, V 34, VI 36,
VII 72, VIII 108, IX 74. Version directories use lowercase kebab case; compact
`small/` and `Tera/` variants are present where supplied. The absence of
generations I-II is a collection boundary.

## Lookup rules and data patterns

1. Default front raster: `sprites/pokemon/<decimal-id>.png`; IDs are not
   zero-padded.
2. Form names add a suffix, for example `-antique`, `-east`, or `-mega-x`.
3. Choose an alternate family before a variant: HOME, official artwork, Dream
   World, and Showdown are separate sources/formats, not resolution levels.
4. Select `back/`, `shiny/`, `female/`, or their nesting only when that rendition
   exists.
5. For a historical style, use `versions/generation-*/<version>/`; coverage is
   not uniform between versions.
6. Items use lowercase kebab case; type marks use generation/version/type paths.

`scripts/forms.json` maps compact maintenance keys to API-style form names.
`scripts/forms-animated.json` is the narrower animated mapping. The contributor
guide records known source anomalies: orientation swaps, colliding shorthand
form suffixes, and form mappings that require manual verification. Repeated IDs
in default, back, shiny, female, alternate, and version trees are intentional
renderings under different axes, not evidence of redundant files.

## Generation V animated battle sprites

Default Generation V front/back animations are under:

```text
sprites/pokemon/versions/generation-v/black-white/animated/<decimal-id>.gif
sprites/pokemon/versions/generation-v/black-white/animated/back/<decimal-id>.gif
```

Use the numeric identifier supplied by the source data, then check that the
requested view exists. A filename alone does not establish species/form names;
the companion PokeAPI data repository and maintenance mappings provide those
associations.

## Provenance and license caveat

The README identifies Dream World as vector artwork, HOME as 3D-render PNG
artwork, Showdown GIFs and post-650 Black/White-style entries as
community-sourced material, and official-artwork shiny files as custom
renditions. `LICENCE.txt` states that image contents are copyrighted by The
Pokemon Company while distributing the repository under CC0 1.0 Universal.
That text expressly does not waive trademark or patent rights, provides the work
as-is without warranties, and does not clear third-party permissions.
`package.json` and `bower.json` label package metadata `ISC`. These files do not
establish a single unqualified permission for every image; preserve documented
credits and assess rights for the intended use.

## Reproducible read-only checks

Run from the source repository root in PowerShell:

```powershell
$all = Get-ChildItem -Force -Recurse -File
[pscustomobject]@{ Files=$all.Count; Bytes=($all | Measure-Object Length -Sum).Sum; Directories=(Get-ChildItem -Force -Recurse -Directory).Count }
$all | Group-Object Extension | Sort-Object Count -Descending | Select-Object Name,Count,@{N='Bytes';E={($_.Group | Measure-Object Length -Sum).Sum}}
Get-ChildItem sprites -Directory | ForEach-Object { $f=Get-ChildItem $_.FullName -Recurse -File; [pscustomobject]@{Path=$_.Name;Files=$f.Count;Bytes=($f | Measure-Object Length -Sum).Sum} }
git status --short
git remote -v
git rev-parse HEAD
```

The Git commands correctly fail in this metadata-free copy. For an individual
GIF's exact metadata without writing files:

```powershell
python -c "from PIL import Image; import sys; im=Image.open(sys.argv[1]); print({'size': im.size, 'frames': getattr(im, 'n_frames', 1), 'first_frame_ms': im.info.get('duration')})" sprites/pokemon/other/showdown/25.gif
```

## Verification limits

Complete file and directory traversal was performed. Media were counted by
extension and family geometry was cross-checked against the README. GIF
sequences are numerous and heterogeneous, so this index records their exact
aggregate count and locations rather than a false universal frame count or
delay. Read an individual GIF for exact frame metadata. No external database,
spreadsheet, or remote repository was queried; completeness is limited to this
local tree.
