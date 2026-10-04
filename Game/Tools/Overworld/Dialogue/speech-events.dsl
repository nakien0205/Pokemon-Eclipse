(event UserInterface|EventConstruct
  (CallFunction|ResolveSpeakerAnchor)
  (UserInterface|Viewport|SetAlignmentinViewport :self self
    :Alignment (Math|Vector2D|MakeVector2D 0.5 1.0)))

(event UserInterface|EventTick (MyGeometry InDeltaTime)
  (CallFunction|FollowSpeaker)
  (if (Variables|RevealState|GetIsRevealing)
    (Variables|RevealState|SetRevealElapsedSeconds
      (+ (Variables|RevealState|GetRevealElapsedSeconds) InDeltaTime))
    (Variables|RevealState|SetRevealedCharacters
      (Math|Integer|Min(Integer)
        (Utilities|String|Len (Variables|RevealState|GetFullMessage))
        (Math|Float|Floor (* (Variables|RevealState|GetRevealElapsedSeconds)
          (Math|Float|Max(Float) 1.0 (Variables|TextReveal|GetCharactersPerSecond))))))
    (CallFunction|RefreshRevealedText)
    (if (>= (Variables|RevealState|GetRevealedCharacters)
            (Utilities|String|Len (Variables|RevealState|GetFullMessage)))
      (Variables|RevealState|SetIsRevealing false))))
