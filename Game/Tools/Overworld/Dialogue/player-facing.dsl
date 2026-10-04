(fn ReadPlayerFacing ()
  (bind trainer (Utilities|Casting|CastToBP_Trainer :Object (Components|GetOwner))
    (:then
      (switch Utilities|FlowControl|Switch|SwitchonE_TrainerDirection
        (Trainer|GetFacingDirection :self trainer)
        (:NewEnumerator0
          (Variables|SelectionState|SetPlayerFacingIndex 0)
          (Variables|SelectionState|SetFacingVector (Math|Vector|MakeVector -1.0 0.0 0.0)))
        (:NewEnumerator1
          (Variables|SelectionState|SetPlayerFacingIndex 1)
          (Variables|SelectionState|SetFacingVector (Math|Vector|MakeVector 1.0 0.0 0.0)))
        (:NewEnumerator2
          (Variables|SelectionState|SetPlayerFacingIndex 2)
          (Variables|SelectionState|SetFacingVector (Math|Vector|MakeVector 0.0 -1.0 0.0)))
        (:NewEnumerator3
          (Variables|SelectionState|SetPlayerFacingIndex 3)
          (Variables|SelectionState|SetFacingVector (Math|Vector|MakeVector 0.0 1.0 0.0)))))
    (:CastFailed)))
