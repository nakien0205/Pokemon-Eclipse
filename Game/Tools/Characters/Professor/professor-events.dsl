(event EventBeginPlay
  (Variables|IdleState|SetNextIdleIndex 0)
  (Variables|IdleState|SetConversationWasActive false)
  (NPC|InitializeDialogueSprite :self (Variables|Default|GetNPCDialogue))
  (CallFunction|RestoreNeutral))
(event "OnFinishedPlaying(ProfessorSprite)" (CallFunction|RestoreNeutral))
(event EventTick (DeltaSeconds) (CallFunction|UpdateConversationIdle))
