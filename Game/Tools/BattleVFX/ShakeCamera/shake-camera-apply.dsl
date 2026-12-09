; Turns the camera component away from its authored rotation by Perlin noise
; scaled by the shake strength. Pitch and yaw move the frame; roll tilts it.
(fn ApplyShake (LocalSeconds)
  (bind strength (CallFunction|GetShakeStrength :LocalSeconds LocalSeconds))
  (bind phase (* LocalSeconds (Variables|CameraShake|GetShakeFrequency)))
  (bind angle (* strength (Variables|CameraShake|GetPeakShakeDegrees)))
  (bind roll (* strength (Variables|CameraShake|GetPeakRollDegrees)))
  (bind authored (Variables|CameraShakeState|GetAuthoredCameraRotation))
  (Transformation|SetRelativeRotation :self (Variables|CameraActor|GetCameraComponent)
    :NewRotation (Math|Rotator|MakeRotator
      :Roll (+ (.roll authored) (* roll (Math|Random|PerlinNoise1D (+ phase 31.7))))
      :Pitch (+ (.pitch authored) (* angle (Math|Random|PerlinNoise1D phase)))
      :Yaw (+ (.yaw authored) (* angle (Math|Random|PerlinNoise1D (+ phase 17.3)))))))
