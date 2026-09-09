# Command Child Flows

> **Status**: Accepted
> **Author**: User and Codex
> **Last Updated**: 2026-09-09
> **Implements Pillar**: One Good Battle First; Readability Before Spectacle; Small Now, Reusable Later

## Overview

Command Child Flows makes the existing Bag, Pokémon, and Run commands usable
from the top-level Single Battle command menu. It proves safe entry and return
behavior for Bag and Pokémon before their later item and switching systems
exist, and it routes Run to the already-supported BattleEngine Run action in
the current wild encounter. It does not add items, party selection, switching,
or a new BattleEngine legality rule.

## Owner-Approved Presentation Contract

- Bag and Pokémon each open their own opaque, full-screen overlay. The overlay
  completely covers the battlefield and every Battle HUD element.
- The overlays are empty in this step. Their visual appearance, layout, and
  future contents remain user-owned.
- Opening either overlay does not add a battle-text message.
- The existing keyboard mapping remains final: arrows navigate, `C` confirms,
  `X` cancels, and `V` is Battle Info.

## Detailed Design

1. This step applies only while the Battle HUD is at the top-level command
   menu and awaits the local player's action request.

2. Bag and Pokémon are locally operable in this step even when their
   corresponding BattleEngine actions are unavailable. This is a presentation
   exception only: it must not add a legal Bag or Switch action, submit a
   decision, spend a turn, mutate BattleEngine state, or change typed
   unavailable reasons.

3. Confirming Bag opens the empty Bag overlay. Confirming Pokémon opens the
   empty Pokémon overlay. Opening either overlay hides the command menu and
   completely covers the battle; no underlying Battle content remains visible.

4. While either empty overlay is open:

   - `X` closes it and restores focus to the exact command that opened it.
   - Arrows, `C`, and `V` have no effect.
   - No Battle decision, event, turn, or state change occurs.

5. `C` is deliberately inert only because these Step 2 overlays have no
   selectable content. In Step 3 it selects a Bag item, and in Step 4 it
   selects a Pokémon. Those later systems retain this step's open/close
   behavior unless a later accepted design explicitly changes it.

6. Confirming available Run immediately constructs and submits the typed Run
   decision from the exact presented request. The runtime advances through the
   existing BattleEngine Run resolution path. It must not fabricate a result,
   resolve an opponent move, or bypass request identity validation.

7. The current initial battle is a Wild encounter with Run allowed. A
   successful Run ends the battle through its existing Escape result path.

8. Fight, Move Selection, Move Details, Battle Info, the Step 1 move-selector
   input contract, and BattleEngine's ownership of legality, state, RNG,
   events, replay, and outcome remain unchanged.

## Acceptance Criteria

- [x] Bag and Pokémon are focusable and confirmable at the top-level command
  menu despite having no currently legal item or switch decision.
- [x] Each command opens only its matching opaque full-screen overlay, with no
  battle-text opening message and no visible underlying battlefield or HUD.
- [x] `X` closes an empty overlay and restores the exact prior Bag or Pokémon
  command focus without changing BattleEngine state or consuming a turn.
- [x] Arrows, `C`, and `V` do nothing while an empty overlay is open.
- [x] Confirming Run in the Wild initial scenario submits the current typed Run
  decision and reaches the engine-owned Escape result without an opponent move.
- [x] Stale, unavailable, terminal, hidden-HUD, or non-top-level command input
  does not open a child overlay or submit a Run decision.

## Out of Scope

- Bag item records, item selection, targeting, consumption, and item effects;
- Pokémon party display, selection, voluntary switching, replacement, or
  switch resolution;
- Capture, WildFlee, Cry for Help, reinforcement, or encounter-policy changes;
- new BattleEngine state, legality, RNG, event, replay, or outcome contracts;
- visual design beyond the owner-approved opaque full-screen overlays; and
- Step 3 and later roadmap work.
