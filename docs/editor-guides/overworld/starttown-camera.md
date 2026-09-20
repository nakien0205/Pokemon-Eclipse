# StartTown camera editing

In `/Game/Maps/Overworld/StartTown`, select `StartTownCamera`. It is the
independent `BP_OverworldCamera` actor; `BP_Trainer` does not own a camera.

Edit transform and lens on the placed actor. `FollowTarget`, `FollowEnabled`,
and `FollowX/Y/Z` control following; Blueprint defaults and Graph control
reusable behavior. Following adds target position changes only and never
inherits player rotation, scale, or lens values.

Preview framing through the editor camera preview or Pilot mode. Compile
changed Blueprints and verify editor persistence. The owner performs PIE for
follow behavior and final framing acceptance.
