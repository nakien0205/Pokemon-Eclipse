(fn InitializeDialogueSprite ()
  (bind owner (Components|GetOwner))
  (bind sprite (Actor|GetComponentbyClass :self owner
    :ComponentClass "/Script/Paper2D.PaperFlipbookComponent"))
  (bind flipbook (Utilities|Casting|CastToPaperFlipbookComponent :Object sprite)
    (:then
      (Variables|AnimationState|SetDialogueSprite flipbook)
      (Variables|AnimationState|SetAuthoredSpriteScale
        (Class|SceneComponent|GetRelativeScale3D :self flipbook))
      (CallFunction|ApplyDialoguePose))
    (:CastFailed)))
