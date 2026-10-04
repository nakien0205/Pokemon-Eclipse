; The component's completion event returns either one-shot to neutral.
(event EventBeginPlay
  (Variables|IdleState|SetEyeClosingsSinceYawn 0)
  (CallFunction|RestoreNeutral))

(event "OnFinishedPlaying(WorkerSprite)"
  (CallFunction|RestoreNeutral))
