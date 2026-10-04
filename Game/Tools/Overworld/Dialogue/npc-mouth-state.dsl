(fn SetMouthMoving (Moving)
  (if (!= Moving (Variables|ConversationState|GetMouthMoving))
    (Variables|ConversationState|SetMouthMoving Moving)
    (CallFunction|ApplyDialoguePose)))
