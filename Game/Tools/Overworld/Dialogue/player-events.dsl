(event EventBeginPlay
  (bind debug (Utilities|Casting|CastToBP_TextboxDebugComponent
    :Object (Actor|GetComponentbyClass :self (Components|GetOwner)
      :ComponentClass "/Game/Blueprints/Overworld/Dialogue/BP_TextboxDebugComponent.BP_TextboxDebugComponent_C"))
    (:then
      (Variables|ConversationState|SetTextboxDebug debug)
      (CallFunction|InitializeConversationInput))
    (:CastFailed)))
(event EventTick (DeltaSeconds)
  (CallFunction|UpdateConversation :DeltaSeconds DeltaSeconds))
(event EventEndPlay (EndPlayReason)
  (CallFunction|EndConversation)
  (CallFunction|ReleaseConversationInput))
