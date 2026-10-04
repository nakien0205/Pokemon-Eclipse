(fn AdvancePressed ()
  (Variables|AdvanceInputState|SetAdvanceHeld true)
  (Variables|AdvanceInputState|SetHeldElapsedSeconds 0.0)
  (Variables|AdvanceInputState|SetNextRepeatSeconds
    (Math|Float|Max(Float) 0.05 (Variables|AdvanceInput|GetHoldInitialDelaySeconds)))
  (CallFunction|AdvanceMessage))
