# Restricted Local Assets

This is the contributor-facing map for assets intentionally excluded from the
public repository. It complements the authoritative provenance records in
[`external-assets.yaml`](external-assets.yaml).

The exclusions protect the public source repository; they do not decide whether
any particular local use is legally authorized. Contributors must not add these
assets, copies of them, or derived versions to a pull request.

## Local source-library indexes

The Project Owner's current Windows asset staging area contains four
standalone, read-only package indexes. The project also keeps a durable copy of
the PokeAPI sprites index because it is the active animated-sprite source.
These files are discovery aids, do not replace the provenance decisions in
[`external-assets.yaml`](external-assets.yaml), and do not authorize import,
source-control inclusion, packaging, release, or redistribution.

| Local index | Package contents | Use the index for |
| --- | --- | --- |
| `%USERPROFILE%\Downloads\Solaris\pokemon-assets\ASSET_INDEX.md` | `itsjavi/pokemon-assets`: static Pokemon menu icons, item and UI graphics, type SVG/PNG assets, fonts, audio, CSS/Sass sprite sheets, and metagame JSON data. It contains no animated front/back battle sprites. | Package layout, exact counts, icon/data naming, provenance, format limits, and read-only lookup commands. |
| `%USERPROFILE%\Downloads\Solaris\pokesprite\ASSET_INDEX.md` | `msikma/pokesprite`: static generation-specific Pokemon icons, item icons, miscellaneous graphics, JSON mappings, and generated catalog documentation. It contains no animated front/back battle sprites. | Gen 7/8 icon paths and variants, item/misc categories, metadata authorities, duplicate analysis, provenance, and lookup commands. |
| `%USERPROFILE%\Downloads\Solaris\pokeapi\ASSET_INDEX.md` | `PokeAPI/pokeapi`: Django/REST source, relational CSV data, OpenAPI and GraphQL metadata, plus declared `sprites` and `cries` submodules. In the indexed checkout both media submodules are uninitialized and empty. | API/data layout, sprite and cry reference rules, the pinned submodule commits, animation path conventions, package provenance, and commands for checking whether media is locally populated. |
| [`source-indexes/pokeapi-sprites.md`](source-indexes/pokeapi-sprites.md) (source: `%USERPROFILE%\Downloads\Solaris\sprites\ASSET_INDEX.md`) | `PokeAPI/sprites`: complete static, animated, versioned, variant, item, badge, and type asset collection. | Asset-tree inventory, format and variant rules, provenance limits, and Generation V default front/back lookup paths. |

Use these indexes to choose the correct local source before inspecting a large
asset tree. For actual sprite files, use the PokeAPI `sprites` repository and
its project-local index. The `pokeapi` server checkout records the paths and
pinned submodule identity but does not contain the media.

## Excluded asset map

| Local path | Source | Used by | Contributor handling |
| --- | --- | --- | --- |
| `Game/SourceAssets/Pokemon/` | [PokeAPI/sprites](https://github.com/PokeAPI/sprites), provided locally by the Project Owner | Editable source atlases for the Pokémon sprite import pipeline | Not included in a public clone. Do not copy or commit. |
| `Game/Content/Art/Pokemon/` | Derived locally from the PokeAPI sprite sources | Paper2D Pokémon presentation assets and the editable `DA_BattleFieldSprites` catalog; current field coverage is Charizard, Venusaur, Blastoise, Gyarados, and Ninetales | Not included in a public clone. Do not copy or commit. Use approved placeholders when a local workflow needs to run without them. |
| `Game/Content/UI/TypeIcons/` | `itsjavi/pokemon-assets`, type badge SVGs | Step 1 move-tile type-icon presentation | Local preview only. Do not copy or commit. |
| `Game/Content/UI/Battle/assets/move-physical-home.uasset` | `hexparrot/pokemon-assets`, `assets/img/symbols` | Move-category presentation in the move-tile flow | Local-only. Do not copy or commit. |
| `Game/Content/UI/Battle/assets/move-special-home.uasset` | `hexparrot/pokemon-assets`, `assets/img/symbols` | Move-category presentation in the move-tile flow | Local-only. Do not copy or commit. |
| `Game/Content/UI/Battle/assets/move-status-home.uasset` | `hexparrot/pokemon-assets`, `assets/img/symbols` | Move-category presentation in the move-tile flow | Local-only. Do not copy or commit. |
| `Game/Content/UI/Battle/SFX/SEQ_SE_DECIDE1.uasset` | Pokémon Black/White sound effects via The Sounds Resource | `WBP_BattleCommandUI` command-selection feedback | Local-only. Do not copy or commit. |
| `Game/Content/UI/Battle/SFX/select.uasset` | Pokémon Black/White sound effects via The Sounds Resource | `WBP_BattleCommandUI` command-selection feedback | Local-only. Do not copy or commit. |
| `Game/SourceAssets/Presentation/Battle/PokemonTransition/Audio/` | Owner-approved local derivatives of Pokémon Sun/Moon transition SFX and exact normal-form Pokémon cries | Editable local source audio for the Battle Pokémon transition presenter | Local-only. Do not copy or commit. |
| `Game/Content/Presentation/Battle/PokemonTransition/Audio/` | Imported derivatives of the approved transition audio sources | Ball throw/open, materialization/reveal accents, and five current playable Pokémon cries | Local-only. Do not copy or commit. |

## What remains in Git

Owner-supplied Battle Menu images generated with ChatGPT remain in Git as
project artwork. They are not third-party assets, but they are excluded from
the MIT software-license scope and do not carry an asserted copyright ownership
claim solely because they were AI-generated.

## Contributor rule

Do not add external artwork, audio, sprites, icons, fonts, or other assets to
the official repository without documented provenance, redistribution terms,
and Project Owner approval. Unknown rights are not approval.
