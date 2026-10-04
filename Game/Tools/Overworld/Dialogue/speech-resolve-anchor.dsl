(fn ResolveSpeakerAnchor ()
  (Variables|Placement|SetSpeakerAnchor "None")
  (bind speaker (Variables|Placement|GetSpeaker))
  (Utilities|IsValid speaker
    (:"Is Valid"
      (bind anchors (Actor|GetComponentsbyTag :self speaker
        :ComponentClass "/Script/Engine.SceneComponent" :Tag "TextboxAnchor"))
      (if (Utilities|Array|IsNotEmpty anchors)
        (bind anchor (Utilities|Casting|CastToSceneComponent
          :Object (Utilities|Array|Get(acopy) anchors 0))
          (:then (Variables|Placement|SetSpeakerAnchor anchor))
          (:CastFailed))))
    (:"Is Not Valid")))
