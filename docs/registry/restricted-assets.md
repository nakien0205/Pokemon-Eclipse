# Restricted Local Assets

This is the contributor-facing map for assets intentionally excluded from the
public repository. It complements the authoritative provenance records in
[`external-assets.yaml`](external-assets.yaml).

The exclusions protect the public source repository; they do not decide whether
any particular local use is legally authorized. Contributors must not add these
assets, copies of them, or derived versions to a pull request.

## Excluded asset map

| Local path | Source | Used by | Contributor handling |
| --- | --- | --- | --- |
| `Game/SourceAssets/Pokemon/` | [PokeAPI/sprites](https://github.com/PokeAPI/sprites), cloned by the Project Owner | Editable source atlases for the Pokémon sprite import pipeline | Not included in a public clone. Do not copy or commit. |
| `Game/Content/Art/Pokemon/` | Derived locally from the PokeAPI sprite sources | Paper2D Pokémon presentation assets, currently Bulbasaur, Charizard, and Venusaur | Not included in a public clone. Do not copy or commit. Use approved placeholders when a local workflow needs to run without them. |
| `Game/Content/UI/TypeIcons/` | `itsjavi/pokemon-assets`, type badge SVGs | Step 1 move-tile type-icon presentation | Local preview only. Do not copy or commit. |
| `Game/Content/UI/Battle/assets/move-physical-home.uasset` | `hexparrot/pokemon-assets`, `assets/img/symbols` | Move-category presentation in the move-tile flow | Local-only. Do not copy or commit. |
| `Game/Content/UI/Battle/assets/move-special-home.uasset` | `hexparrot/pokemon-assets`, `assets/img/symbols` | Move-category presentation in the move-tile flow | Local-only. Do not copy or commit. |
| `Game/Content/UI/Battle/assets/move-status-home.uasset` | `hexparrot/pokemon-assets`, `assets/img/symbols` | Move-category presentation in the move-tile flow | Local-only. Do not copy or commit. |
| `Game/Content/UI/Battle/SFX/SEQ_SE_DECIDE1.uasset` | Pokémon Black/White sound effects via The Sounds Resource | `WBP_BattleCommandUI` command-selection feedback | Local-only. Do not copy or commit. |
| `Game/Content/UI/Battle/SFX/select.uasset` | Pokémon Black/White sound effects via The Sounds Resource | `WBP_BattleCommandUI` command-selection feedback | Local-only. Do not copy or commit. |

## What remains in Git

Owner-supplied Battle Menu images generated with ChatGPT remain in Git as
project artwork. They are not third-party assets, but they are excluded from
the MIT software-license scope and do not carry an asserted copyright ownership
claim solely because they were AI-generated.

## Contributor rule

Do not add external artwork, audio, sprites, icons, fonts, or other assets to
the official repository without documented provenance, redistribution terms,
and Project Owner approval. Unknown rights are not approval.
