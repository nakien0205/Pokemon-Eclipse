(fn UpdateConversationIdle ()
  (bind active (NPC|GetConversationActive :self (Variables|Default|GetNPCDialogue)))
  (if (!= active (Variables|IdleState|GetConversationWasActive))
    (Variables|IdleState|SetConversationWasActive active)
    (if active
      (Utilities|Time|ClearTimerbyFunctionName :Object self :FunctionName "PlayNextIdle")
      (CallFunction|StopWhistleNotes)
      (else (CallFunction|RestoreNeutral)))))
