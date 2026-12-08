(fn PlayWhistleNotes ()
  (bind child (Class|ChildActorComponent|GetChildActor :self (Variables|Default|GetWhistleNotes)))
  (bind notes (Utilities|Casting|CastToBP_ProfessorWhistleNotes :Object child)
    (:then
      (Notes|PlayNotes :self notes :Facing
        (NPC|GetFacingIndex :self (Variables|Default|GetNPCDialogue))))
    (:CastFailed)))
