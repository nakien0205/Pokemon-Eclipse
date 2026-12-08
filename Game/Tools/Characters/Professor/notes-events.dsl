(event EventBeginPlay
  (Variables|NotesState|SetAuthoredNotesScale
    (Class|SceneComponent|GetRelativeScale3D :self (Variables|Default|GetNotesSprite)))
  (CallFunction|StopNotes))
(event "OnFinishedPlaying(NotesSprite)" (CallFunction|StopNotes))
