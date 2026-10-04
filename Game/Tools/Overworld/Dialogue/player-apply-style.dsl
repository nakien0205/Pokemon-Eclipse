(fn ApplyTextboxVariant (Index)
  (if (Variables|ConversationState|GetConversationActive)
    (Speech|ApplyVariant :self (Variables|ConversationState|GetDialogueWidget) :Index Index)))
