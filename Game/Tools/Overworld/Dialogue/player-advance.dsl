(fn AdvanceMessage ()
  (if (and (Variables|ConversationState|GetConversationActive)
           (not (Debug|GetMenuOpen :self (Variables|ConversationState|GetTextboxDebug))))
    (bind next (+ (Variables|ConversationState|GetMessageIndex) 1))
    (if (Utilities|Array|IsValidIndex
      :TargetArray (NPC|GetMessages :self (Variables|ConversationState|GetActiveNPC)) :IndexToTest next)
      (Variables|ConversationState|SetMessageIndex next)
      (CallFunction|ShowCurrentMessage)
      (else (CallFunction|EndConversation)))))
