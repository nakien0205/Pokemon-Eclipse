# UX Spec: Move Details

> **Status**: Owner-approved — 2026-09-09  
> **Scope**: Step 1 — Four-Move Battle Selection  
> **Reference**: `C:\Users\phong\Downloads\sun-moon-battle-move.jpg` (information backbone only)

---

## Purpose

Move Details presents the currently focused move's reference data without
changing the active Battle decision. It opens after the approved 1.5-second
Confirm hold and remains open until the close-hold, Cancel, Battle Info, or
stale-request behavior closes it. A Confirm release at or before `T_tap = 0.2`
seconds is a tap and submits; a release after `T_tap` but before `T_hold` is an
abandoned hold and submits nothing.

## Layout Specification

Move Details is a centered modal using Battle Info's established dimmer and
dialog treatment. It copies only the supplied reference's information
backbone, not its fixed visual styling.

| Zone | Relative placement | Contents |
| --- | --- | --- |
| Identity | Left 40% of the upper content region | Move name, `PP current/max`, then the type capsule |
| Statistics | Right 50% of the upper content region | Category icon, Power, Accuracy |
| Description | Full modal width beneath the upper region | Localized short description |

The identity rows are vertically ordered as Move Name, PP, then Type. The
statistics rows are vertically ordered as Category, Power, then Accuracy. The
description begins directly beneath the upper information region.

Dimensions, spacing, typography, colors, opacity, borders, and motion remain
editable Widget Blueprint properties. The supplied screenshot's blue surface,
and its other styling choices, are not copied.

### Component Inventory

- `Text_MoveName`
- `Text_PPLabel` and `Text_PPValue`
- `TypeCapsule` with white `Text_Type`
- `Image_CategoryIcon`
- `Text_CategoryLabel`
- `Text_PowerLabel` and `Text_PowerValue`
- `Text_AccuracyLabel` and `Text_AccuracyValue`
- `Text_Description`

The Type Capsule has eighteen editable type entries. Each entry uses its
matching existing type-badge background with white type text. Struggle displays
the Normal capsule as an owner-approved Move Details display-only exception;
this does not change its engine type, targeting, or move-tile presentation.

Numeric accuracy displays its supplied value. `AlwaysHits` displays `-`.

## Interaction and Behavior

`WBP_BattleMoveDetails` listens to the existing `OnSelectorStateChanged` event
from `WBP_BattleMoveSelector`.

- It is visible only when selector mode is `Details`.
- It populates every field from the current focused slot.
- Up and Down update the same panel from the newly focused non-blank slot.
- Selection mode, Cancel, completed close-hold, Battle Info, deactivation, and
  stale refresh hide the panel because the existing selector state leaves
  `Details`.
- Existing Cancel, Battle Info, stale-request, and input-freeze rules remain
  unchanged. The approved tap/abandoned-hold/hold timing above is authoritative.
- The panel does not submit a move or alter BattleEngine state, PP, RNG, events,
  replay, or input contracts.

## Asset and Data Mapping

| Display value | Source |
| --- | --- |
| Move name and description | Focused selector slot's validated display text |
| PP | Focused selector slot's typed PP state; Struggle uses `-` |
| Type capsule | Focused slot type via an editable eighteen-entry map; Struggle uses the Normal display-only entry |
| Category icon | `move-physical-home`, `move-special-home`, or `move-status-home` |
| Power | Focused selector slot's validated power |
| Accuracy | Focused selector slot's typed accuracy; `AlwaysHits` becomes `-` |

## Validation

- Compile `WBP_BattleMoveDetails` and the changed Battle HUD/selector assets.
- In PIE at 1920×1080 and 1280×720, verify ordinary-move and Struggle content,
  Up/Down updates, hold-open, hold-close, Cancel, Battle Info overlay/restore,
  and stale-request refresh.

## Scope Boundary

This work changes only the Move Details presentation, selector timing
code-behind, selector/tile bindings, hold-cue material, and this spec. It
excludes BattleEngine, source data, input mappings, Battle Info, and all
unrelated assets.
