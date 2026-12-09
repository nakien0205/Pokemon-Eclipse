; The shake clock starts when this camera becomes the player's view target
; and stops, restoring the authored rotation, when the view leaves it.
(event EventBeginPlay
  (Variables|CameraShakeState|SetAuthoredCameraRotation
    (Class|SceneComponent|GetRelativeRotation :self (Variables|CameraActor|GetCameraComponent))))

(event EventTick (DeltaSeconds)
  (bind now (Utilities|Time|GetGameTimeinSeconds))
  (bind viewed (== (Pawn|GetViewTarget :self (Game|GetPlayerController 0)) self))
  (bind wasViewed (Variables|CameraShakeState|GetIsViewed))
  (if (and viewed (not wasViewed))
    (Variables|CameraShakeState|SetViewStartSeconds now)
    (Variables|CameraShakeState|SetIsViewed true)
    (CallFunction|ApplyShake :LocalSeconds 0.0)
    (elif viewed
      (CallFunction|ApplyShake :LocalSeconds (- now (Variables|CameraShakeState|GetViewStartSeconds)))
      (elif wasViewed
        (Variables|CameraShakeState|SetIsViewed false)
        (CallFunction|StopShake)))))
