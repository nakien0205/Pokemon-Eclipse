(fn FollowSpeaker ()
  (bind speaker (Variables|Placement|GetSpeaker))
  (Utilities|IsValid speaker
    (:"Is Valid"
      (bind location (CallFunction|GetSpeakerLocation))
      (bind (position projected) (Viewport|ProjectWorldLocationtoWidgetPosition
        :PlayerController (Widget|GetOwningPlayer) :WorldLocation location
        :bPlayerViewportRelative true))
      (if projected
        (UserInterface|Viewport|SetPositioninViewport :self self
          :Position (- (+ position (Variables|Placement|GetSpeakerScreenOffset))
            (Utilities|Array|Get(acopy) (Variables|TailGeometry|GetTailTipOffsets) (Variables|Style|GetVariantIndex)))
          :bRemoveDPIScale false)))
    (:"Is Not Valid")))
