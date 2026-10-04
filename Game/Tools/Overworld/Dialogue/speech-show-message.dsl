; Measure the full message once, before hidden suffix reveal starts.
(fn ShowMessage (Message)
  (Variables|RevealState|SetFullMessage Message)
  (Variables|RevealState|SetRevealElapsedSeconds 0.0)
  (Variables|RevealState|SetRevealedCharacters 0)
  (Variables|RevealState|SetIsRevealing (> (Utilities|String|Len Message) 0))
  (bind text (Variables|Default|GetMessageText))
  (Widget|SetText :self text :InText
    (Utilities|Text|ToText(String) (CallFunction|EscapeRichText :Value Message)))
  (Widget|ForceLayoutPrepass :self self)
  (bind desired (Widget|GetDesiredSize :self text))
  (bind padding (Class|OverlaySlot|GetPadding :self (Slot|SlotasOverlaySlot :Widget text)))
  (bind minimum (Variables|Layout|GetMinimumBodySize))
  (bind (width height) (Math|Vector2D|BreakVector2D desired))
  (bind (left top right bottom) (Utilities|Struct|BreakMargin padding))
  (bind (minWidth minHeight) (Math|Vector2D|BreakVector2D minimum))
  (bind body (Variables|Default|GetMeasuredBody))
  (Layout|SizeBox|SetWidthOverride :self body
    :InWidthOverride (Math|Float|Max(Float) minWidth (+ width (+ left right))))
  (Layout|SizeBox|SetHeightOverride :self body
    :InHeightOverride (Math|Float|Max(Float) minHeight (+ height (+ top bottom))))
  (Widget|ForceLayoutPrepass :self self)
  (UserInterface|Viewport|SetDesiredSizeinViewport :self self
    :Size (Widget|GetDesiredSize :self (Variables|Default|GetDialogueStack)))
  (CallFunction|RefreshRevealedText)
  (CallFunction|FollowSpeaker))
