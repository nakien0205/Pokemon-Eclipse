"""Place the Vine Whip effect in FoundationMap and bind it to Move.VineWhip (editor Python).

Adds, under Outliner folder BattleMoveVFX/VineWhip, one set of actors per side:
  player attacks:    BattleVineWhip, BattleVineWhipImpact, BattleVineWhipTargetCamera
  opponent attacks:  BattleVineWhip_Opponent, BattleVineWhipImpact_Opponent,
                     BattleVineWhipTargetCamera_Opponent
and one Move.VineWhip entry per attacker side on BattleMoveEffectPresenter.

Gen 8 style (by the owner's request; documented with the placed values in
docs/editor-guides/battle/move-presentation/moves/VineWhip.md): the whole move
plays at the target, so each side cuts from the main camera to its target
camera and holds it until the presenter returns to the main camera. Battle
sprites are flat cards facing the main camera, so every camera stays on the
player's side of the field.

Both effect actors face their target camera (local +X toward it, yaw only).
NS_VineWhip's real spot is the floor GROUND_STANDOFF in front of the target,
toward the camera; NS_VineWhipImpact's is the target's middle, TARGET_HEIGHT
above its slot. Each actor is moved toward the camera along the line to its
real spot, to VINE_DEPTH or IMPACT_DEPTH of the distance: the camera sees the
effect where and as big as at the real spot (the systems are sized for these
depths), but no camera-facing sprite sinks into the floor, and the impact draws
over the vines, which draw over the target.

Every placed value stays editable on the actors and the presenter entries
afterwards. Rerunning replaces these actors (and the earlier design's chase
cameras) and the Move.VineWhip entries, leaving everything else untouched.

Run headless with the editor closed (after build_vine_whip_systems.py):
    UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script=<this file>
or in the full editor with FoundationMap open (Tools > Execute Python Script).
"""
import unreal

MAP = "/Game/Maps/FoundationMap"
FOLDER = "BattleMoveVFX/VineWhip"
MOVE = "Move.VineWhip"
# Must match LOOP_SECONDS in build_vine_whip_systems.py.
DURATION_SECONDS = 1.8
VINE_SYSTEM = "/Game/VFX/Moves/VineWhip/NS_VineWhip"
IMPACT_SYSTEM = "/Game/VFX/Moves/VineWhip/NS_VineWhipImpact"
PLAYER_SLOT = "BattleSlot_Player"
OPPONENT_SLOT = "BattleSlot_Opponent"
TARGET_HEIGHT = 225.0
# The holes open on the floor this far in front of the target, toward the camera.
GROUND_STANDOFF = 70.0
# Must match VINE_DEPTH and IMPACT_DEPTH in build_vine_whip_systems.py.
VINE_DEPTH = 0.62
IMPACT_DEPTH = 0.58
PRESENTER = "BattleMoveEffectPresenter"
PLAYER_LABELS = ("BattleVineWhip", "BattleVineWhipImpact", "BattleVineWhipTargetCamera")
OPPONENT_LABELS = ("BattleVineWhip_Opponent", "BattleVineWhipImpact_Opponent",
                   "BattleVineWhipTargetCamera_Opponent")
# Actors of the earlier (USUM style) design, removed on rerun.
RETIRED_LABELS = ("BattleVineWhipCamera", "BattleVineWhipCamera_Opponent")

# Player target: the opponent's front from the player's side.
TARGET_CAMERA_LOCATION = unreal.Vector(-640.0, 325.0, 300.0)
TARGET_CAMERA_LOOK_AT = unreal.Vector(600.0, 490.0, 215.0)
TARGET_CAMERA_FOV = 45.0

# Opponent target: behind and to the right of the player's Pokemon, so its
# whole card is in frame.
OPPONENT_TARGET_CAMERA_LOCATION = unreal.Vector(-1980.0, 325.0, 360.0)
OPPONENT_TARGET_CAMERA_LOOK_AT = unreal.Vector(-620.0, -310.0, 250.0)
OPPONENT_TARGET_CAMERA_FOV = 42.0


def level_actors():
    return unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()


def find(label):
    matches = [a for a in level_actors() if a.get_actor_label() == label]
    if len(matches) != 1:
        raise RuntimeError(f"Expected one actor labelled {label}, found {len(matches)}")
    return matches[0]


def toward_camera_on_floor(slot, camera, distance):
    """The floor point distance in front of slot, horizontally toward the camera."""
    flat = unreal.Vector(camera.x - slot.x, camera.y - slot.y, 0.0).normal()
    return slot + flat * distance


def at_depth(camera, spot, depth):
    """The point on the line from the camera to spot at depth (0..1) of the distance."""
    return camera + (spot - camera) * depth


def facing(location, camera):
    """Yaw-only rotation pointing local +X at the camera."""
    return unreal.Rotator(0.0, 0.0, unreal.MathLibrary.find_look_at_rotation(location, camera).yaw)


def spawn(actor_class, label, location, rotation):
    actor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).spawn_actor_from_class(
        actor_class, location, rotation)
    actor.set_actor_label(label)
    actor.set_folder_path(FOLDER)
    return actor


def spawn_effect(label, system_path, location, camera):
    actor = spawn(unreal.NiagaraActor, label, location, facing(location, camera))
    actor.niagara_component.set_asset(unreal.load_asset(system_path))
    return actor


def spawn_camera(label, location, look_at, fov):
    camera = spawn(unreal.CameraActor, label, location,
                   unreal.MathLibrary.find_look_at_rotation(location, look_at))
    camera.camera_component.set_editor_property("field_of_view", fov)
    return camera


def make_binding(side, target_camera, vines, impact):
    binding = unreal.BattleMoveEffectBinding()
    binding.set_editor_property("move_name", MOVE)
    binding.set_editor_property("attacker_side", side)
    binding.set_editor_property("effect_camera", target_camera)
    binding.set_editor_property("effect_actors", [vines, impact])
    binding.set_editor_property("duration_seconds", DURATION_SECONDS)
    binding.set_editor_property("camera_blend_seconds", 0.0)
    binding.set_editor_property("follow_up_shots", [])
    return binding


def place_side(labels, side, target_slot, camera_values):
    camera_location, look_at, fov = camera_values
    slot = find(target_slot).get_actor_location()
    ground = toward_camera_on_floor(slot, camera_location, GROUND_STANDOFF)
    middle = unreal.Vector(slot.x, slot.y, slot.z + TARGET_HEIGHT)
    vines = spawn_effect(labels[0], VINE_SYSTEM, at_depth(camera_location, ground, VINE_DEPTH),
                         camera_location)
    impact = spawn_effect(labels[1], IMPACT_SYSTEM, at_depth(camera_location, middle, IMPACT_DEPTH),
                          camera_location)
    target_camera = spawn_camera(labels[2], camera_location, look_at, fov)
    unreal.log_warning(f"VineWhip {labels[0]}: vines {vines.get_actor_location()}, "
                       f"impact {impact.get_actor_location()}")
    return make_binding(side, target_camera, vines, impact)


def main():
    unreal.EditorLoadingAndSavingUtils.load_map(MAP)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    for actor in level_actors():
        if actor.get_actor_label() in PLAYER_LABELS + OPPONENT_LABELS + RETIRED_LABELS:
            actors.destroy_actor(actor)

    bindings = [
        place_side(PLAYER_LABELS, unreal.BattleMoveEffectAttackerSide.PLAYER, OPPONENT_SLOT,
                   (TARGET_CAMERA_LOCATION, TARGET_CAMERA_LOOK_AT, TARGET_CAMERA_FOV)),
        place_side(OPPONENT_LABELS, unreal.BattleMoveEffectAttackerSide.OPPONENT, PLAYER_SLOT,
                   (OPPONENT_TARGET_CAMERA_LOCATION, OPPONENT_TARGET_CAMERA_LOOK_AT,
                    OPPONENT_TARGET_CAMERA_FOV)),
    ]
    presenter = find(PRESENTER)
    effects = [e for e in presenter.get_editor_property("effects")
               if str(e.get_editor_property("move_name")) != MOVE]
    presenter.set_editor_property("effects", effects + bindings)

    if not unreal.EditorLoadingAndSavingUtils.save_current_level():
        raise RuntimeError("FoundationMap save failed")


main()
