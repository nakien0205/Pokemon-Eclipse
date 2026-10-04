; Balance only this component's own IgnoreMoveInput counter increment.
(fn UpdateMovementGate ()
  (bind locked (or (Variables|ConversationState|GetConversationActive)
    (Debug|GetMenuOpen :self (Variables|ConversationState|GetTextboxDebug))))
  (if (!= locked (Variables|ConversationState|GetMovementLockApplied))
    (bind controller (Variables|ConversationState|GetConversationController))
    (Utilities|IsValid controller
      (:"Is Valid"
        (Input|SetIgnoreMoveInput :self controller :bNewMoveInput locked)
        (Variables|ConversationState|SetMovementLockApplied locked)
        (if locked
          (bind movement (Utilities|Casting|CastToCharacterMovementComponent
            :Object (Actor|GetComponentbyClass :self (Components|GetOwner)
              :ComponentClass "/Script/Engine.CharacterMovementComponent"))
            (:then (Components|Movement|StopMovementImmediately :self movement))
            (:CastFailed))))
      (:"Is Not Valid"))))
