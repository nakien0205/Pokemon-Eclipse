; Shake strength from 0 to 1, LocalSeconds after this camera became the view
; target: zero during the delay, StartStrength rising to full over the ramp,
; full for the hold, then fading to zero.
(fn GetShakeStrength (LocalSeconds)
  (bind elapsed (- LocalSeconds (Variables|CameraShake|GetShakeDelaySeconds)))
  (bind rampEnd (Variables|CameraShake|GetRampUpSeconds))
  (bind holdEnd (+ rampEnd (Variables|CameraShake|GetPeakHoldSeconds)))
  (bind fadeEnd (+ holdEnd (Variables|CameraShake|GetFadeOutSeconds)))
  (if (< elapsed 0.0)
    (return 0.0)
    (elif (< elapsed rampEnd)
      (return (Math|Float|MapRangeClamped elapsed 0.0 rampEnd
        (Variables|CameraShake|GetStartStrength) 1.0))
      (elif (< elapsed holdEnd)
        (return 1.0)
        (else
          (return (Math|Float|MapRangeClamped elapsed holdEnd fadeEnd 1.0 0.0)))))))
