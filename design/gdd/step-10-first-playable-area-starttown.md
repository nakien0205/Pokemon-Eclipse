# Step 10: First Playable Area — StartTown

> **Status:** Planning draft
> **Mode:** PLAYABLE
> **Scope:** StartTown first playable area only
> **Implementation:** Not authorized by this document

## Purpose

Create the first player-facing overworld area using the existing StartTown map.
The area is a small, peaceful seaside village that introduces the player to the
world, the rival, the Professor, and an automatic Pokémon battle before
the player begins the wider journey.

## Player Experience

StartTown should feel like a safe beginning: a quiet island village with a
strong sense of home, simple navigation, and a scenic shoreline. Its identity
comes from a Hawaiian and Phú Quốc-inspired seaside setting, fishing culture,
festivals, and local traditions. Large-city or dense urban presentation is out
of scope.

## Required Locations

The first playable version contains exactly three houses:

- Player house
- Rival house
- Professor’s larger observatory-style house

The Professor’s house is a ground-supported structure, approximately 30% larger
than the other houses. Its telescope is built into the house and points toward
the sky. The house contains an underground laboratory.

The player and rival houses sit in the raised village. A central staircase
connects it to the lower beach level. The Professor's ground-supported
observatory-style house sits on the beach, to one side of the staircase.
Apart from the Professor's house, the first-pass beach remains wide and simple:
sand and sea, without additional detailed beach props.

## Owner Layout Reference

The owner's sketch is the planning reference for the relative placement of the
three houses, central staircase, beach, sea, and two visible but inaccessible
route openings. Read the photographed sketch with the exit labels at the top
and the sea at the bottom. Exact path geometry and dimensions remain open.

![Owner's StartTown layout sketch](reference/step-10-starttown-owner-sketch.png)

## Opening Sequence

1. The player begins inside the player house.
2. A parent encourages the player to make friends after moving to the area.
3. The player can freely explore StartTown.
4. Walking onto a wild Buizel's tail at the beach automatically triggers the
   encounter, without an Interact press.
5. The Pokémon becomes frightened and angry.
6. The Professor arrives and uses one of his own Pokémon.
7. The player watches an automatic battle: Rockruff attacks, Buizel attacks
   Rockruff once, and Rockruff attacks again. The usual battle screen, ordinary
   battle messages, and 2x2 battle UI remain visible, but player input is
   inactive and messages advance automatically. The encounter has no tutorial
   text or teaching prompts.
8. Rockruff drives Buizel away; Buizel retreats before fainting.
9. The Professor introduces himself and automatically takes the player to the
   underground laboratory.
10. The player chooses one of three starter Pokémon through the two-confirm
    selection flow, then regains movement control in the underground
    laboratory.
11. The player walks out of the laboratory and Professor's house, then meets
    the rival for the first time at the house door. This meeting is required
    before free exploration resumes.
12. The player may continue exploring StartTown. Two visible routes suggest
    future destinations, but neither can be used to leave the area in this step.

## Confirmed Story and Gameplay Choices

- The rival is at the beach because they need to see the Professor, but stays
  offscreen throughout the beach encounter. The player first sees and meets
  the rival at the Professor's house door after leaving it. The rival's
  dialogue and interaction remain to be decided.
- Walking onto a wild Buizel's tail automatically triggers the beach encounter
  without an Interact press. Buizel becomes frightened and angry.
- The Professor uses his Rockruff in the automatic battle. Buizel
  attacks Rockruff once between Rockruff's two attacks, then retreats before
  fainting. The usual battle screen, ordinary battle messages, and 2x2 battle
  UI stay visible. Player input is inactive throughout the battle, and ordinary
  battle messages advance automatically.
- The automatic battle is a story event, with no tutorial text, teaching
  prompts, or lessons on move selection, move information, damage, or Battle
  Info. The opening assumes the player already knows Pokémon battles.
- The three starter choices are Rowlet, Litten, and Popplio.
- With a starter focused, the first Confirm shows that Pokémon's description
  and the choices "I'll take this one" and "Maybe Not." "I'll take this one"
  is selected by default. Confirming that default choice a second time gives
  the player that Pokémon and makes the selection final; the player cannot
  re-choose. Cancel closes the focused Pokémon's description without choosing
  it, allowing the player to focus another starter. Selecting "Maybe Not" and
  pressing Confirm has the same result as Cancel.
- The Professor automatically takes the player from the beach encounter to the
  underground laboratory. After starter selection, the player walks out of the
  laboratory and house under their own control. Meeting the rival at the house
  door is required before free exploration resumes.
- The owner's layout sketch shows two visible route openings. One points toward
  Route 1; the other points toward an area not yet chosen. Both are inaccessible
  in Step 10 and do not change maps. Their exact blocking treatment remains
  undecided.

## Scope Boundaries

In scope:

- StartTown exploration
- Player, rival, and Professor locations
- Beach access by staircase
- The opening story sequence
- Automatic Professor battle
- Starter selection
- Returning movement control to the player after starter selection
- Required rival meeting at the Professor's house door before free exploration

Out of scope for this step:

- Leaving StartTown
- A player-controlled battle against the attacking Pokémon
- A rival starter-selection sequence
- Fishing systems or fishing-specific structures
- Festival implementation
- Additional houses
- Detailed beach props beyond the agreed simple shoreline
- Unapproved visual redesign or final art direction

## Open Decisions

- Exact rival dialogue and interaction at the Professor's house door.
- Exact path geometry and dimensions beyond the owner's layout sketch.
- Exact treatment of the two visible but inaccessible route openings.
- Final architectural appearance, materials, colors, vegetation, and other
  owner-controlled visual decisions.

## Acceptance Direction

Step 10 should eventually provide a playable StartTown opening in which the
player can begin at home, explore the village, trigger and observe the automatic
battle, choose a starter in the Professor’s underground laboratory,
and continue exploring StartTown without accessing the wider world.
