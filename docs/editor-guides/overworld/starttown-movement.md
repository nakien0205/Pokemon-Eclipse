# StartTown movement and player animation

Open `/Game/Maps/Overworld/StartTown` and select `StartTownPlayer`. Its
Blueprint is `/Game/Art/trainer/idle/BP_Trainer`.

Arrow keys, left stick, and D-pad move continuously, including diagonals.
`LeftShift` and the gamepad right face button run. Enhanced Input owns mappings;
CharacterMovement owns translation, collision, acceleration, and braking;
Blueprint Graph owns speed selection and velocity-based flipbooks.

| Setting | Editor surface |
| --- | --- |
| Walk/run speed and animation thresholds | Player `Ground Movement` properties |
| Acceleration, braking, slopes, steps | `CharacterMovement` component |
| Idle/walk/run art and sprite transform | Player flipbook and Sprite properties |
| Key/gamepad mapping | `IMC_Player`, `IA_Move`, and `IA_Run` |

Animation follows horizontal velocity, not held keys. Diagonal movement is
normalized, blocked movement returns to idle, and right-facing art mirrors only
on X. Existing camera behavior and visual assets remain independent.

Compile changed Blueprints and run the focused non-PIE graph/asset validator.
The owner performs PIE for movement, collision, animation, and controller
acceptance.
