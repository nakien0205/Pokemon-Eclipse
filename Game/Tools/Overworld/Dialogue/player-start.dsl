(fn StartConversation ()
  (bind npc (Variables|ConversationState|GetCandidateNPC))
  (Variables|ConversationState|SetActiveNPC npc)
  (Variables|ConversationState|SetMessageIndex 0)
  (Variables|ConversationState|SetConversationActive true)
  (NPC|SetConversationActive :self npc :Active true)
  (NPC|FacePlayer :self npc :PlayerFacingIndex (Variables|SelectionState|GetPlayerFacingIndex))
  (bind widget (UserInterface|CreateWidget
    :Class "/Game/UI/Overworld/Dialogue/WBP_NPCDialogue.WBP_NPCDialogue_C"
    :OwningPlayer (Variables|ConversationState|GetConversationController)))
  (Variables|ConversationState|SetDialogueWidget widget)
  (Speech|SetSpeaker :self widget :Speaker (Components|GetOwner :self npc))
  (Speech|ApplyVariant :self widget :Index
    (Debug|GetAppliedVariantIndex :self (Variables|ConversationState|GetTextboxDebug)))
  (UserInterface|Viewport|AddtoViewport :self widget :ZOrder 20)
  (CallFunction|ShowCurrentMessage)
  (CallFunction|UpdateMovementGate))
