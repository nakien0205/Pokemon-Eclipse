# Battle shake camera

Authoring tools for `/Game/Blueprints/Battle/BP_BattleShakeCamera`, a
`CameraActor` Blueprint whose view shakes while it is the player's view
target. A move presenter shot uses it in place of a plain camera actor; the
shake clock starts at the cut to that camera and stops (restoring the authored
rotation) when the view leaves it. Runtime behavior is Blueprint Graph; the
Python and DSL files here are editor authoring tools only.

## Owner editing

Select a placed camera, then Details > **Camera Shake**:

| Value | Meaning |
| --- | --- |
| `ShakeDelaySeconds` | Seconds after the cut before the shake starts |
| `RampUpSeconds` | Seconds to rise from `StartStrength` to full strength |
| `PeakHoldSeconds` | Seconds at full strength |
| `FadeOutSeconds` | Seconds to fade to still |
| `StartStrength` | Strength (0-1) at the start of the ramp |
| `PeakShakeDegrees` | Pitch/yaw swing at full strength |
| `PeakRollDegrees` | Roll tilt at full strength |
| `ShakeFrequency` | Noise speed; higher is faster and buzzier |

The shake only plays in PIE (it follows the view target); the placed
camera's framing in the editor is its rest position.

## Files

| File | Responsibility |
| --- | --- |
| `create_shake_camera_blueprint.py` | Asset, variables, function signatures, class defaults |
| `write_shake_camera_graphs.py` | Writes the four graphs from the DSL files |
| `shake-camera-strength.dsl` | `GetShakeStrength`: delay, ramp, hold, fade envelope |
| `shake-camera-apply.dsl` | `ApplyShake`: Perlin-noise rotation scaled by strength |
| `shake-camera-stop.dsl` | `StopShake`: back to the authored rotation |
| `shake-camera-events.dsl` | `EventGraph`: start and stop with the view target |
| `validate_shake_camera.py` | Non-PIE check: variables, envelope values, camera turn and restore |

Run each with the editor closed, as separate sessions, in this order:

```text
UnrealEditor-Cmd.exe Game/PokemonSolarus.uproject -run=pythonscript -script=<file>
```

1. `create_shake_camera_blueprint.py`
2. `write_shake_camera_graphs.py` (a new session: the headless editor sees
   new variables only after the saved asset is loaded again)
3. `validate_shake_camera.py`

Rerunning step 2 replaces the four graphs; review owner Graph edits first.
