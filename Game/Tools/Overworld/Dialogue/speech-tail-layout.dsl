(fn UpdateTailLayout ()
  (bind index (Variables|Style|GetVariantIndex))
  (bind size (Utilities|Array|Get(acopy) (Variables|TailGeometry|GetTailSizes) index))
  (bind (width height) (Math|Vector2D|BreakVector2D size))
  (bind tail (Variables|Default|GetTailSize))
  (Layout|SizeBox|SetWidthOverride :self tail :InWidthOverride width)
  (Layout|SizeBox|SetHeightOverride :self tail :InHeightOverride height)
  (Widget|Transform|SetRenderTranslation :self tail
    :Translation (Utilities|Array|Get(acopy) (Variables|TailGeometry|GetTailOffsets) index))
  (Layout|VerticalBoxSlot|SetPadding :self (Slot|SlotasVerticalBoxSlot :Widget tail)
    :InPadding (Utilities|Struct|MakeMargin 0.0
      (- (Utilities|Array|Get(acopy) (Variables|TailGeometry|GetTailOverlaps) index)) 0.0 0.0))
  (Widget|ForceLayoutPrepass :self self)
  (UserInterface|Viewport|SetDesiredSizeinViewport :self self
    :Size (Widget|GetDesiredSize :self (Variables|Default|GetDialogueStack))))
