; Three eye-closing actions per yawn by default. Each action plays once.
(fn PlayNextIdle ()
  (bind sprite (Variables|Default|GetWorkerSprite))
  (if (>= (Variables|IdleState|GetEyeClosingsSinceYawn)
          (Math|Integer|Max(Integer) 1
            (Variables|IdleAnimation|GetEyeClosingsBetweenYawns)))
    (Variables|IdleState|SetEyeClosingsSinceYawn 0)
    (Sprite|SetFlipbook :self sprite
      :NewFlipbook (Variables|IdleAnimation|GetYawnFlipbook))
    (else
      (Variables|IdleState|SetEyeClosingsSinceYawn
        (+ (Variables|IdleState|GetEyeClosingsSinceYawn) 1))
      (Sprite|SetFlipbook :self sprite
        :NewFlipbook (Variables|IdleAnimation|GetSleepyCloseFlipbook))))
  (Components|Flipbook|SetLooping :self sprite :bNewLooping false)
  (Components|Flipbook|PlayfromStart :self sprite))
