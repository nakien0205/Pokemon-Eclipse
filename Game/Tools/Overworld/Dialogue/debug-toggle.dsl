(fn ToggleMenu ()
  (if (Variables|MenuState|GetMenuOpen)
    (CallFunction|CloseMenu)
    (else (CallFunction|OpenMenu))))
