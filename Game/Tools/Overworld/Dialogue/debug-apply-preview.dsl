(fn ApplyPreview ()
  (if (Variables|MenuState|GetMenuOpen)
    (Menu|ApplyPreview :self (Variables|MenuState|GetDebugMenu))))
