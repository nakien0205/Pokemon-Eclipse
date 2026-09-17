# StartTown camera editing

Open `/Game/Maps/Overworld/StartTown` and select **StartTownCamera** in the
World Outliner. It is an independent `/Game/Blueprints/Overworld/BP_OverworldCamera`
actor. `BP_Trainer` no longer contains `CameraBoom` or `FollowCamera`.

## Editing surfaces

| Setting | Where to edit |
| --- | --- |
| Position, viewing angle, distance from the player, scale | StartTownCamera actor Transform |
| Field of view, projection mode, orthographic width, aspect ratio, post process | Its native CameraComponent in Details |
| Follow target | Actor `FollowTarget`; StartTown uses StartTownPlayer |
| Fixed camera versus following camera | Actor `FollowEnabled` |
| Which position axes follow | Actor `FollowX`, `FollowY`, `FollowZ` |
| Reusable defaults and follow behavior | BP_OverworldCamera Class Defaults and Event Graph |
| Camera activation | Native `AutoActivateForPlayer`; currently Player 0 |

The placed transform defines the initial framing. Following adds only the
target's position changes to the camera's own position. It never inherits
player rotation or scale, and never writes camera rotation, scale, or lens
settings. Disabling follow leaves the camera in place. Re-enabling it starts
following subsequent movement without catching up on movement while disabled.
An absent target leaves the camera in place.

Both camera and player are separately selectable in the level viewport without
PIE. The authored trainer idle sprite remains visible there. Camera framing can
be previewed through the editor's selected-camera preview or viewport pilot.

## Validation on 2026-09-17

The user explicitly authorized agent PIE for this task. Blueprint compilation
passed with warnings treated as errors. Agent PIE verified that disabling
follow freezes the camera, disabling FollowX ignores player X movement, and
enabling it follows subsequent movement. Edited camera position, pitch, yaw,
roll, scale, and field of view persisted during following. Player rotation and
scale did not change those camera settings.

Evidence is local under
`Game/Saved/Validation/StartTownCameraAnimation-20260917/validation.json`.
The test edits were made to PIE instances and were discarded when PIE ended;
the saved camera preserves the previous view's initial framing.

The graph source is
`Game/Tools/Overworld/blueprints/overworld-camera-follow.dsl`.
