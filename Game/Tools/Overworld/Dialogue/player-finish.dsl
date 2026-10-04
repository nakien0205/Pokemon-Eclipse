(fn FinishConversation ()
  (bind widget (Variables|ConversationState|GetDialogueWidget))
  (Utilities|IsValid widget
    (:"Is Valid"
      (Widget|RemovefromParent :self widget)
      (CallFunction|UpdateMovementGate))
    (:"Is Not Valid" (CallFunction|UpdateMovementGate))))
