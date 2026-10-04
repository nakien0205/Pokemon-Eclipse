; Direction indices match Trainer: down/front=0, up/back=1, left=2, right=3.
(fn FacePlayer (PlayerFacingIndex)
  (switch int PlayerFacingIndex
    (:0 (Variables|Facing|SetFacingIndex 1) (CallFunction|ApplyDialoguePose))
    (:1 (Variables|Facing|SetFacingIndex 0) (CallFunction|ApplyDialoguePose))
    (:2 (Variables|Facing|SetFacingIndex 3) (CallFunction|ApplyDialoguePose))
    (:3 (Variables|Facing|SetFacingIndex 2) (CallFunction|ApplyDialoguePose))
    (:Default (Variables|Facing|SetFacingIndex 0) (CallFunction|ApplyDialoguePose))))
