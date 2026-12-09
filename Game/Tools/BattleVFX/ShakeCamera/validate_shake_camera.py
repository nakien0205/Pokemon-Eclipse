"""Check BP_BattleShakeCamera without PIE (Unreal editor Python).

Calls GetShakeStrength on the class defaults at fixed times and compares the
envelope with the documented defaults (no delay, 1 s ramp from 0.25, 0.6 s
hold, 1.4 s fade), checks the variables Details shows, and checks that the
event graph ties the shake to the view target. Deterministic: no random seeds
and no clock reads.

Run headless with the editor closed (after build_shake_camera_blueprint.py):
    UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script=<this file>
"""
import unreal
from editor_toolset.toolsets.blueprint import BlueprintTools

ASSET = "/Game/Blueprints/Battle/BP_BattleShakeCamera"
EDITABLE = ("ShakeDelaySeconds", "RampUpSeconds", "PeakHoldSeconds", "FadeOutSeconds",
            "StartStrength", "PeakShakeDegrees", "PeakRollDegrees", "ShakeFrequency")
# (LocalSeconds, expected strength) for the class defaults.
ENVELOPE = ((-0.1, 0.0), (0.0, 0.25), (0.5, 0.625), (1.0, 1.0), (1.3, 1.0),
            (1.6, 1.0), (2.3, 0.5), (3.0, 0.0), (5.0, 0.0))


def run():
    bp = unreal.load_asset(ASSET)
    assert bp is not None, ASSET
    assert BlueprintTools.get_parent(bp) == unreal.CameraActor.static_class()
    variables = set(BlueprintTools.list_variables(bp))
    for name in EDITABLE:
        assert name in variables, name
        assert BlueprintTools.get_variable_category(bp, name) == "Camera Shake", name
    defaults = BlueprintTools.get_default_object(bp)
    failures = []
    for seconds, expected in ENVELOPE:
        actual = defaults.call_method("GetShakeStrength", (seconds,))
        if abs(actual - expected) > 1e-4:
            failures.append((seconds, expected, actual))
    assert not failures, f"Envelope mismatch (seconds, expected, actual): {failures}"
    events = BlueprintTools.read_graph_dsl(BlueprintTools.get_graph(bp, "EventGraph")).casefold()
    for token in ("getviewtarget", "applyshake", "stopshake", "setauthoredcamerarotation"):
        assert token in events, token
    check_camera_turns(bp)
    unreal.log("SHAKE_CAMERA_VALID")


def check_camera_turns(bp):
    """ApplyShake turns the camera component within the peak; StopShake restores it."""
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    camera = actors.spawn_actor_from_class(bp.generated_class(), unreal.Vector(0, 0, 0))
    try:
        component = camera.get_editor_property("camera_component")
        # 1.3 s is inside the full-strength hold; 1.37 keeps the noise off its
        # zero lattice points.
        camera.call_method("ApplyShake", (1.37,))
        shaken = component.get_editor_property("relative_rotation")
        swing = max(abs(shaken.pitch), abs(shaken.yaw))
        assert 0.0 < swing <= 1.5 + 1e-3, f"pitch/yaw {shaken}"
        assert abs(shaken.roll) <= 0.8 + 1e-3, f"roll {shaken}"
        camera.call_method("StopShake", ())
        rest = component.get_editor_property("relative_rotation")
        assert max(abs(rest.pitch), abs(rest.yaw), abs(rest.roll)) < 1e-4, f"rest {rest}"
    finally:
        actors.destroy_actor(camera)


run()
