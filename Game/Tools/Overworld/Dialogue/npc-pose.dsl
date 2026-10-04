(fn ApplyDialoguePose ()
  (bind sprite (Variables|AnimationState|GetDialogueSprite))
  (bind facing (Variables|Facing|GetFacingIndex))
  (Utilities|IsValid sprite
    (:"Is Valid"
      (if (Utilities|Array|IsValidIndex
          :TargetArray (Variables|FacingAnimation|GetNeutralFlipbooks) :IndexToTest facing)
        (bind scale (Variables|AnimationState|GetAuthoredSpriteScale))
        (bind scaleX (Math|Float|Absolute(Float) (.x scale)))
        (Transformation|SetRelativeScale3D :self sprite
          :NewScale3D (Math|Vector|MakeVector
            (select (== facing 3) (- scaleX) scaleX) (.y scale) (.z scale)))
        (if (and (and (Variables|ConversationState|GetConversationActive)
                      (Variables|ConversationState|GetMouthMoving))
                 (Utilities|Array|IsValidIndex
                   :TargetArray (Variables|FacingAnimation|GetTalkFlipbooks) :IndexToTest facing))
          (Sprite|SetFlipbook :self sprite :NewFlipbook
            (Utilities|Array|Get(acopy) :Array (Variables|FacingAnimation|GetTalkFlipbooks)
              :"Dimension 1" facing))
          (Components|Flipbook|SetLooping :self sprite :bNewLooping true)
          (Components|Flipbook|PlayfromStart :self sprite)
          (else
            (Components|Flipbook|Stop :self sprite)
            (Sprite|SetFlipbook :self sprite :NewFlipbook
              (Utilities|Array|Get(acopy) :Array (Variables|FacingAnimation|GetNeutralFlipbooks)
                :"Dimension 1" facing))))))
    (:"Is Not Valid")))
