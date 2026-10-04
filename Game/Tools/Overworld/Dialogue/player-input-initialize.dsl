(fn InitializeConversationInput ()
  (bind owner (Utilities|Casting|CastToPawn :Object (Components|GetOwner))
    (:then
      (bind controller (Utilities|Casting|CastToPlayerController :Object (Pawn|GetController :self owner))
        (:then
          (Variables|ConversationState|SetConversationController controller)
          (bind subsystem (PlayerController|LocalPlayerSubsystems|GetEnhancedInputLocalPlayerSubsystem
            :PlayerController controller))
          (Input|AddMappingContext :self subsystem
            :MappingContext "/Game/Input/Overworld/Dialogue/IMC_OverworldDialogue.IMC_OverworldDialogue"
            :Priority 0))
        (:CastFailed)))
    (:CastFailed)))
