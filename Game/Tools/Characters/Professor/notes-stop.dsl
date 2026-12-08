(fn StopNotes ()
  (bind sprite (Variables|Default|GetNotesSprite))
  (Components|Flipbook|Stop :self sprite)
  (Development|SetHiddeninGame :self sprite :NewHidden true :bPropagateToChildren false))
