# Editing the Bag in Unreal Editor

The Bag presentation is authored under `/Game/UI/Bag`.
The native Bag adapter binds current battle data; it does not create widgets.

| What to change | Where to edit |
| --- | --- |
| Selected item size, tint, brush, alignment | `WBP_BagBattleSkeleton` Designer → `Image_SelectedItemIcon` |
| Icon area and background | Its parent `Button_SelectedItemCardPlaceholder` |
| Item textures | `WBP_BagBattleSkeleton` Class Defaults → Bag → Presentation → Item Icons |
| HP bar size and position | `WBP_BagPartyCardSkeleton` → `Button_HealthBarPlaceholder` canvas slot |
| HP texture, fill color and fill style | Same WBP → `Progress_HP` |
| Level number, `L` label, and fainted label styling | Same WBP → `Text_Level`, `Text_LevelLabel`, and `Text_Fainted` |
| Item name and quantity styling | `WBP_BagItemRowSkeleton` → `Text_ItemName` and `Text_ItemQuantity` |
| Arrow texture, size and position | Same WBP → `Image_ItemSelectionArrow` |
| Description styling | `WBP_BagBattleSkeleton` → `Text_ItemDescription` |
| Focus scale, normal scale, fainted/normal opacity, rejection wording | `WBP_BagBattleSkeleton` Class Defaults → Bag → Presentation |
| Additional presentation behavior | Bag Event Graph → `Event On Bag Presentation Updated` |

The Graph event runs after each native data refresh. Its inputs identify the
selected item, whether party targeting is active, and the focused party card
index (zero-based, or -1 outside targeting). Use it for custom presentation
behavior. Battle legality, item use and authoritative HP remain in BattleEngine.

Each row owns an editable arrow. The adapter displays only the focused row's
arrow and hides all item arrows during party targeting. All seven row containers
keep their space.

Keep binding widget names intact. Change their Designer properties or use the
Graph hook; renaming a bound widget disconnects the native data adapter.
Keep the HP overlay and progress slots aligned to Fill. Parent button Color and
Opacity multiplies the child color; white preserves the child's intended color.
The default selected-item brush size is 160 × 160; selecting another item
preserves the authored brush size.

## Local card and row coordinates

`WBP_BagPartyCardSkeleton` uses a 360 × 104 local design canvas.
`WBP_BagItemRowSkeleton` uses a 458 × 116 local design canvas.
Both use `Scale_DesignBounds → Size_DesignBounds → Canvas` and the Designer's
`Desired` preview mode. Edit inside that canvas: one position unit is one local
pixel. The parent Bag scales the complete card/row to fit its slot.

The canvas clips overflowing children, so they cannot draw over another Bag
column. Intentional focus scaling still applies to the whole card.
`Text_Fainted` is a direct child of `Canvas_PartyCardRoot`; it may be moved
freely there and does not need to live under the HP overlay. Its runtime
visibility still follows whether that Pokemon is fainted.
`Text_Level` and `Text_LevelLabel` are also separate direct children of that
canvas, so either can be moved, resized, or styled without affecting the other.

Use the preview's zoom to inspect the small widget. Keep the preview set to
`Desired`; `Fill Screen` makes a small reusable widget look like a whole
screen and hides its intended editing scale. If changing the design size
itself, edit `Size_DesignBounds`.

## Owner PIE check

1. In FoundationMap, open Bag and navigate Full Heal, Hyper Potion and Revive
   with the arrow keys. Confirm that the selected image is clearly visible,
   correctly colored and keeps its size; exactly one row arrow should show.
2. Press C to enter party targeting. The item arrow should hide. Check that
   living Pokemon have full-width HP regions with fill matching current HP,
   and fainted Pokemon show the fainted label.
3. Navigate party cards and press X to return. Selection scaling and item focus
   should recover normally. Use a valid healing/revival item and check the
   updated HP when reopening Bag.
4. Stop PIE. Change the icon brush size/tint, HP fill tint, or focus scale in
   the locations above; compile/save and repeat the check. Those edits must
   survive item navigation and data refresh.
5. In the card's Desired preview, move the sprite and `Text_Fainted` down by
   one position unit, compile/save, and compare them in Bag. Each should move
   by only one scaled local pixel. Check a fainted card for the label. The
   geometry correction does not allow either element to spill into item rows.
6. Check all six Bag cards: occupied cards show both the `L` label and numeric
   level; empty cards show neither. In `WBP_BagPartyCardSkeleton`, move
   either level text by one local pixel; the other text must remain in place.

Failure: a tiny/dark image, collapsed HP region, lost styling after refresh,
multiple visible focus arrows, wrong HP or changed target behavior. Report the
affected item/card, the edited property, and a screenshot. PIE execution and
acceptance belong to the owner.
