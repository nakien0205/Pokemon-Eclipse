(fn ApplyVariant (Index)
  (if (Utilities|Array|IsValidIndex :TargetArray (Variables|TextboxStyles|GetTextboxTextures) :IndexToTest Index)
    (Variables|TextboxStyles|SetAppliedVariantIndex Index)
    (PlayerConversation|ApplyTextboxVariant :self (Variables|MenuState|GetPlayerConversation) :Index Index)))
