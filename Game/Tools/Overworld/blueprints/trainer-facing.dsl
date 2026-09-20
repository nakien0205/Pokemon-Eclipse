; Around a diagonal retain the previous axis, but always update its sign.
; This prevents pose chatter while preserving immediate reversals.
(fn UpdateTrainerFacing (Velocity)
  (bind absX (Math|Float|Absolute(Float) (.x Velocity)))
  (bind absY (Math|Float|Absolute(Float) (.y Velocity)))
  (bind ratio (Math|Float|Max(Float) 1.0
                (Variables|Default|GetFacingAxisHysteresis)))
  (if (> absX (* absY ratio))
    (if (> (.x Velocity) 0.0)
      (Variables|Default|SetFacingDirection "NewEnumerator1")
      (else (Variables|Default|SetFacingDirection "NewEnumerator0")))
    (elif (> absY (* absX ratio))
      (if (> (.y Velocity) 0.0)
        (Variables|Default|SetFacingDirection "NewEnumerator3")
        (else (Variables|Default|SetFacingDirection "NewEnumerator2")))
      (else
        (switch Utilities|FlowControl|Switch|SwitchonE_TrainerDirection
          (Variables|Default|GetFacingDirection)
          (:NewEnumerator0
            (if (> (.x Velocity) 0.0)
              (Variables|Default|SetFacingDirection "NewEnumerator1")
              (else (Variables|Default|SetFacingDirection "NewEnumerator0"))))
          (:NewEnumerator1
            (if (> (.x Velocity) 0.0)
              (Variables|Default|SetFacingDirection "NewEnumerator1")
              (else (Variables|Default|SetFacingDirection "NewEnumerator0"))))
          (:NewEnumerator2
            (if (> (.y Velocity) 0.0)
              (Variables|Default|SetFacingDirection "NewEnumerator3")
              (else (Variables|Default|SetFacingDirection "NewEnumerator2"))))
          (:NewEnumerator3
            (if (> (.y Velocity) 0.0)
              (Variables|Default|SetFacingDirection "NewEnumerator3")
              (else (Variables|Default|SetFacingDirection "NewEnumerator2")))))))))
