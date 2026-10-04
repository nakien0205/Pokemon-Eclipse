(fn GetSpeakerLocation ()
  (bind anchor (Variables|Placement|GetSpeakerAnchor))
  (Utilities|IsValid anchor
    (:"Is Valid" (return (Transformation|GetWorldLocation :self anchor)))
    (:"Is Not Valid"
      (return (+ (Transformation|GetActorLocation :self (Variables|Placement|GetSpeaker))
        (Variables|Placement|GetSpeakerWorldOffset))))))
