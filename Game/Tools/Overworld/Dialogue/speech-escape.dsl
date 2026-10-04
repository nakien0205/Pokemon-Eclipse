(fn EscapeRichText (Value)
  (bind ampersand (Utilities|String|Replace Value "&" "&amp;" "CaseSensitive"))
  (bind less (Utilities|String|Replace ampersand "<" "&lt;" "CaseSensitive"))
  (return (Utilities|String|Replace less ">" "&gt;" "CaseSensitive")))
