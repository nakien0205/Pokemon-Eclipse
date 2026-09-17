# StartTown player animation

Open `/Game/Maps/Overworld/StartTown` and select **StartTownPlayer**. Its Blueprint
is `/Game/Art/trainer/idle/BP_Trainer`.

Arrow keys move by one authored block. Hold **LeftShift** while moving to run.
The agreed LeftShift key was recovered from the existing input-context autosave;
the active player input uses direct keyboard events in BP_Trainer's Event Graph.

## Editing surfaces

| Setting | Where to edit |
| --- | --- |
| Block size | Player `StepDistance`; currently 16 units |
| Walking time per block | Player `StepDuration`; currently 0.2 seconds |
| Running time per block | Player `RunStepDuration`; currently 0.1 seconds |
| Animation cycles per block | Player `AnimationCyclesPerStep`; currently 1 |
| Idle, walk, and run art | Nine player Flipbook properties, separated by Down, Up, and Side |
| Sprite size and placement | Player Sprite component transform in the editor |
| Direction and run input | BP_Trainer Event Graph arrow and LeftShift press/release events |

These references reuse the existing front, back, and side trainer flipbooks.
Right mirrors the side sprite on X only; authored Y and Z scale are preserved.
Stopping restores the idle flipbook for the last direction. Playback rate uses
the selected flipbook's duration and the authored block duration.

Each block captures its walking/running mode and duration when it starts.
Changing run input affects the next block. Direction presses during a block
are ignored without buffering. Holding a direction repeats blocks. Collision
stops a blocked step; an unobstructed step finishes at the exact block endpoint.
Movement speed here is `StepDistance / StepDuration` or
`StepDistance / RunStepDuration`; the older CharacterMovement WalkSpeed/RunSpeed
values do not control this grid movement.

## Validation on 2026-09-17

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
The four trainer graph source files are under
`Game/Tools/Overworld/blueprints/`.
