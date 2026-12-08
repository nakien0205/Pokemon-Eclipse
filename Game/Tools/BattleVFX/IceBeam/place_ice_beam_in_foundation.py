"""Place the Ice Beam effect in FoundationMap and bind it to Move.IceBeam (editor Python).

Adds, under Outliner folder BattleMoveVFX/IceBeam, one set of actors per side:
  player attacks:    BattleIceBeam, BattleIceBeamImpact, BattleIceBeamCamera,
                     BattleIceBeamTargetCamera
  opponent attacks:  BattleIceBeam_Opponent, BattleIceBeamImpact_Opponent,
                     BattleIceBeamCamera_Opponent, BattleIceBeamTargetCamera_Opponent
and one Move.IceBeam entry per attacker side on BattleMoveEffectPresenter.

Both sides use the Ranged camera family (documented with the placed values in
docs/editor-guides/battle/move-presentation/moves/IceBeam.md):
the attacker camera first, then a cut to the target camera at
TARGET_SHOT_START_SECONDS. Battle sprites are flat cards facing the main
camera, so every camera stays on the player's side of the field.

Player side: the beam starts at the owner-placed Flamethrower mouth point; the
attacker camera looks over the attacker's shoulder, and the target camera shows
the opponent's front with the beam entering from the left. Opponent side: the
attacker camera shows the opponent's front as the beam leaves toward the
viewer; the target camera is behind the player's Pokemon, so the beam enters
from the right and bursts on it. The opponent beam start is moved along the
attacker camera's sight line (it stays on the mouth on screen) until the beam
spans BEAM_REACH.

Every placed value stays editable on the actors and the presenter entries
afterwards. Rerunning replaces these actors and the Move.IceBeam entries,
leaving everything else untouched.

Run headless with the editor closed (after build_ice_beam_systems.py):
    UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script=<this file>
"""
import math

import unreal

MAP = "/Game/Maps/FoundationMap"
FOLDER = "BattleMoveVFX/IceBeam"
MOVE = "Move.IceBeam"
DURATION_SECONDS = 3.2
BEAM_SYSTEM = "/Game/VFX/Moves/IceBeam/NS_IceBeam"
IMPACT_SYSTEM = "/Game/VFX/Moves/IceBeam/NS_IceBeamImpact"
MOUTH_ANCHOR = "BattleFlamethrowerFlame"
PLAYER_SLOT = "BattleSlot_Player"
OPPONENT_SLOT = "BattleSlot_Opponent"
TARGET_HEIGHT = 225.0
# The impact sits this far in front of its target (toward the attacker on the
# player side, toward the camera on the opponent side), so the defender's
# sprite plane does not depth-clip the burst.
IMPACT_STANDOFF = 70.0
# NS_IceBeam's beam particles travel about this far before they fade.
BEAM_REACH = 1000.0
PRESENTER = "BattleMoveEffectPresenter"
PLAYER_LABELS = ("BattleIceBeam", "BattleIceBeamImpact", "BattleIceBeamCamera",
                 "BattleIceBeamTargetCamera")
OPPONENT_LABELS = ("BattleIceBeam_Opponent", "BattleIceBeamImpact_Opponent",
                   "BattleIceBeamCamera_Opponent", "BattleIceBeamTargetCamera_Opponent")
# The cut from the attacker camera to the target camera. NS_IceBeam fires at
# about 0.38 s and NS_IceBeamImpact starts at about 0.77 s of the 3.2 s effect.
TARGET_SHOT_START_SECONDS = 1.5

# Player attacker: behind the attacker's right shoulder, just above sprite
# height, so the attacker fills the left third and the beam crosses to the
# target on the right (a camera straight behind the sprite is blocked by it).
CAMERA_LOCATION = unreal.Vector(-1000.0, 50.0, 520.0)
CAMERA_LOOK_AT_BLEND = 0.45  # 0 = look at mouth, 1 = look at target
CAMERA_FOV = 55.0

# Player target: the opponent's front from the player's side, nearly face-on;
# the beam enters from the left. The player's card stays out of frame.
TARGET_CAMERA_LOCATION = unreal.Vector(-640.0, 325.0, 300.0)
TARGET_CAMERA_LOOK_AT = unreal.Vector(600.0, 490.0, 215.0)
TARGET_CAMERA_FOV = 45.0

# Opponent attacker: the opponent's front from the player's side, in front of
# the player's card so that card is behind the camera.
OPPONENT_CAMERA_LOCATION = unreal.Vector(-480.0, 230.0, 240.0)
OPPONENT_CAMERA_LOOK_AT = unreal.Vector(600.0, 490.0, 215.0)
OPPONENT_CAMERA_FOV = 50.0

# Opponent target: behind and to the right of the player's Pokemon, turned
# about 25 degrees left, so its whole card is in frame, the opponent is just
# off the right edge, and the beam arrives from the right.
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


def slot_target(label):
    """The battle slot raised to sprite height."""
    slot = find(label).get_actor_location()
    return unreal.Vector(slot.x, slot.y, slot.z + TARGET_HEIGHT)


def toward(point, other, distance):
    return point + (other - point).normal() * distance


def along_sight_line(start, camera, end, reach):
    """Moves start toward the camera (same spot on screen) until it is reach from end."""
    sight = (camera - start).normal()
    offset = start - end
    b = sight.dot(offset)
    c = offset.dot(offset) - reach * reach
    if c <= 0.0 or b * b < c:
        return start
    return start + sight * (-b - math.sqrt(b * b - c))


def spawn(actor_class, label, location, rotation):
    actor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).spawn_actor_from_class(
        actor_class, location, rotation)
    actor.set_actor_label(label)
    actor.set_folder_path(FOLDER)
    return actor


def spawn_effect(label, system_path, location, rotation):
    actor = spawn(unreal.NiagaraActor, label, location, rotation)
    actor.niagara_component.set_asset(unreal.load_asset(system_path))
    return actor


def spawn_camera(label, location, look_at, fov):
    camera = spawn(unreal.CameraActor, label, location,
                   unreal.MathLibrary.find_look_at_rotation(location, look_at))
    camera.camera_component.set_editor_property("field_of_view", fov)
    return camera


def make_binding(side, attacker_camera, target_camera, beam, impact):
    target_shot = unreal.BattleMoveEffectShot()
    target_shot.set_editor_property("camera", target_camera)
    target_shot.set_editor_property("start_seconds", TARGET_SHOT_START_SECONDS)
    target_shot.set_editor_property("blend_seconds", 0.0)
    binding = unreal.BattleMoveEffectBinding()
    binding.set_editor_property("move_name", MOVE)
    binding.set_editor_property("attacker_side", side)
    binding.set_editor_property("effect_camera", attacker_camera)
    binding.set_editor_property("effect_actors", [beam, impact])
    binding.set_editor_property("duration_seconds", DURATION_SECONDS)
    binding.set_editor_property("camera_blend_seconds", 0.0)
    binding.set_editor_property("follow_up_shots", [target_shot])
    return binding


def place_player_side():
    mouth = find(MOUTH_ANCHOR).get_actor_location()
    target = slot_target(OPPONENT_SLOT)
    impact_location = toward(target, mouth, IMPACT_STANDOFF)
    aim = unreal.MathLibrary.find_look_at_rotation(mouth, target)
    beam = spawn_effect(PLAYER_LABELS[0], BEAM_SYSTEM, mouth, aim)
    impact = spawn_effect(PLAYER_LABELS[1], IMPACT_SYSTEM, impact_location, aim)
    attacker_camera = spawn_camera(PLAYER_LABELS[2], CAMERA_LOCATION,
                                   mouth + (target - mouth) * CAMERA_LOOK_AT_BLEND, CAMERA_FOV)
    target_camera = spawn_camera(PLAYER_LABELS[3], TARGET_CAMERA_LOCATION,
                                 TARGET_CAMERA_LOOK_AT, TARGET_CAMERA_FOV)
    unreal.log_warning(f"IceBeam player side: beam {mouth}, impact {impact_location}")
    return make_binding(unreal.BattleMoveEffectAttackerSide.PLAYER, attacker_camera,
                        target_camera, beam, impact)


def place_opponent_side():
    impact_location = toward(slot_target(PLAYER_SLOT), OPPONENT_TARGET_CAMERA_LOCATION,
                             IMPACT_STANDOFF)
    start = along_sight_line(slot_target(OPPONENT_SLOT), OPPONENT_CAMERA_LOCATION,
                             impact_location, BEAM_REACH)
    aim = unreal.MathLibrary.find_look_at_rotation(start, impact_location)
    beam = spawn_effect(OPPONENT_LABELS[0], BEAM_SYSTEM, start, aim)
    impact = spawn_effect(OPPONENT_LABELS[1], IMPACT_SYSTEM, impact_location, aim)
    attacker_camera = spawn_camera(OPPONENT_LABELS[2], OPPONENT_CAMERA_LOCATION,
                                   OPPONENT_CAMERA_LOOK_AT, OPPONENT_CAMERA_FOV)
    target_camera = spawn_camera(OPPONENT_LABELS[3], OPPONENT_TARGET_CAMERA_LOCATION,
                                 OPPONENT_TARGET_CAMERA_LOOK_AT, OPPONENT_TARGET_CAMERA_FOV)
    unreal.log_warning(f"IceBeam opponent side: beam {start}, impact {impact_location}")
    return make_binding(unreal.BattleMoveEffectAttackerSide.OPPONENT, attacker_camera,
                        target_camera, beam, impact)


def main():
    unreal.EditorLoadingAndSavingUtils.load_map(MAP)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    for actor in level_actors():
        if actor.get_actor_label() in PLAYER_LABELS + OPPONENT_LABELS:
            actors.destroy_actor(actor)

    bindings = [place_player_side(), place_opponent_side()]
    presenter = find(PRESENTER)
    effects = [e for e in presenter.get_editor_property("effects")
               if str(e.get_editor_property("move_name")) != MOVE]
    presenter.set_editor_property("effects", effects + bindings)

    if not unreal.EditorLoadingAndSavingUtils.save_current_level():
        raise RuntimeError("FoundationMap save failed")


main()
