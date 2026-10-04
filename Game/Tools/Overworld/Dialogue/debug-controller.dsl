(fn InitializeDebugController ()
  (bind owner (Utilities|Casting|CastToPawn :Object (Components|GetOwner))
    (:then
      (bind controller (Utilities|Casting|CastToPlayerController :Object (Pawn|GetController :self owner))
        (:then (Variables|MenuState|SetDebugController controller))
        (:CastFailed)))
    (:CastFailed)))
