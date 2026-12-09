; Puts the camera component back on its authored rotation.
(fn StopShake ()
  (Transformation|SetRelativeRotation :self (Variables|CameraActor|GetCameraComponent)
    :NewRotation (Variables|CameraShakeState|GetAuthoredCameraRotation)))
