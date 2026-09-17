(fn ApplyTrainerFlipbook (Flipbook)
  (bind sprite (Variables|Character|GetSprite))
  (Sprite|SetFlipbook :self sprite :NewFlipbook Flipbook)
  (if (Variables|Default|GetIsMoving)
    (Components|Flipbook|SetPlayRate :self sprite
      :NewRate (/ (* (Components|Flipbook|GetFlipbookLength :self sprite)
                     (Variables|Default|GetAnimationCyclesPerStep))
                  (Variables|Default|GetActiveStepDuration)))
    (else
      (Components|Flipbook|SetPlayRate :self sprite :NewRate 1.0))))
