; Retain the accepted movement mapping and initialize the separate dialogue map.
(fn InitializeMovementInput ()
  (bind controller (Utilities|Casting|CastToPlayerController :Object (Pawn|GetController))
    (:then
      (Variables|Default|SetMovementInputController controller)
      (bind subsystem (PlayerController|LocalPlayerSubsystems|GetEnhancedInputLocalPlayerSubsystem
        :PlayerController controller))
      (Utilities|IsValid subsystem
        (:"Is Valid"
          (Input|AddMappingContext :self subsystem
            :MappingContext "/Game/Art/trainer/idle/IMC_Player.IMC_Player" :Priority 0)
          (PlayerConversation|InitializeConversationInput :self (Variables|Default|GetPlayerConversation)))
        (:"Is Not Valid")))
    (:CastFailed)))
