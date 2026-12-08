(fn PlayNotes (Facing)
  (bind clips (Variables|WhistleNotes|GetNotesByFacing))
  (if (and (!= Facing 1) (Utilities|Array|IsValidIndex :TargetArray clips :IndexToTest Facing))
    (bind clip (Utilities|Array|Get(acopy) :Array clips :"Dimension 1" Facing))
    (Utilities|IsValid clip
      (:"Is Valid"
        (bind sprite (Variables|Default|GetNotesSprite))
        (bind scale (Variables|NotesState|GetAuthoredNotesScale))
        (bind scaleX (Math|Float|Absolute(Float) (.x scale)))
        (Transformation|SetRelativeScale3D :self sprite :NewScale3D
          (Math|Vector|MakeVector (select (== Facing 3) (- scaleX) scaleX) (.y scale) (.z scale)))
        (Sprite|SetFlipbook :self sprite :NewFlipbook clip)
        (Development|SetHiddeninGame :self sprite :NewHidden false :bPropagateToChildren false)
        (Components|Flipbook|SetLooping :self sprite :bNewLooping false)
        (Components|Flipbook|PlayfromStart :self sprite))
      (:"Is Not Valid" (CallFunction|StopNotes)))
    (else (CallFunction|StopNotes))))
