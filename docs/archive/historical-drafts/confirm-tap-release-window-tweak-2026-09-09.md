# Quick Design Spec: Confirm Tap Release Window

**Type**: Tweak
**System**: Four-Move Battle Selection
**GDD Reference**: `design/gdd/four-move-battle-selection.md`
**Date**: 2026-09-09

## Change Summary

Only a quick Confirm press and release submits the focused move. Releasing an
attempted hold after the tap window but before Move Details opens cancels the
gesture without submitting.

## Motivation

Previously, every release before the 1.5-second hold threshold submitted the
move. That made abandoning a visible partial hold accidentally confirm the move.

## Design Delta

The current GDD defines every Confirm release before `T_hold` as a tap. This
spec replaces that rule with two release windows:

- `0 <= t <= T_tap`: a tap; confirm the captured move.
- `T_tap < t < T_hold`: an attempted hold; cancel and submit nothing.
- `t >= T_hold`: trigger the existing hold action exactly once.

## New Rules / Values

- `T_tap = 0.2` seconds.
- `T_hold = 1.5` seconds and remains unchanged.
- The circular hold cue may appear during either pre-hold window.
- Releasing in the attempted-hold window resets the cue to zero and preserves
  the current selector mode and focus.
- The loading cue straddles the focused tile's top-right edge and fills
  anti-clockwise. These appearance choices are user-owned.

## Affected Systems

| System | Impact | Action Required |
|---|---|---|
| Move selector input | Distinguishes taps from abandoned holds | Update code-behind and focused tests |
| Move Details cue | Resets on an abandoned hold | Update tile presentation asset |
| Four-Move Battle Selection design | Replaces the old pre-hold release rule | Update the GDD |

## Acceptance Criteria

- [x] Releasing `C` at or before `0.2` seconds confirms the captured legal move.
- [x] Releasing `C` after `0.2` seconds but before `1.5` seconds submits nothing.
- [x] Holding `C` to `1.5` seconds still opens or closes Move Details exactly once.
- [x] An abandoned hold resets the circular cue and preserves mode and focus.
- [x] The cue straddles the tile's top-right edge and fills anti-clockwise.
- [x] No regression: unavailable taps, cancellation, stale-request protection,
  and post-hold release behavior remain intact.

## GDD Update Required?

Applied. The Confirm terminology, Move Details rules, state transitions,
formula section, input summary, and acceptance criteria were updated in
`design/gdd/four-move-battle-selection.md`.
