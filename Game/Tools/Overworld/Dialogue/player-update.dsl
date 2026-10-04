(fn UpdateConversation (DeltaSeconds)
  (CallFunction|UpdateMovementGate)
  (if (Variables|ConversationState|GetConversationActive)
    (bind npc (Variables|ConversationState|GetActiveNPC))
    (Utilities|IsValid npc
      (:"Is Valid"
        (NPC|SetMouthMoving :self npc :Moving
          (Speech|GetIsRevealing :self (Variables|ConversationState|GetDialogueWidget)))
        (if (and (Variables|AdvanceInputState|GetAdvanceHeld)
            (not (Debug|GetMenuOpen :self (Variables|ConversationState|GetTextboxDebug))))
          (Variables|AdvanceInputState|SetHeldElapsedSeconds
            (+ (Variables|AdvanceInputState|GetHeldElapsedSeconds) DeltaSeconds))
          (if (>= (Variables|AdvanceInputState|GetHeldElapsedSeconds)
                   (Variables|AdvanceInputState|GetNextRepeatSeconds))
            (Variables|AdvanceInputState|SetNextRepeatSeconds
              (+ (Variables|AdvanceInputState|GetHeldElapsedSeconds)
                (Math|Float|Max(Float) 0.05 (Variables|AdvanceInput|GetHoldRepeatSeconds))))
            (CallFunction|AdvanceMessage))))
      (:"Is Not Valid" (CallFunction|EndConversation)))))
