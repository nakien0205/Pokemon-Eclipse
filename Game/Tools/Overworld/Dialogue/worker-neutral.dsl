(fn RestoreNeutral ()
  (if (not (NPC|GetConversationActive :self (Variables|Default|GetNPCDialogue)))
    (CallFunction|SelectFacingIdle)
    (bind sprite (Variables|Default|GetWorkerSprite))
    (Components|Flipbook|Stop :self sprite)
    (Sprite|SetFlipbook :self sprite :NewFlipbook (Variables|IdleAnimation|GetNeutralFlipbook))
    (Utilities|Time|SetTimerbyFunctionName
      :Object self :FunctionName "PlayNextIdle"
      :Time (Math|Float|Max(Float) 0.1 (Variables|IdleAnimation|GetIdlePauseSeconds)) :bLooping false)))
