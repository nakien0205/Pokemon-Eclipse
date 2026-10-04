(fn RevealAll ()
  (Variables|RevealState|SetRevealedCharacters
    (Utilities|String|Len (Variables|RevealState|GetFullMessage)))
  (Variables|RevealState|SetIsRevealing false)
  (CallFunction|RefreshRevealedText))
