(fn ReleaseConversationInput ()
  (bind controller (Variables|ConversationState|GetConversationController))
  (Utilities|IsValid controller
    (:"Is Valid"
      (if (Variables|ConversationState|GetMovementLockApplied)
        (Input|SetIgnoreMoveInput :self controller :bNewMoveInput false)
        (Variables|ConversationState|SetMovementLockApplied false))
      (Input|RemoveMappingContext :self
        (PlayerController|LocalPlayerSubsystems|GetEnhancedInputLocalPlayerSubsystem :PlayerController controller)
        :MappingContext "/Game/Input/Overworld/Dialogue/IMC_OverworldDialogue.IMC_OverworldDialogue"))
    (:"Is Not Valid")))
