; Only BeginPlay and Tick are replaced. Arrow and LeftShift press/release
; event chains remain connected. All five keys use one direct input route.
(event EventBeginPlay
  (Variables|Default|SetAuthoredSpriteScale
    (Class|SceneComponent|GetRelativeScale3D
      :self (Variables|Character|GetSprite))))

(event EventTick (DeltaSeconds)
  (if (Variables|Default|GetIsMoving)
    (bind oldLocation (Transformation|GetActorLocation))
    (bind nextLocation
      (Math|Interpolation|VInterptoConstant
        :Current oldLocation :Target (Variables|Default|GetStepTarget)
        :DeltaTime DeltaSeconds
        :InterpSpeed (/ (Variables|Default|GetStepDistance)
                       (Variables|Default|GetActiveStepDuration))))
    (bind (sweepHit moved)
      (Transformation|SetActorLocation :NewLocation nextLocation :bSweep true))
    (bind blockingHit (Collision|BreakHitResult :Hit sweepHit))
    (bind actualLocation (Transformation|GetActorLocation))
    (if blockingHit
      (Variables|Default|SetIsMoving false)
      (elif (< (Math|Vector|VectorLength
                 (- actualLocation (Variables|Default|GetStepTarget))) 0.1)
        ; Finish at the exact block endpoint, including slow authored steps.
        (Transformation|SetActorLocation
          :NewLocation (Variables|Default|GetStepTarget) :bSweep true)
        (Variables|Default|SetIsMoving false)))
    (else
      (if (Variables|Default|GetUpHeld)
        (CallFunction|TryStartStep :Direction "1,0,0")
        (elif (Variables|Default|GetDownHeld)
          (CallFunction|TryStartStep :Direction "-1,0,0")
          (elif (Variables|Default|GetLeftHeld)
            (CallFunction|TryStartStep :Direction "0,-1,0")
            (elif (Variables|Default|GetRightHeld)
              (CallFunction|TryStartStep :Direction "0,1,0")))))))
  (CallFunction|UpdateTrainerAnimation))
