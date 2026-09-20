(fn UpdateMovementSpeed ()
  (Class|CharacterMovementComponent|SetMaxWalkSpeed
    :self (Variables|Character|GetCharacterMovement)
    :MaxWalkSpeed
      (Math|Float|Max(Float) 0.0
        (select (Input|EnhancedActionValues|IA_Run)
          (Variables|Default|GetRunSpeed)
          (Variables|Default|GetWalkSpeed)))))
