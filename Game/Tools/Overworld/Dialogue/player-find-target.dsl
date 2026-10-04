(fn FindFacingNPC ()
  (Variables|ConversationState|SetCandidateNPC "None")
  (Variables|SelectionState|SetNearestTargetDistance
    (Math|Float|Max(Float) 1.0 (Variables|Interaction|GetInteractionRange)))
  (CallFunction|ReadPlayerFacing)
  (bind player (Components|GetOwner))
  (bind origin (Transformation|GetActorLocation :self player))
  (for actor (Actor|GetAllActorsOfClass :ActorClass "/Script/Engine.Pawn")
    (if (!= actor player)
      (bind npc (Utilities|Casting|CastToBP_NPCDialogueComponent
        :Object (Actor|GetComponentbyClass :self actor
          :ComponentClass "/Game/Blueprints/Overworld/Dialogue/BP_NPCDialogueComponent.BP_NPCDialogueComponent_C"))
        (:then
          (bind offset (- (Transformation|GetActorLocation :self actor) origin))
          (bind horizontal (Math|Vector|MakeVector (.x offset) (.y offset) 0.0))
          (bind distance (Math|Vector|VectorLength horizontal))
          (if (and (and (> distance 0.01) (<= distance (Variables|SelectionState|GetNearestTargetDistance)))
                   (>= (Math|Vector|DotProduct
                     (Math|Vector|Normalize2D(Vector) horizontal)
                     (Variables|SelectionState|GetFacingVector))
                     (Variables|Interaction|GetFacingDotThreshold)))
            (if (Utilities|Array|IsNotEmpty (NPC|GetMessages :self npc))
              (Variables|ConversationState|SetCandidateNPC npc)
              (Variables|SelectionState|SetNearestTargetDistance distance))))
        (:CastFailed)))))
