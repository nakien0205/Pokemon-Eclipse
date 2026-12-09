"""Place the Earthquake effect in FoundationMap and bind it to Move.Earthquake (editor Python).

Adds, under Outliner folder BattleMoveVFX/Earthquake, one set of actors per
attacker side (the opponent's labels end in _Opponent):
  BattleEarthquakeBackdrop   NS_EarthquakeBackdrop, on the User camera's line
                             of sight, BACKDROP_DISTANCE from the camera
  BattleEarthquake           NS_Earthquake at the user's feet
  BattleEarthquakeField      NS_EarthquakeField at the user's feet, local +X
                             toward the target
  BattleEarthquakeCamera     User shot, a BP_BattleShakeCamera that jolts at
                             the stomp
  BattleEarthquakeWideCamera Quake wide shot, a BP_BattleShakeCamera that
                             builds, peaks, and fades
and one Move.Earthquake entry per attacker side on BattleMoveEffectPresenter:
the User camera from 0 s, a cut to the wide camera at WIDE_START_SECONDS, and
a blend to BattleMainCamera at MAIN_START_SECONDS, so the dust and cracks
finish fading on the main view before the hit flash and HP drain.

The user's feet are the Pokemon card actors the battle fills at runtime
(tags Battle.Field.PlayerPokemon / Battle.Field.OpponentPokemon). Values are
documented in docs/editor-guides/battle/move-presentation/moves/Earthquake.md.

Every placed value stays editable on the actors (camera shake in Details >
Camera Shake) and on the presenter entries afterwards. Rerunning replaces
these actors and the Move.Earthquake entries, leaving everything else
untouched.

Run headless with the editor closed (after build_earthquake_systems.py):
    UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script=<this file>
or in the full editor with FoundationMap open (Tools > Execute Python Script).
"""
import math

import unreal

MAP = "/Game/Maps/FoundationMap"
FOLDER = "BattleMoveVFX/Earthquake"
MOVE = "Move.Earthquake"
PRESENTER = "BattleMoveEffectPresenter"
MAIN_CAMERA = "BattleMainCamera"
SHAKE_CAMERA = "/Game/Blueprints/Battle/BP_BattleShakeCamera"
BACKDROP_SYSTEM = "/Game/VFX/Moves/Earthquake/NS_EarthquakeBackdrop"
USER_SYSTEM = "/Game/VFX/Moves/Earthquake/NS_Earthquake"
FIELD_SYSTEM = "/Game/VFX/Moves/Earthquake/NS_EarthquakeField"
PLAYER_TAG = "Battle.Field.PlayerPokemon"
OPPONENT_TAG = "Battle.Field.OpponentPokemon"

# Must match LOOP_SECONDS in build_earthquake_systems.py.
DURATION_SECONDS = 4.5
# Must match USER_TO_TARGET in build_earthquake_systems.py.
USER_TO_TARGET = 1459.0
USER_TO_TARGET_TOLERANCE = 10.0
BACKDROP_DISTANCE = 1700.0
WIDE_START_SECONDS = 1.0
MAIN_START_SECONDS = 3.8
MAIN_BLEND_SECONDS = 0.5

# (location, look at, FOV) per shot.
PLAYER_USER_CAMERA = ((-1700.0, -420.0, 330.0), (-620.0, -300.0, 230.0), 55.0)
OPPONENT_USER_CAMERA = ((-480.0, 230.0, 240.0), (600.0, 490.0, 215.0), 50.0)
WIDE_CAMERA = ((-2300.0, -350.0, 1500.0), (-10.0, 100.0, 100.0), 55.0)

# BP_BattleShakeCamera values per shot; seconds count from when the camera
# becomes the view. The User shot jolts at the stomp (0.6 s); the wide shot
# (viewed from 1.0 s) builds over 1.0-2.0 s, peaks at 2.0-2.6 s, and is still
# by 4.0 s.
USER_SHAKE = {"ShakeDelaySeconds": 0.6, "RampUpSeconds": 0.05, "PeakHoldSeconds": 0.1,
              "FadeOutSeconds": 0.25, "StartStrength": 1.0, "PeakShakeDegrees": 1.2,
              "PeakRollDegrees": 0.6, "ShakeFrequency": 18.0}
WIDE_SHAKE = {"ShakeDelaySeconds": 0.0, "RampUpSeconds": 1.0, "PeakHoldSeconds": 0.6,
              "FadeOutSeconds": 1.4, "StartStrength": 0.25, "PeakShakeDegrees": 1.5,
              "PeakRollDegrees": 0.8, "ShakeFrequency": 12.0}

LABELS = ("BattleEarthquakeBackdrop", "BattleEarthquake", "BattleEarthquakeField",
          "BattleEarthquakeCamera", "BattleEarthquakeWideCamera")
SIDES = (
    # (attacker side, label suffix, user tag, target tag, User camera)
    (unreal.BattleMoveEffectAttackerSide.PLAYER, "", PLAYER_TAG, OPPONENT_TAG, PLAYER_USER_CAMERA),
    (unreal.BattleMoveEffectAttackerSide.OPPONENT, "_Opponent", OPPONENT_TAG, PLAYER_TAG, OPPONENT_USER_CAMERA),
)


def actor_subsystem():
    return unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def find(label):
    matches = [a for a in actor_subsystem().get_all_level_actors() if a.get_actor_label() == label]
    if len(matches) != 1:
        raise RuntimeError(f"Expected one actor labelled {label}, found {len(matches)}")
    return matches[0]


def find_tagged(tag):
    matches = [a for a in actor_subsystem().get_all_level_actors() if a.actor_has_tag(tag)]
    if len(matches) != 1:
        raise RuntimeError(f"Expected one actor tagged {tag}, found {len(matches)}")
    return matches[0]


def vector(values):
    return unreal.Vector(*values)


def spawn(actor_class, label, location, rotation):
    actor = actor_subsystem().spawn_actor_from_class(actor_class, location, rotation)
    actor.set_actor_label(label)
    actor.set_folder_path(FOLDER)
    return actor


def spawn_effect(label, system_path, location, rotation):
    actor = spawn(unreal.NiagaraActor, label, location, rotation)
    actor.niagara_component.set_asset(unreal.load_asset(system_path))
    return actor


def spawn_shake_camera(label, camera_values, shake):
    location, look_at, fov = camera_values
    camera_class = unreal.EditorAssetLibrary.load_blueprint_class(SHAKE_CAMERA)
    camera = spawn(camera_class, label, vector(location),
                   unreal.MathLibrary.find_look_at_rotation(vector(location), vector(look_at)))
    camera.camera_component.set_editor_property("field_of_view", fov)
    for name, value in shake.items():
        camera.set_editor_property(name, value)
    return camera


def backdrop_location(camera_values):
    """BACKDROP_DISTANCE from the camera along its line of sight, beyond the user."""
    location, look_at, _ = camera_values
    sight = (vector(look_at) - vector(location)).normal()
    return vector(location) + sight * BACKDROP_DISTANCE


def feet(tag):
    location = find_tagged(tag).get_actor_location()
    return unreal.Vector(location.x, location.y, 0.0)  # on the floor


def shot(camera, start_seconds, blend_seconds):
    follow_up = unreal.BattleMoveEffectShot()
    follow_up.set_editor_property("camera", camera)
    follow_up.set_editor_property("start_seconds", start_seconds)
    follow_up.set_editor_property("blend_seconds", blend_seconds)
    return follow_up


def place_side(side, suffix, user_tag, target_tag, user_camera_values, main_camera):
    labels = [label + suffix for label in LABELS]
    user, target = feet(user_tag), feet(target_tag)
    distance = math.hypot(target.x - user.x, target.y - user.y)
    if abs(distance - USER_TO_TARGET) > USER_TO_TARGET_TOLERANCE:
        raise RuntimeError(f"User-to-target distance {distance:.0f} differs from USER_TO_TARGET; "
                           "update it in build_earthquake_systems.py and this script, then rebuild")
    toward_target = unreal.Rotator(0.0, 0.0, math.degrees(math.atan2(target.y - user.y, target.x - user.x)))
    backdrop = spawn_effect(labels[0], BACKDROP_SYSTEM, backdrop_location(user_camera_values), unreal.Rotator())
    stomp = spawn_effect(labels[1], USER_SYSTEM, user, toward_target)
    field = spawn_effect(labels[2], FIELD_SYSTEM, user, toward_target)
    user_camera = spawn_shake_camera(labels[3], user_camera_values, USER_SHAKE)
    wide_camera = spawn_shake_camera(labels[4], WIDE_CAMERA, WIDE_SHAKE)

    binding = unreal.BattleMoveEffectBinding()
    binding.set_editor_property("move_name", MOVE)
    binding.set_editor_property("attacker_side", side)
    binding.set_editor_property("effect_camera", user_camera)
    binding.set_editor_property("effect_actors", [backdrop, stomp, field])
    binding.set_editor_property("duration_seconds", DURATION_SECONDS)
    binding.set_editor_property("camera_blend_seconds", 0.0)
    binding.set_editor_property("follow_up_shots", [
        shot(wide_camera, WIDE_START_SECONDS, 0.0),
        shot(main_camera, MAIN_START_SECONDS, MAIN_BLEND_SECONDS),
    ])
    unreal.log_warning(f"Earthquake{suffix}: feet {user}, yaw {toward_target.yaw:.1f}, "
                       f"distance {distance:.0f}, backdrop {backdrop.get_actor_location()}")
    return binding


def main():
    unreal.EditorLoadingAndSavingUtils.load_map(MAP)
    placed = {label + suffix for label in LABELS for suffix in ("", "_Opponent")}
    for actor in actor_subsystem().get_all_level_actors():
        if actor.get_actor_label() in placed:
            actor_subsystem().destroy_actor(actor)

    main_camera = find(MAIN_CAMERA)
    bindings = [place_side(*side, main_camera) for side in SIDES]
    presenter = find(PRESENTER)
    effects = [e for e in presenter.get_editor_property("effects")
               if str(e.get_editor_property("move_name")) != MOVE]
    presenter.set_editor_property("effects", effects + bindings)

    if not unreal.EditorLoadingAndSavingUtils.save_current_level():
        raise RuntimeError("FoundationMap save failed")
    unreal.log_warning("Earthquake placed in FoundationMap and bound to Move.Earthquake")


main()
