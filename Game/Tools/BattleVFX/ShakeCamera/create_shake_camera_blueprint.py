"""Create /Game/Blueprints/Battle/BP_BattleShakeCamera's structure (Unreal editor Python).

A CameraActor Blueprint whose view shakes while it is the player's view
target, so a battle move shot can shake with no C++. This step creates the
asset, its variables and function signatures, and the class defaults;
write_shake_camera_graphs.py then writes the graphs. (Run them as two
separate editor sessions: a new variable becomes available to the graph
writer only after the saved asset is loaded again.)

Every shake value is an instance-editable variable under Details > Camera
Shake, so each placed camera keeps its own timing and strength:
  ShakeDelaySeconds   seconds after the cut before the shake starts
  RampUpSeconds       seconds to rise from StartStrength to full strength
  PeakHoldSeconds     seconds at full strength
  FadeOutSeconds      seconds to fade from full strength to still
  StartStrength       strength (0-1) at the start of the ramp
  PeakShakeDegrees    pitch/yaw swing at full strength
  PeakRollDegrees     roll tilt at full strength
  ShakeFrequency      noise speed; higher is a faster, buzzier shake

Rerunning keeps existing variables and functions and resets the class
defaults below; placed instances keep their own edited values.

Run headless with the editor closed:
    UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script=<this file>
"""
import unreal
from editor_toolset.toolsets.blueprint import BlueprintTools

FOLDER = "/Game/Blueprints/Battle"
NAME = "BP_BattleShakeCamera"
EDITABLE_CATEGORY = "Camera Shake"
STATE_CATEGORY = "Camera Shake State"
# Class defaults: a 3 s shake that ramps in over 1 s, holds, then fades.
EDITABLE_DEFAULTS = (
    ("ShakeDelaySeconds", 0.0),
    ("RampUpSeconds", 1.0),
    ("PeakHoldSeconds", 0.6),
    ("FadeOutSeconds", 1.4),
    ("StartStrength", 0.25),
    ("PeakShakeDegrees", 1.5),
    ("PeakRollDegrees", 0.8),
    ("ShakeFrequency", 12.0),
)
STATE_VARIABLES = (
    ("AuthoredCameraRotation", "Rotator"),
    ("ViewStartSeconds", "float"),
    ("IsViewed", "bool"),
)
FUNCTIONS = {
    "GetShakeStrength": (("LocalSeconds", "float", True), ("Strength", "float", False)),
    "ApplyShake": (("LocalSeconds", "float", True),),
    "StopShake": (),
}


def create_blueprint():
    bp = unreal.load_asset(f"{FOLDER}/{NAME}")
    if bp is None:
        bp = BlueprintTools.create(FOLDER, NAME, unreal.CameraActor.static_class())
    assert BlueprintTools.get_parent(bp) == unreal.CameraActor.static_class(), NAME
    return bp


def add_variable(bp, name, type_name, category, editable):
    if name not in BlueprintTools.list_variables(bp):
        BlueprintTools.add_variable(bp, name, type_name)
    BlueprintTools.set_variable_category(bp, name, category)
    BlueprintTools.set_variable_instance_editable(bp, name, editable)


def add_function(bp, name, parameters):
    if any(graph.get_name() == name for graph in BlueprintTools.list_graphs(bp)):
        return
    graph = BlueprintTools.add_function_graph(bp, name)
    for param_name, param_type, is_input in parameters:
        BlueprintTools.add_function_param(graph, param_name, param_type, is_input)


def run():
    bp = create_blueprint()
    for name, _ in EDITABLE_DEFAULTS:
        add_variable(bp, name, "float", EDITABLE_CATEGORY, True)
    for name, type_name in STATE_VARIABLES:
        add_variable(bp, name, type_name, STATE_CATEGORY, False)
    for name, parameters in FUNCTIONS.items():
        add_function(bp, name, parameters)
    BlueprintTools.compile_blueprint(bp)
    defaults = BlueprintTools.get_default_object(bp)
    for name, value in EDITABLE_DEFAULTS:
        defaults.set_editor_property(name, value)
    assert unreal.EditorAssetLibrary.save_loaded_asset(bp, only_if_is_dirty=False)
    unreal.log(f"{NAME} structure created and saved.")


run()
