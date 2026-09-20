# StartTown ground movement and player animation

Open `/Game/Maps/Overworld/StartTown` and select **StartTownPlayer**. Its Blueprint
is `/Game/Art/trainer/idle/BP_Trainer`.

Arrow keys move continuously, including diagonals; hold **LeftShift** to run.
On a gamepad, use the left stick or D-pad to move and the right face button to
run. The user reported a PIE pass for keyboard movement before the gamepad
addition; the gamepad controls still need owner verification. This is a Paper
Mario-inspired ground-movement first pass, not a claim of matching Nintendo's
exact parameters.

Enhanced Input owns key mapping; CharacterMovement owns translation, floor
movement, braking and swept collision. Blueprint Graph owns input routing,
speed selection and velocity-based animation. No C++ was added.

## Editing surfaces

| Setting | Where to edit |
| --- | --- |
| Walk / run speed | Player **Ground Movement**: `WalkSpeed` 80 / `RunSpeed` 160 units per second |
| Acceleration | CharacterMovement component: `MaxAcceleration` 1600 |
| Braking | CharacterMovement: `BrakingDecelerationWalking` 2400, `GroundFriction` 8 |
| Slopes and steps | CharacterMovement: existing `MaxStepHeight` 45 and `WalkableFloorAngle` about 44.765 degrees retained |
| Start / stop animation thresholds | **Ground Movement**: `AnimationStartSpeed` 2 / `AnimationStopSpeed` 1 |
| Run animation threshold | **Ground Movement**: `RunAnimationSpeed` 100; keep between walk and run speeds |
| Facing stability | **Ground Movement**: `FacingAxisHysteresis` 1.2; keep greater than 1 |
| Distance per animation cycle | **Ground Movement**: `WalkStrideDistance` / `RunStrideDistance`, both 16 |
| Idle, walk, and run art | Nine player Flipbook properties, separated by Down, Up, and Side |
| Sprite size and placement | Player Sprite component transform in the editor |
| Direction and run input | `/Game/Art/trainer/idle/IMC_Player`, Default Key Mappings; `IA_Move` and `IA_Run` |

These references reuse the existing front, back, and side trainer flipbooks.
Right mirrors the side sprite on X only; authored Y and Z scale are preserved.
Stopping restores the idle flipbook for the last direction. Animation state and
playback rate use actual horizontal velocity, not held keys: a fully blocked
player should stop walking in place. Playback rate is flipbook duration times
ground speed divided by the selected stride distance. Keep stride distances
positive and the stop threshold below the start threshold.

`IA_Move` is Axis2D with Cumulative accumulation. Default arrows and the D-pad
use the existing Negate/Swizzle modifiers. The left stick sends its analog
two-axis value directly to the same action. Opposite directions cancel, and the
resulting world direction is clamped to unit length so diagonals do not receive
extra speed while partial stick tilt remains slower. Action Y maps to world X;
action X maps to world Y, preserving the existing map directions. The right
face button and LeftShift both trigger the existing `IA_Run` action. The older
`Moving` mapping-profile override is preserved, not selected by this
implementation. Its legacy WASD entries are not new supported controls.

`IA_Move.Triggered` calls `ApplyGroundMovementInput`, with `ActionValue` wired to
its `Input`. That function updates the speed cap and calls AddMovementInput.
Tick updates the speed cap and samples velocity after CharacterMovement's tick.
BeginPlay installs only this mapping context; controller changes remove the old
owner's context and install it for the new controller. EndPlay removes it.

Near a diagonal, facing retains its previous axis inside the hysteresis band,
but still updates the sign when reversing. This uses existing four-direction
art; no new diagonal art or paper-flip effect was added.

The previous effective 80/160 walking/running speeds are retained as initial
tuning. Capsule dimensions, sprite transforms, flipbook assets and independent
camera behavior are unchanged. Native walking provides wall sliding and
walkable-slope/step handling; there is no custom obstacle steering. Jump,
followers and interaction assistance remain out of scope.

## Validation on 2026-09-19

Blueprint compilation passes with warnings treated as errors. Eight non-PIE
check groups pass against the live authored assets: grid removal, Enhanced Input
wiring, axis conversion/normalization, mapping modifiers, default/placed-player
tuning, enabled CharacterMovement and preservation of sprite preview values.
The mapping check now also covers the six gamepad bindings.
The validator is `Game/Tools/Overworld/validate_ground_movement.py`, executed
through Unreal MCP's ProgrammaticToolset. It requires StartTown to be loaded
and refuses to run during PIE. These are structural checks, not gameplay tests.

The original evidence file is
`Game/Saved/Validation/StartTownGroundMovement-20260919/validation.json`.
After adding gamepad bindings, the expanded live validator also passed all
eight check groups (184 graph nodes), including the stick, D-pad and run-button
mappings. `IMC_Player` was saved and confirmed clean for that extension.
No agent PIE was run or inspected. The removed grid graph source is recoverable
from Git; original local asset backups are in
`C:/Users/phong/AppData/Local/Temp/SolarusMovement-20260919/before/`.

## Keyboard movement PIE checklist — user reports pass

Open StartTown and start PIE yourself. Keep the existing camera. Test on open
ground and available blocking geometry; slope/step checks require suitable
collision geometry and must be reported untested if the map lacks it.

1. Hold each arrow and all four adjacent-key diagonals. Expect continuous motion,
   correct map directions and no diagonal speed boost. Tap/release: expect a
   quick stop without snapping to 16-unit endpoints.
2. Reverse direction and turn repeatedly while moving. Expect prompt response
   without waiting for a step. Hold opposite arrows: expect that axis to cancel;
   release one: expect the still-held arrow to work.
3. Hold LeftShift before moving, then press/release it during movement. Expect
   immediate speed-cap changes, followed by short acceleration/braking and the
   matching walk/run animation. Release all keys: expect directional idle.
4. Walk/run straight into a wall, then diagonally along it and around a corner.
   Expect no penetration, sliding when there is tangential room, and idle when
   fully blocked. A closed corner may correctly stop the player.
5. Where geometry exists, cross a walkable slope and low step. Expect grounded
   movement without hovering or repeated snagging; steep faces/high steps should
   block. Do not count missing collision as a successful traversal test.
6. Hold a diagonal, reverse it, and stop. Expect stable existing facing art, the
   previous right-side mirroring, no sprite resizing, and no camera change.
7. While moving, change focus away and back, release the keys, then end/restart
   PIE yourself. Expect no stuck movement, doubled speed, or lost arrow input.

The user reported a PIE pass for the keyboard movement. The report does not
record each checklist item separately; this list preserves the original test
expectations and is not evidence of the later gamepad addition.

## Gamepad PIE check — user reports pass

Start PIE yourself with a gamepad connected. On open ground:

1. Move with the left stick in each direction and diagonally. Expect correct
   map directions, smooth partial-tilt speed, and no diagonal speed boost.
2. Release the stick and press each D-pad direction. Expect responsive movement
   in the matching direction; combine adjacent D-pad directions and expect no
   diagonal speed boost.
3. Hold the right face button while moving, then release it. Expect the same
   run-speed change as LeftShift; verify LeftShift and arrow movement still work.
4. Switch between keyboard and gamepad while moving, then release both. Expect
   no stuck input, lost movement, or doubled speed.

The user reported a PIE pass for the gamepad extension. The report did not
itemize each controller check; this list records the expected coverage. No
agent PIE was run.

## Historical grid validation on 2026-09-17

The record below describes the replaced grid controller, not this continuous
controller. It is retained as history and does not validate the new behavior.

Blueprint compilation passed with warnings treated as errors. Agent PIE
verified all four walking and running flipbook choices, directional idle,
right-only X mirroring, exact 16-unit endpoints, ignored mid-step turns, and
repetition/release of held movement. Walking and running frames visibly
advanced in captured PIE images. Saved defaults use 0.2/0.1 seconds per block.

For observing frames and held running, test instances used slower durations
and injected held input state. The Windows computer-use API only taps keys or
sends short chords; a physical LeftShift hold was not verified by the agent.
The direct LeftShift event's pressed/released connections and run-key query
were checked in the compiled Blueprint. This is agent validation, not an owner
PIE acceptance claim. All temporary test edit flags and values were removed.

Evidence is local under
`Game/Saved/Validation/StartTownCameraAnimation-20260917/validation.json`.
The trainer graph source files are under
`Game/Tools/Overworld/blueprints/`.
