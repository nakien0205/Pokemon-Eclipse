(event EventBeginPlay
  (bind conversation (Utilities|Casting|CastToBP_PlayerConversationComponent
    :Object (Actor|GetComponentbyClass :self (Components|GetOwner)
      :ComponentClass "/Game/Blueprints/Overworld/Dialogue/BP_PlayerConversationComponent.BP_PlayerConversationComponent_C"))
    (:then
      (Variables|MenuState|SetPlayerConversation conversation)
      (CallFunction|InitializeDebugController))
    (:CastFailed)))
(event EventEndPlay (EndPlayReason) (CallFunction|CloseMenu))
