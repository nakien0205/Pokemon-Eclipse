; Enhanced Input supplies X=right and Y=up. World X=up and Y=right.
(fn ApplyGroundMovementInput (Input)
  (CallFunction|UpdateMovementSpeed)
  (bind (horizontal vertical) (Math|Vector2D|BreakVector2D Input))
  (bind direction
    (Math|Vector|VectorClampSizeMax2D
      :A (Math|Vector|MakeVector vertical horizontal 0.0) :Max 1.0))
  (Pawn|Input|AddMovementInput :WorldDirection direction :ScaleValue 1.0))
