; Additional event wiring: IA_Move.Triggered -> ApplyGroundMovementInput.execute;
; IA_Move.ActionValue -> ApplyGroundMovementInput.Input.
; Native CharacterMovement owns translation; Tick samples animation state.
(event EventBeginPlay
  (Variables|Default|SetAuthoredSpriteScale
    (Class|SceneComponent|GetRelativeScale3D
      :self (Variables|Character|GetSprite)))
  (CallFunction|InitializeMovementInput)
  (CallFunction|UpdateMovementSpeed))

(event EventTick (DeltaSeconds)
  (CallFunction|UpdateMovementSpeed)
  (CallFunction|UpdateLocomotionState))

(event EventEndPlay (EndPlayReason)
  (CallFunction|ReleaseMovementInput))

(event EventReceiveControllerChanged (OldController NewController)
  (CallFunction|ReleaseMovementInput)
  (CallFunction|InitializeMovementInput))
