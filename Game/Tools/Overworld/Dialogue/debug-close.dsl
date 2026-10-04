(fn CloseMenu ()
  (if (Variables|MenuState|GetMenuOpen)
    (Variables|MenuState|SetMenuOpen false)
    (Widget|RemovefromParent :self (Variables|MenuState|GetDebugMenu))
    (bind controller (Variables|MenuState|GetDebugController))
    (Class|PlayerController|SetShowMouseCursor :self controller
      :bShowMouseCursor (Variables|MenuState|GetPreviousMouseCursorVisible))
    (Input|SetInputModeGameOnly :PlayerController controller)
    (PlayerConversation|UpdateMovementGate :self (Variables|MenuState|GetPlayerConversation))))
