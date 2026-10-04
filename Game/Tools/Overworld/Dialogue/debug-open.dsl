(fn OpenMenu ()
  (CallFunction|InitializeDebugController)
  (bind controller (Variables|MenuState|GetDebugController))
  (Utilities|IsValid controller
    (:"Is Valid"
      (if (and (not (Variables|MenuState|GetMenuOpen))
          (Utilities|Array|IsNotEmpty (Variables|TextboxStyles|GetTextboxTextures)))
        (Variables|MenuState|SetPreviousMouseCursorVisible
          (Class|PlayerController|GetShowMouseCursor :self controller))
        (bind menu (UserInterface|CreateWidget
          :Class "/Game/UI/Overworld/Debug/WBP_TextboxDebugMenu.WBP_TextboxDebugMenu_C"
          :OwningPlayer controller))
        (Variables|MenuState|SetDebugMenu menu)
        (Menu|ConfigureCarousel :self menu :Textures (Variables|TextboxStyles|GetTextboxTextures)
          :AppliedIndex (Variables|TextboxStyles|GetAppliedVariantIndex))
        (Default|BindEventtoOnVariantApplied :self menu :Delegate (Delegate|ApplyVariant :self self))
        (Default|BindEventtoOnCloseRequested :self menu :Delegate (Delegate|CloseMenu :self self))
        (UserInterface|Viewport|AddtoViewport :self menu :ZOrder 100)
        (Variables|MenuState|SetMenuOpen true)
        (Class|PlayerController|SetShowMouseCursor :self controller :bShowMouseCursor true)
        (Input|SetInputModeGameAndUI :PlayerController controller :bHideCursorDuringCapture false)
        (PlayerConversation|AdvanceReleased :self (Variables|MenuState|GetPlayerConversation))
        (PlayerConversation|UpdateMovementGate :self (Variables|MenuState|GetPlayerConversation))))
    (:"Is Not Valid")))
