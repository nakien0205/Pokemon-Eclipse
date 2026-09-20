(fn ApplyTrainerFlipbook (Flipbook)
  (bind sprite (Variables|Character|GetSprite))
  (Sprite|SetFlipbook :self sprite :NewFlipbook Flipbook)
  (Components|Flipbook|Play :self sprite)
  (if (Variables|Default|GetIsMoving)
    (Components|Flipbook|SetPlayRate :self sprite
      :NewRate
        (/ (* (Components|Flipbook|GetFlipbookLength :self sprite)
              (Variables|Default|GetGroundSpeed))
           (Math|Float|Max(Float) 1.0
             (select (Variables|Default|GetIsRunning)
               (Variables|Default|GetRunStrideDistance)
               (Variables|Default|GetWalkStrideDistance)))))
    (else
      (Components|Flipbook|SetPlayRate :self sprite :NewRate 1.0))))
