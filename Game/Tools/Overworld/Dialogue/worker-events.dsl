(event EventBeginPlay
  (Variables|IdleState|SetEyeClosingsSinceYawn 0)
  (Variables|IdleState|SetConversationWasActive false)
  (NPC|InitializeDialogueSprite :self (Variables|Default|GetNPCDialogue))
  (CallFunction|RestoreNeutral))
(event "OnFinishedPlaying(WorkerSprite)" (CallFunction|RestoreNeutral))
(event EventTick (DeltaSeconds) (CallFunction|UpdateConversationIdle))
