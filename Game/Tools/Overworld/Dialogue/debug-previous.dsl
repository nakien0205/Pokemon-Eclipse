(fn SelectPrevious ()
  (if (Variables|MenuState|GetMenuOpen)
    (Menu|SelectPrevious :self (Variables|MenuState|GetDebugMenu))))
