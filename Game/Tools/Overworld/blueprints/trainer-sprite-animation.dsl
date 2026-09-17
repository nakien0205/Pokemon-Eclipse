(fn UpdateTrainerAnimation ()
  (bind sprite (Variables|Character|GetSprite))
  (bind scale (Variables|Default|GetAuthoredSpriteScale))
  (Transformation|SetRelativeScale3D :self sprite :NewScale3D scale)
  (switch Utilities|FlowControl|Switch|SwitchonE_TrainerDirection
    (Variables|Default|GetFacingDirection)
    (:NewEnumerator0
      (CallFunction|ApplyTrainerFlipbook
        :Flipbook (select (Variables|Default|GetIsMoving)
          (select (Variables|Default|GetStepIsRunning)
            (Variables|Default|GetRunDownFlipbook) (Variables|Default|GetWalkDownFlipbook))
          (Variables|Default|GetIdleDownFlipbook))))
    (:NewEnumerator1
      (CallFunction|ApplyTrainerFlipbook
        :Flipbook (select (Variables|Default|GetIsMoving)
          (select (Variables|Default|GetStepIsRunning)
            (Variables|Default|GetRunUpFlipbook) (Variables|Default|GetWalkUpFlipbook))
          (Variables|Default|GetIdleUpFlipbook))))
    (:NewEnumerator2
      (CallFunction|ApplyTrainerFlipbook
        :Flipbook (select (Variables|Default|GetIsMoving)
          (select (Variables|Default|GetStepIsRunning)
            (Variables|Default|GetRunSideFlipbook) (Variables|Default|GetWalkSideFlipbook))
          (Variables|Default|GetIdleSideFlipbook))))
    (:NewEnumerator3
      (Transformation|SetRelativeScale3D :self sprite
        :NewScale3D (Math|Vector|MakeVector (- (.x scale)) (.y scale) (.z scale)))
      (CallFunction|ApplyTrainerFlipbook
        :Flipbook (select (Variables|Default|GetIsMoving)
          (select (Variables|Default|GetStepIsRunning)
            (Variables|Default|GetRunSideFlipbook) (Variables|Default|GetWalkSideFlipbook))
          (Variables|Default|GetIdleSideFlipbook))))))
