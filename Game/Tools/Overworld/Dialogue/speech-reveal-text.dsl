(fn RefreshRevealedText ()
  (bind full (Variables|RevealState|GetFullMessage))
  (bind count (Variables|RevealState|GetRevealedCharacters))
  (bind visible (CallFunction|EscapeRichText
    :Value (Utilities|String|Left full count)))
  (bind hidden (CallFunction|EscapeRichText
    :Value (Utilities|String|GetSubstring full count (Utilities|String|Len full))))
  (bind openTag (Utilities|String|Append :A visible :B "<Hidden>"))
  (bind suffix (Utilities|String|Append :A hidden :B "</>"))
  (bind markup (Utilities|String|Append :A openTag :B suffix))
  (Widget|SetText :self (Variables|Default|GetMessageText)
    :InText (Utilities|Text|ToText(String) markup)))
