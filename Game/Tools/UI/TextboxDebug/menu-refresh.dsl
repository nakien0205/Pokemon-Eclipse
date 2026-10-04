(fn RefreshPreviews ()
  (bind textures (Variables|CarouselInput|GetTextboxTextures))
  (bind count (Utilities|Array|Length textures))
  (if (> count 0)
    (bind index (Variables|CarouselState|GetPreviewIndex))
    (Image|SetBrushfromTexture :self (Variables|Default|GetCurrentPreview)
      :Texture (Utilities|Array|Get(acopy) textures index) :bMatchSize false)
    (bind previous (Image|GetDynamicMaterial :self (Variables|Default|GetPreviousPreview)))
    (Rendering|Material|SetTextureParameterValue :self previous
      :ParameterName "PreviewTexture"
      :Value (Utilities|Array|Get(acopy) textures (% (+ (- index 1) count) count)))
    (bind next (Image|GetDynamicMaterial :self (Variables|Default|GetNextPreview)))
    (Rendering|Material|SetTextureParameterValue :self next
      :ParameterName "PreviewTexture"
      :Value (Utilities|Array|Get(acopy) textures (% (+ index 1) count)))))
