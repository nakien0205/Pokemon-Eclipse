(fn TryStartStep (Direction)
  ; Preserve the direct LeftShift input state and sample the physical key before
  ; requesting a step. StepIsRunning then stays fixed until this step ends.
  (bind controller (Game|GetPlayerController 0))
  (Variables|Default|SetIsRunning
    (or (Variables|Default|GetIsRunning)
        (Game|Player|IsInputKeyDown :self controller :Key "LeftShift")))
  (bind duration (select (Variables|Default|GetIsRunning)
                  (Variables|Default|GetRunStepDuration)
                  (Variables|Default|GetStepDuration)))
  (if (and (not (Variables|Default|GetIsMoving))
           (and (> (Variables|Default|GetStepDistance) 0.0)
                (> duration 0.0)))
    (if (> (.x Direction) 0.0)
      (Variables|Default|SetFacingDirection "NewEnumerator1")
      (elif (< (.x Direction) 0.0)
        (Variables|Default|SetFacingDirection "NewEnumerator0")
        (elif (< (.y Direction) 0.0)
          (Variables|Default|SetFacingDirection "NewEnumerator2")
          (else
            (Variables|Default|SetFacingDirection "NewEnumerator3")))))
    (Variables|Default|SetStepTarget
      (+ (Transformation|GetActorLocation)
        (Math|Vector|MakeVector
          (* (.x Direction) (Variables|Default|GetStepDistance))
          (* (.y Direction) (Variables|Default|GetStepDistance)) 0.0)))
    (Variables|Default|SetActiveStepDuration duration)
    (Variables|Default|SetStepIsRunning (Variables|Default|GetIsRunning))
    (Variables|Default|SetIsMoving true)
    (CallFunction|UpdateTrainerAnimation)))
