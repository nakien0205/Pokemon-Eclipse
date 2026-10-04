(fn ShowCurrentMessage ()
  (bind npc (Variables|ConversationState|GetActiveNPC))
  (Speech|ShowMessage :self (Variables|ConversationState|GetDialogueWidget)
    :Message (Utilities|Array|Get(acopy) (NPC|GetMessages :self npc)
      (Variables|ConversationState|GetMessageIndex)))
  (NPC|SetMouthMoving :self npc :Moving
    (Speech|GetIsRevealing :self (Variables|ConversationState|GetDialogueWidget))))
