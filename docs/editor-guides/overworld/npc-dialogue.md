# Overworld NPC dialogue

## Owner decisions — 2026-10-03

These interaction rules apply to all interactable NPCs, not just the worker:

- Press **C** while facing an NPC in interaction range to initiate talking.
- At conversation start, the NPC faces opposite the player's facing direction
  so they face one another: player right -> NPC left; player left -> NPC right;
  player up -> NPC down; player down -> NPC up.
- During text reveal, **C** shows all text in the current message without
  advancing. Once that message is fully visible, another C advances to the
  next message. C on a fully visible final message finishes the conversation.
  Holding C does not repeatedly advance.
- **X** advances to the next message, skipping unfinished reveal if necessary.
  Holding X repeatedly advances through messages.
- Player movement pauses during conversation. X on the final message, or C
  after that final message is fully visible, closes the box and restores movement.
- The talking animation stops when the current message is fully revealed,
  including when C completes reveal. The box stays visible awaiting C or X.
- After the conversation ends, the NPC keeps its new direction and resumes
  idle animation facing the player.

The worker's test dialogue is split into two messages:

1. `I was up late finishing some work. Now I can barely keep my eyes open.`
2. `I thought a walk around StartTown would help, but this sunshine just makes me want to take another nap.`

The speech box follows its speaker with a tail. Complete-message layout wraps
at word boundaries using a maximum rendered width and determines the box size
before text reveal. That layout stays fixed during reveal. There is no hard
line limit; five lines is a provisional authoring guideline.

## Source variants

The three blank source assets are `1.png`, `2.png` and `3.png` under
`C:/Users/phong/Downloads/Solaris/Textbox/`. The owner authorized regenerating
variant 2 and deterministic normalization of all three visible dimensions.
Their shared canvas is 1672x941, and their visible bounds at alpha > 8 are
1499x646, positioned at (87, 162). Original assets are preserved under the
generation session's `normalization-recovery/` folder.

F9 opens the independent textbox debug menu. Its large central preview is the
current selection; its smaller left and right previews are blurred. Left and
right wrap through the whole variant list. Apply chooses the current central
preview for NPC dialogue. The existing F8 Battle debug menu remains separate.

The owner reported **"PIE pass" on 2026-10-03** after the tail and placement
corrections. The corrected assets preserve each original tail's proportions
and use an editable placement anchor. The owner then requested the additional
C-to-advance behavior above, then reported a second **"PIE pass"** for that
adjustment. The bounded integration is accepted; held-X timing remains owner tuning.

## Bounded implementation responsibilities

- `BP_NPCDialogueComponent`: each NPC's messages, facing and mouth animation.
- `BP_WorkerDialogueComponent`: the worker's authored messages and clip defaults,
  inheriting the shared NPC behavior. This avoids empty placed-component object
  arrays after actor recompilation.
- `BP_PlayerConversationComponent`: target selection, message sequencing, C/X
  behavior, held-X timing and the conversation movement lock.
- `WBP_NPCDialogue`: authored frame/text/tail, full-message measurement, frozen
  layout and text reveal. Its assets and presentation remain editor-editable.
- `BP_TextboxDebugComponent`: F9 menu lifecycle and the applied textbox variant.
  `WBP_TextboxDebugMenu` owns only carousel browsing and its Apply/Close signals.
- `BP_Worker_NPC`: retains its existing independent idle loop; conversation
  state pauses that loop and the current facing selects the appropriate idle.
- `BP_Trainer`: forwards a separate Enhanced Input mapping's dialogue/debug
  actions to the components. Existing movement and Battle input stay intact.

Authoring scripts under `Game/Tools/Overworld/Dialogue` and the separate
`Game/Tools/UI/TextboxDebug` create these specific assets through serial Unreal
MCP. No BattleEngine, Battle UI, camera, map geometry or unrelated dirty assets
are in this change. Focused validation covers Blueprint compilation, saved
defaults, graph connections, imported clip frames and visible editor previews;
the owner performs the C/X/facing/F9 checks in PIE.

## Owner editing surfaces

Edit `BP_WorkerDialogueComponent` Class Defaults for the worker's two messages
and facing animation arrays. Select `Worker_NPC` in StartTown's Outliner and its
`NPCDialogue` component to inspect those inherited settings. The four array
slots are down/front, up/back, left and right. Right uses the left source clip
with the sprite mirrored; its authored scale is preserved. Other interactable
NPC Characters use a child of the same component and supply their own
messages/clips in Class Defaults.

To move the worker's textbox, open `BP_Worker_NPC`, select **Viewport**, then
select **TextboxAnchor** in Components. Change **Transform -> Location** or
move its viewport gizmo. Lower Z brings the box down; X and Y move its target
point across the world. The initial local location is (0, 0, 100). This edits
the Blueprint default for workers using that class. For just the placed worker,
select `Worker_NPC` in StartTown's Outliner, select its `TextboxAnchor` component
in Details, and edit that component's Location. Save the Blueprint or level
after editing. End and restart a conversation in your PIE check to see changes
made outside PIE.

The box follows this anchor's world location; it does not inherit the anchor's
rotation or scale. Other NPCs can author their own Scene Component with the
**TextboxAnchor** component tag. `SpeakerWorldOffset` in `WBP_NPCDialogue`
Class Defaults is only a fallback for speakers without a tagged anchor.
`SpeakerScreenOffset` is an additional shared screen-space adjustment; its
initial Y of -12 leaves a small gap above the anchor.

In `BP_Trainer`, select `PlayerConversation` to edit interaction range, facing
threshold and held-X delay/repeat timing. Select `TextboxDebug` to edit the
ordered preview texture list and initial applied variant.

For faster held-X skipping, open **BP_Trainer -> Components -> PlayerConversation
-> Details -> Advance Input**. Set **Hold Repeat Seconds** (`HoldRepeatSeconds`)
to **0.1** for approximately one message every 0.1 seconds while held. Set
**Hold Initial Delay Seconds** (`HoldInitialDelaySeconds`) to **0.1** as well
if the first repeat should happen that quickly. The initial X press advances
immediately. Compile and save `BP_Trainer` after tuning.

`WBP_NPCDialogue` Designer owns the frame, text and tail widgets. `MessageText`
owns the rendered wrap width (initially 420), line spacing and actual slot
padding. Class Defaults owns minimum body size, reveal speed and speaker
offsets. The three `DT_TextboxText_*` tables own typography and visible/hidden
text styles; keep their Default and Hidden font metrics identical so reveal
preserves layout. The `FrameBrushes`, `TailBrushes` and `TextStyleTables` arrays
own the variant resources. The editable `TailSizes`, `TailOffsets`,
`TailTipOffsets` and `TailOverlaps` arrays keep each full original neck/tail at
the same uniform scale as its frame border, with the actual tail tip following
the anchor. Body/tail UV material instances reference the unchanged complete
source textures. Use Desired preview size in Designer to see the speech box at
its own authored size. Its saved preview uses variant 3 and the first message.

When adding a new textbox variant, keep the ordered menu texture list and the
speech widget's frame, tail, text-table and tail-geometry arrays aligned. The
carousel wraps by the actual texture count; a new speech style also needs its
corresponding authored resources.

## Owner check for the reported textbox corrections

With PIE stopped, lower `TextboxAnchor` Z from 100 to a value you prefer and
save. Start PIE yourself, open F9, apply preview 3, close the menu, and press C
while facing the worker. The tail must keep the original warm frame's shape
and border proportions, connect cleanly to the body, and point near the edited
anchor. The box must stay the same size throughout each message's reveal.
Finish both messages with X, stop PIE yourself, move the anchor again, save,
and repeat to confirm you control placement. Also check variants 1 and 2 for
clean tail connections. A stretched tail, visible join gap, ignored anchor
position, or resizing during reveal is a failure; report the variant and a
screenshot of the result.

## Owner PIE check

Start PIE yourself in StartTown with the placed worker. Do not treat the saved
editor checks as a substitute for these steps:

1. Approach while facing the worker, press C, and confirm he faces the player.
   Repeat from all four directions. Movement must pause and the tail must
   follow the worker. C outside interaction range must not start a conversation.
2. Watch message 1 reveal. Its complete wrapped layout must be reserved from
   the start: the box must not grow, shrink or shift its line breaks as letters
   appear. The worker talks while letters appear and stops when they finish.
3. Start again and press C during reveal. Only message 1 finishes; message 2
   must not start, and the worker's mouth must stop. C again starts message 2
   with movement still paused. C during its reveal completes only message 2;
   another C closes the box and restores movement. Also let message 1 finish
   naturally and confirm one C starts message 2. Holding C must not repeat.
4. Press X during unfinished or finished message 1. Message 2 begins. Press X
   on message 2 to finish and restore movement. Hold X on a fresh conversation
   to skip both messages continuously, then release X. The worker keeps his
   direction and resumes the existing sleepy/yawn sequence.
5. Follow the F9 Apply/wrap/cancel checks in `textbox-debug-menu.md`. Test each
   of the three styles on actual dialogue; changing a style must not restart
   the message or reveal, and closing the menu must preserve the conversation
   movement lock until the conversation finishes with C or X.

Report a pass, or the exact failing step, facing direction, key sequence and
observed result. Missing/clipped text, changing box dimensions during reveal,
wrong facing, stuck mouth animation, lost movement, wrong Apply selection or
unblurred side previews are failures. Codex does not execute or inspect PIE.
