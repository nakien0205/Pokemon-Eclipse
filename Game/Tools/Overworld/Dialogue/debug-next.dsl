(fn SelectNext ()
  (if (Variables|MenuState|GetMenuOpen)
    (Menu|SelectNext :self (Variables|MenuState|GetDebugMenu))))
