; Keep the selected neutral pose visible in the editor without PIE.
(fn ConstructionScript ()
  (bind sprite (Variables|Default|GetWorkerSprite))
  (Components|Flipbook|Stop :self sprite)
  (Sprite|SetFlipbook :self sprite
    :NewFlipbook (Variables|IdleAnimation|GetNeutralFlipbook)))
