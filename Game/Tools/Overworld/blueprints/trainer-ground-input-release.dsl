(fn ReleaseMovementInput ()
  (bind controller (Variables|Default|GetMovementInputController))
  (Utilities|IsValid controller
    (:"Is Valid"
      (bind subsystem
        (PlayerController|LocalPlayerSubsystems|GetEnhancedInputLocalPlayerSubsystem
          :PlayerController controller))
      (Utilities|IsValid subsystem
        (:"Is Valid"
          (Input|RemoveMappingContext :self subsystem
            :MappingContext "/Game/Art/trainer/idle/IMC_Player.IMC_Player"))
        (:"Is Not Valid")))
    (:"Is Not Valid")))
