; The placed camera's transform defines its initial framing. Only target
; position deltas are followed; rotation, scale and lens stay camera-owned.
(event EventBeginPlay
  (Utilities|IsValid (Variables|Default|GetFollowTarget)
    (:"Is Valid"
      (Variables|Default|SetPreviousTargetLocation
        (Transformation|GetActorLocation :self (Variables|Default|GetFollowTarget)))
      (Variables|Default|SetFollowInitialized true))
    (:"Is Not Valid"
      (Variables|Default|SetFollowInitialized false))))

(event EventTick (DeltaSeconds)
  (Utilities|IsValid (Variables|Default|GetFollowTarget)
    (:"Is Valid"
      (bind targetLocation
        (Transformation|GetActorLocation :self (Variables|Default|GetFollowTarget)))
      (if (and (Variables|Default|GetFollowInitialized)
               (Variables|Default|GetFollowEnabled))
        (bind delta (- targetLocation
                      (Variables|Default|GetPreviousTargetLocation)))
        (Transformation|SetActorLocation
          :NewLocation (+ (Transformation|GetActorLocation)
            (Math|Vector|MakeVector
              (select (Variables|Default|GetFollowX) (.x delta) 0.0)
              (select (Variables|Default|GetFollowY) (.y delta) 0.0)
              (select (Variables|Default|GetFollowZ) (.z delta) 0.0)))
          :bSweep false))
      (Variables|Default|SetPreviousTargetLocation targetLocation)
      (Variables|Default|SetFollowInitialized true))
    (:"Is Not Valid"
      (Variables|Default|SetFollowInitialized false))))
