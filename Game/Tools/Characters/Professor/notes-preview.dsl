(fn ConstructionScript ()
  (bind sprite (Variables|Default|GetNotesSprite))
  (Components|Flipbook|Stop :self sprite)
  (Components|Flipbook|SetPlaybackPositioninFrames :self sprite :NewFramePosition 24 :bFireEvents false))
