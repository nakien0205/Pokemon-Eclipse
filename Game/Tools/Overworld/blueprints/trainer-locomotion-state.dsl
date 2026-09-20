; Animation reflects actual travel, including collision and braking.
(fn UpdateLocomotionState ()
  (bind velocity (Transformation|GetVelocity))
  (bind speed (Math|Vector|VectorLengthXY velocity))
  (Variables|Default|SetGroundSpeed speed)
  (Variables|Default|SetIsMoving
    (> speed
      (select (Variables|Default|GetIsMoving)
        (Variables|Default|GetAnimationStopSpeed)
        (Variables|Default|GetAnimationStartSpeed))))
  (Variables|Default|SetIsRunning
    (and (Variables|Default|GetIsMoving)
      (> speed (Variables|Default|GetRunAnimationSpeed))))
  (if (Variables|Default|GetIsMoving)
    (CallFunction|UpdateTrainerFacing :Velocity velocity))
  (CallFunction|UpdateTrainerAnimation))
