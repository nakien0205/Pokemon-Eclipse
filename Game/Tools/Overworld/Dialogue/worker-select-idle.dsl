(fn SelectFacingIdle ()
  (bind npc (Variables|Default|GetNPCDialogue))
  (bind facing (NPC|GetFacingIndex :self npc))
  (Variables|IdleAnimation|SetNeutralFlipbook
    (Utilities|Array|Get(acopy) (NPC|GetNeutralFlipbooks :self npc) facing))
  (Variables|IdleAnimation|SetSleepyCloseFlipbook
    (Utilities|Array|Get(acopy) (Variables|IdleAnimation|GetSleepyCloseByFacing) facing))
  (Variables|IdleAnimation|SetYawnFlipbook
    (Utilities|Array|Get(acopy) (Variables|IdleAnimation|GetYawnByFacing) facing)))
