(fn SelectPrevious ()
  (bind count (Utilities|Array|Length (Variables|CarouselInput|GetTextboxTextures)))
  (if (> count 0)
    (Variables|CarouselState|SetPreviewIndex
      (% (+ (- (Variables|CarouselState|GetPreviewIndex) 1) count) count))
    (CallFunction|RefreshPreviews)))
