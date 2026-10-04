(fn EndConversation ()
  (Variables|ConversationState|SetConversationActive false)
  (Variables|AdvanceInputState|SetAdvanceHeld false)
  (bind npc (Variables|ConversationState|GetActiveNPC))
  (Utilities|IsValid npc
    (:"Is Valid"
      (NPC|SetConversationActive :self npc :Active false)
      (CallFunction|FinishConversation))
    (:"Is Not Valid" (CallFunction|FinishConversation))))
