(fn ConstructionScript ()
  (bind npc (Variables|Default|GetNPCDialogue))
  (bind facing (NPC|GetFacingIndex :self npc))
  (bind neutral (NPC|GetNeutralFlipbooks :self npc))
  (if (Utilities|Array|IsValidIndex :TargetArray neutral :IndexToTest facing)
    (bind sprite (Variables|Default|GetProfessorSprite))
    (Components|Flipbook|Stop :self sprite)
    (Sprite|SetFlipbook :self sprite :NewFlipbook
      (Utilities|Array|Get(acopy) :Array neutral :"Dimension 1" facing))))
