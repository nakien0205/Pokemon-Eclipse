"""Build NS_VineWhip and NS_VineWhipImpact (Unreal editor Python, full editor).

Gen 8 style Vine Whip, by the owner's request: the ground cracks on both sides
of the target, two vines tear out of it, coil back, whip the target once
together, recoil, and sink back into their holes, which close.

    NS_VineWhip        the ground and the vines, in front of the target
    NS_VineWhipImpact  the impact frame over the target: splash, shock ring,
                       shards

Both systems follow the project's move-effect contract (see Ice Beam): every
emitter's spawn rate reads a curve indexed by the timeline fraction
frac((Engine.Time - User.StartTime) / User.LoopDuration), so the presenter's
StartTime/LoopDuration drive one shared timeline and the editor preview loops
freely with StartTime = 0.

Most emitters are timeline sprites: their particles never move and read their
sub-image (the vine's animation frame), size, and alpha from that same
timeline fraction, so every particle of the emitter draws identically and the
spawn count never shows. They keep spawning a few particles a second for the
whole time the shape is visible, so even a long frame (a hitch) that skips
past the shape's first moments cannot leave it out; the presenter kills every
particle when the move ends. Cell 29 of the
sheet is empty; a timeline sprite shows it while its shape is hidden. Only the
dirt clods are ordinary particles, thrown up and pulled down by gravity.

Each system's actor stands in front of its target, facing the target camera
(local +X toward the camera, so local +Y is screen left). The placement script
puts it on the line from the camera to the real spot at a fraction of the
distance (VINE_DEPTH, IMPACT_DEPTH): the camera then sees the effect exactly
where and as big as the storyboard at the real spot, but every sprite stays
above the floor (a camera-facing sprite on the floor loses its lower half) and
in front of the target. So every size, offset, and speed here is written as
the value in world units at the real spot, scaled by that depth.

Rerunning rebuilds both systems in place (the assets keep their identity, so
placed actors stay bound); every emitter is replaced and manual edits are
lost. Edit the tables below to retune.

Run in the full editor (after build_vine_whip_material.py), e.g. Tools > Execute
Python Script, or UnrealEditor.exe <uproject> -ExecCmds="py <this file>". The
systems are saved only after Niagara finishes compiling them; a commandlet
cannot wait for that and would save stale system scripts that never activate.
"""
import json
import time

import unreal

FOLDER = "/Game/VFX/Moves/VineWhip"
VINE_MATERIAL = f"{FOLDER}/M_VineWhip.M_VineWhip"
EARTH_MATERIAL = f"{FOLDER}/MI_VineWhipEarth.MI_VineWhipEarth"
FLASH_MATERIAL = f"{FOLDER}/MI_VineWhipFlash.MI_VineWhipFlash"
SCAFFOLD = "/Game/VFX/Moves/Flamethrower/NS_FlamethrowerFlame.NS_FlamethrowerFlame"
SCAFFOLD_EMITTER = "FlameClouds"
REBUILD_PLACEHOLDER = "RebuildPlaceholder"
FOUNTAIN = "/Niagara/DefaultAssets/Templates/Emitters/Fountain.Fountain"
SPRITE_ROTATION_RATE = "/Niagara/Modules/Update/Orientation/SpriteRotationRate.SpriteRotationRate"
FLOAT_FROM_CURVE = "/Niagara/DynamicInputs/ValueFromCurve/FloatFromCurve.FloatFromCurve"
RANDOM_RANGE_FLOAT = "/Niagara/DynamicInputs/UniformRange/V2/RandomRangeFloat.RandomRangeFloat"
TIMELINE = "frac((Engine.Time - User.StartTime) / User.LoopDuration)"
LOOP_SECONDS = 1.8
TOOLSET = "NiagaraToolsets.NiagaraToolset_System"
SHEET_COLUMNS, SHEET_ROWS = 6, 5

# Must match VINE_DEPTH and IMPACT_DEPTH in place_vine_whip_in_foundation.py.
VINE_DEPTH = 0.62
IMPACT_DEPTH = 0.58

# Sheet sub-images (see generate_vine_whip_sheet.py).
RIGHT_VINE = 10  # added to a left vine frame
CRACK, HOLE_BACK, HOLE_FRONT, CLOD, SPLASH, SHARDS, RING, EMPTY = 20, 21, 22, 23, 24, 25, 26, 29

# Layout at the real spot, in world units: each hole is HOLE_SIDE to the side
# of the target, and a hole's centre sits HOLE_RISE above the vine's base.
# Sized so the coiled and striking vines stay inside the player's target shot.
HOLE_SIDE = 265.0
HOLE_RISE = 5.25
VINE_SIZE = 560.0
HOLE_SIZE = 105.0  # also the crack that marks where the hole opens
# Masked sprites draw by depth, so layers are stepped toward the camera.
LAYER_STEP = 6.0

# Vine pivots (UV in the sprite): each vine frame's base in its cell.
LEFT_PIVOT = (40.0 / 128.0, 127.0 / 128.0)
RIGHT_PIVOT = (88.0 / 128.0, 127.0 / 128.0)

# The vine animation, in seconds of the 1.8 s timeline: (start, left frame).
# 0 sprout, 1 rise, 2 tall, 3 coiled wind-up, 4 swing, 5 strike (the hit,
# 0.78 s), 6 follow-through, 7 recoil, 8 sinking, 9 stub; EMPTY = gone.
VINE_FRAMES = [(0.30, 0), (0.36, 1), (0.43, 2), (0.52, 3), (0.72, 4), (0.78, 5), (0.86, 6),
               (0.98, 7), (1.12, 8), (1.22, 9), (1.30, EMPTY)]
CRACK_FRAMES = [(0.05, CRACK), (0.30, EMPTY)]
HOLE_SECONDS = (0.30, 1.55)
HOLE_ALPHA = [(1.40, 1.0), (1.55, 0.0)]  # the holes close
IMPACT_SECONDS = 0.80  # the impact frame, the brightest moment


def frames(keys, offset=0):
    """Timeline frames with offset added to every visible sub-image."""
    return [(t, image if image == EMPTY else image + offset) for t, image in keys]


def side_offset(side, layer, rise=0.0):
    """Local offset of a layer on one side (+1 left, -1 right) at the vine depth."""
    return (layer * LAYER_STEP, side * HOLE_SIDE * VINE_DEPTH, rise * VINE_DEPTH)


def ground_emitters(side, label):
    """Crack, hole, vine, and clods on one side of the target."""
    vine_offset = RIGHT_VINE if side < 0 else 0
    hole = dict(material=EARTH_MATERIAL, size=HOLE_SIZE * VINE_DEPTH, alpha=HOLE_ALPHA)
    return [
        dict(name=f"Crack{label}", material=EARTH_MATERIAL, frames=CRACK_FRAMES,
             size=HOLE_SIZE * VINE_DEPTH, offset=side_offset(side, 0, HOLE_RISE)),
        dict(hole, name=f"HoleBack{label}", frames=[(HOLE_SECONDS[0], HOLE_BACK), (HOLE_SECONDS[1], EMPTY)],
             offset=side_offset(side, 0, HOLE_RISE)),
        dict(name=f"Vine{label}", material=VINE_MATERIAL, frames=frames(VINE_FRAMES, vine_offset),
             size=VINE_SIZE * VINE_DEPTH, offset=side_offset(side, 1),
             pivot=LEFT_PIVOT if side > 0 else RIGHT_PIVOT),
        dict(hole, name=f"HoleFront{label}", frames=[(HOLE_SECONDS[0], HOLE_FRONT), (HOLE_SECONDS[1], EMPTY)],
             offset=side_offset(side, 2, HOLE_RISE)),
        # Clods burst out as the vine breaks through; about four per hole.
        dict(name=f"Clods{label}", thrown=True, material=EARTH_MATERIAL, image=CLOD, window=(0.30, 0.36),
             rate=70, life=(0.38, 0.48), size=(48 * VINE_DEPTH, 59 * VINE_DEPTH),
             speed=(440 * VINE_DEPTH, 635 * VINE_DEPTH), cone=35, gravity=2100 * VINE_DEPTH,
             offset=side_offset(side, 3), spin=240, alpha_curve=[(0, 1), (0.8, 1), (1, 0)]),
    ]


# Timeline sprites: frames are (seconds, sub-image) steps, the last one EMPTY;
# the shape is visible from the first step to the last. size is the sprite
# size, scaled by the size_scale (seconds, factor) keys when given; alpha keys
# fade it. Key lists interpolate linearly and hold their end values.
EMITTERS = {
    "NS_VineWhip": ground_emitters(+1, "Left") + ground_emitters(-1, "Right"),
    "NS_VineWhipImpact": [
        dict(name="Splash", material=FLASH_MATERIAL, frames=[(IMPACT_SECONDS, SPLASH), (0.91, EMPTY)],
             size=530 * IMPACT_DEPTH, size_scale=[(0.80, 0.8), (0.837, 1.1)],
             offset=(0.0, 0.0, 0.0)),
        dict(name="ShockRing", material=FLASH_MATERIAL, frames=[(IMPACT_SECONDS, RING), (1.00, EMPTY)],
             size=265 * IMPACT_DEPTH, size_scale=[(0.80, 0.5), (1.00, 1.9)],
             alpha=[(0.80, 1.0), (1.00, 0.4)], offset=(LAYER_STEP, 0.0, 0.0)),
        dict(name="Shards", material=FLASH_MATERIAL, frames=[(0.88, SHARDS), (1.05, EMPTY)],
             size=460 * IMPACT_DEPTH, size_scale=[(0.88, 0.9), (1.05, 1.5)],
             alpha=[(0.88, 1.0), (1.05, 0.5)], offset=(2 * LAYER_STEP, 0.0, 0.0)),
    ],
}

TIMELINE_SPRITE_RATE = 12  # particles per second while a timeline sprite is visible
SPAWN_LEAD_SECONDS = 0.02  # timeline sprites start spawning this long before they appear

USER_VARIABLES = {
    "User.LoopDuration": (LOOP_SECONDS, "Length in seconds of one Vine Whip timeline. Must match on "
                          "NS_VineWhip and NS_VineWhipImpact; the presenter sets it to the binding duration."),
    "User.StartTime": (0.0, "World time (seconds) at which the effect timeline starts. "
                       "Leave 0 for a free-running editor preview."),
}

FLOAT = {"classStructOrEnum": {"refPath": "/Script/Niagara.NiagaraFloat"}}
VECTOR2 = {"classStructOrEnum": {"refPath": "/Script/CoreUObject.Vector2f"}}
COLOR = {"classStructOrEnum": {"refPath": "/Script/CoreUObject.LinearColor"}}
ERRORS = []


def fraction(seconds):
    return seconds / LOOP_SECONDS


def number(x):
    return f"{x:.5f}"


def steps_expression(keys):
    """HLSL: the value of (seconds, value) steps at timeline fraction F; EMPTY before the first."""
    terms, previous = [number(EMPTY)], EMPTY
    for seconds, image in keys:
        if image != previous:
            terms.append(f"{number(image - previous)} * step({number(fraction(seconds))}, F)")
            previous = image
    return " + ".join(terms)


def ramp_expression(keys):
    """HLSL: (seconds, value) keys interpolated linearly at timeline fraction F, held at both ends."""
    terms = [number(keys[0][1])]
    for (t0, v0), (t1, v1) in zip(keys, keys[1:]):
        span = fraction(t1) - fraction(t0)
        terms.append(f"{number(v1 - v0)} * saturate((F - {number(fraction(t0))}) / {number(span)})")
    return " + ".join(terms)


def at_timeline(expression):
    """Substitutes the timeline fraction for F in an HLSL expression."""
    return expression.replace("F", f"({TIMELINE})")


def call(tool, **args):
    result = unreal.ToolsetRegistry.execute_tool(TOOLSET, tool, json.dumps(args))
    deadline = time.time() + 120
    while not result.is_complete:
        if time.time() > deadline:
            raise RuntimeError(f"{tool} timed out")
        time.sleep(0.01)
    if result.error:
        raise RuntimeError(f"{tool}: {result.error}")
    return json.loads(result.value) if result.value else None


def attempt(label, tool, **args):
    try:
        return call(tool, **args)
    except Exception as exc:  # noqa: BLE001 - collect and report every failed edit
        ERRORS.append(f"{label}: {exc}")
        return None


def value(struct, payload):
    return {"struct": {"refPath": struct}, "value": payload}


def f32(x):
    return value("/Script/Niagara.NiagaraFloat", {"value": x})


def vec3(x, y, z):
    return value("/Script/CoreUObject.Vector3f", {"x": x, "y": y, "z": z})


def vec2(x, y):
    return value("/Script/CoreUObject.Vector2f", {"x": x, "y": y})


def color(r, g, b, a=1.0):
    return value("/Script/CoreUObject.LinearColor", {"r": r, "g": g, "b": b, "a": a})


def enum(path, enumerator):
    short = path.rsplit(".", 1)[-1]
    return value("/Script/NiagaraEditor.NiagaraExt_StackInputData_Enum",
                 {"enum": {"refPath": path}, "enumName": f"{short}::{enumerator}"})


def dynamic(asset):
    return value("/Script/NiagaraEditor.NiagaraExt_StackInputData_DynamicInput",
                 {"dynamicInputAsset": {"refPath": asset}})


def hlsl(expression):
    return value("/Script/NiagaraEditor.NiagaraExt_StackInputData_HlslExpression",
                 {"hlslExpression": expression})


def curve(keys):
    """A linear float curve data interface from (time, value) pairs."""
    data = {"Curve": {"keys": [{"interpMode": "RCIM_Linear", "tangentMode": "RCTM_Auto",
                                "tangentWeightMode": "RCTWM_WeightedNone", "time": t, "value": v,
                                "arriveTangent": 0, "arriveTangentWeight": 0, "leaveTangent": 0,
                                "leaveTangentWeight": 0} for t, v in keys],
                      "preInfinityExtrap": "RCCE_Constant", "postInfinityExtrap": "RCCE_Constant"}}
    return value("/Script/NiagaraEditor.NiagaraExt_StackInputData_DataInterface",
                 {"propertyValues": json.dumps(data)})


def window_curve(start, end, rate):
    """Spawn-rate keys (timeline fraction) that hold rate inside (start, end) seconds."""
    start, end = fraction(start), fraction(end)
    return [(0.0, 0.0), (start - 0.001, 0.0), (start, rate), (end, rate), (end + 0.001, 0.0), (1.0, 0.0)]


class EmitterEditor:
    """Edits one emitter's stack through the Niagara toolset."""

    def __init__(self, system, name):
        self.system, self.name = system, name

    def ref(self, script=None, module=None, inputs=None, renderer=None):
        ref = {"System": self.system, "EmitterName": self.name}
        if script:
            ref["ScriptName"] = script
        if module:
            ref["ModuleName"] = module
        if inputs:
            ref["InputNameStack"] = list(inputs)
        if renderer is not None:
            ref["RendererIndex"] = renderer
        return ref

    def set(self, script, module, inputs, data):
        label = f"{self.name}.{module}.{'/'.join(inputs)}"
        attempt(label, "SetStackInputData", StackInputRef=self.ref(script, module, inputs), InputData=data)

    def set_curve_input(self, script, module, name, keys, index_expression=None):
        self.set(script, module, [name], dynamic(FLOAT_FROM_CURVE))
        self.set(script, module, [name, "FloatCurve"], curve(keys))
        if index_expression:
            self.set(script, module, [name, "CurveIndex"], hlsl(index_expression))

    def add_module(self, script, asset):
        top = attempt(f"{self.name} add {asset}", "AddModule",
                      ModuleLocationRef=self.ref(script), ModuleAsset=asset)
        return top["returnValue"]["moduleName"] if top else None

    def remove_module(self, script, module):
        attempt(f"{self.name} remove {module}", "RemoveModule", ModuleToRemove=self.ref(script, module))

    def set_parameter(self, script, name, type_definition, default, expression):
        """Adds a SetParameters module that assigns name from an HLSL expression."""
        top = attempt(f"{self.name} set {name}", "AddSetParametersModule", ModuleLocationRef=self.ref(script),
                      Parameters=[{"variable": {"name": name, "type": type_definition}, "defaultValue": default}])
        if top:
            self.set(script, top["returnValue"]["moduleName"], [name], hlsl(expression))

    def renderer(self, changes):
        ref = self.ref(renderer=0)
        current = attempt(f"{self.name} renderer read", "GetRendererData", RendererRef=ref)
        if not current:
            return
        properties = json.loads(current["returnValue"]["propertyValues"])
        properties.update(changes)
        attempt(f"{self.name} renderer write", "SetRendererData", Renderer=ref,
                RendererData={"propertyValues": json.dumps(properties)})


EU, PS, PU = "EmitterUpdateScript", "ParticleSpawnScript", "ParticleUpdateScript"
LIFETIME_ENUM = "/Niagara/Enums/ENiagara_LifetimeMode.ENiagara_LifetimeMode"
COLOR_ENUM = "/Niagara/Enums/ENiagara_ColorInitializationMode.ENiagara_ColorInitializationMode"
SIZE_ENUM = "/Niagara/Enums/ENiagara_SizeScaleMode.ENiagara_SizeScaleMode"
SHAPE_ENUM = "/Niagara/Enums/Location/ENiagara_LocationShapes.ENiagara_LocationShapes"
VELOCITY_ENUM = "/Niagara/Enums/Utility/ENiagara_VelocityMode.ENiagara_VelocityMode"
ROTATION_ENUM = "/Niagara/Enums/ENiagara_SpriteRotationMode.ENiagara_SpriteRotationMode"
OFFSET_ENUM = "/Niagara/Enums/Transforms/ENiagara_OffsetMode.ENiagara_OffsetMode"
SPACE_ENUM = "/Script/Niagara.ENiagaraCoordinateSpace"


def set_common(e, spec, life, size_range, spawn_window, rate):
    """Spawn rate, lifetime, colour, size, and position shared by both emitter kinds."""
    e.set_curve_input(EU, "SpawnRate", "SpawnRate", window_curve(*spawn_window, rate), TIMELINE)
    e.set(PS, "InitializeParticle", ["Lifetime Mode"], enum(LIFETIME_ENUM, "NewEnumerator1"))
    e.set(PS, "InitializeParticle", ["Lifetime Min"], f32(life[0]))
    e.set(PS, "InitializeParticle", ["Lifetime Max"], f32(life[1]))
    e.set(PS, "InitializeParticle", ["Color Mode"], enum(COLOR_ENUM, "NewEnumerator1"))
    e.set(PS, "InitializeParticle", ["Color"], color(1.0, 1.0, 1.0))
    e.set(PS, "InitializeParticle", ["Sprite Size Mode"], enum(SIZE_ENUM, "NewEnumerator1"))
    e.set(PS, "InitializeParticle", ["Uniform Sprite Size Min"], f32(size_range[0]))
    e.set(PS, "InitializeParticle", ["Uniform Sprite Size Max"], f32(size_range[1]))
    e.set(PS, "ShapeLocation", ["Shape Primitive"], enum(SHAPE_ENUM, "NewEnumerator0"))
    e.set(PS, "ShapeLocation", ["Sphere Radius"], f32(0.01))
    # The offset is in the actor's local space, so it turns with the actor.
    e.set(PS, "ShapeLocation", ["Offset Mode"], enum(OFFSET_ENUM, "NewEnumerator0"))
    e.set(PS, "ShapeLocation", ["Offset"], vec3(*spec["offset"]))
    e.set(PS, "ShapeLocation", ["Offset Coordinate Space"], enum(SPACE_ENUM, "Local"))
    e.set(PU, "Drag", ["Drag"], f32(0.0))


def build_timeline_sprite(e, spec):
    """A still sprite whose sub-image, size, and alpha follow the timeline."""
    start = spec["frames"][0][0] - SPAWN_LEAD_SECONDS
    end = spec["frames"][-1][0]
    life = end - start  # the earliest particle lasts until the shape is gone
    set_common(e, spec, (life, life), (spec["size"], spec["size"]), (start, end), TIMELINE_SPRITE_RATE)
    # Upright: the template's default random rotation would tilt every copy differently.
    e.set(PS, "InitializeParticle", ["Sprite Rotation Mode"], enum(ROTATION_ENUM, "NewEnumerator3"))  # Unset
    e.set(PS, "AddVelocity", ["Velocity Mode"], enum(VELOCITY_ENUM, "NewEnumerator1"))
    e.set(PS, "AddVelocity", ["Velocity Speed"], f32(0.0))
    e.remove_module(PU, "GravityForce")
    e.remove_module(PU, "ScaleColor")
    e.set_parameter(PU, "Particles.SubImageIndex", FLOAT, f32(float(EMPTY)),
                    at_timeline(steps_expression(spec["frames"])))
    if "size_scale" in spec:
        scale = f"{number(spec['size'])} * ({ramp_expression(spec['size_scale'])})"
        e.set_parameter(PU, "Particles.SpriteSize", VECTOR2, vec2(spec["size"], spec["size"]),
                        at_timeline(f"float2(1.0, 1.0) * ({scale})"))
    if "alpha" in spec:
        e.set_parameter(PU, "Particles.Color", COLOR, color(1.0, 1.0, 1.0),
                        at_timeline(f"float4(1.0, 1.0, 1.0, {ramp_expression(spec['alpha'])})"))


def build_thrown(e, spec):
    """Ordinary particles thrown upward in a cone and pulled down by gravity."""
    set_common(e, spec, spec["life"], spec["size"], spec["window"], spec["rate"])
    e.set(PS, "InitializeParticle", ["Sprite Rotation Mode"], enum(ROTATION_ENUM, "NewEnumerator2"))
    e.set(PS, "AddVelocity", ["Velocity Mode"], enum(VELOCITY_ENUM, "NewEnumerator2"))
    e.set(PS, "AddVelocity", ["Cone Axis"], vec3(0.0, 0.0, 1.0))
    e.set(PS, "AddVelocity", ["Cone Angle"], f32(spec["cone"]))
    e.set(PS, "AddVelocity", ["Velocity Speed"], dynamic(RANDOM_RANGE_FLOAT))
    e.set(PS, "AddVelocity", ["Velocity Speed", "Minimum"], f32(spec["speed"][0]))
    e.set(PS, "AddVelocity", ["Velocity Speed", "Maximum"], f32(spec["speed"][1]))
    e.set(PU, "GravityForce", ["Gravity"], vec3(0.0, 0.0, -spec["gravity"]))
    e.set_curve_input(PU, "ScaleColor", "Scale Alpha", spec["alpha_curve"])
    module = e.add_module(PU, SPRITE_ROTATION_RATE)
    if module:
        e.set(PU, module, ["Rotation Rate"], f32(spec["spin"]))
    attempt(f"{e.name} sub-image", "AddSetParametersModule", ModuleLocationRef=e.ref(PS), Parameters=[{
        "variable": {"name": "Particles.SubImageIndex", "type": FLOAT}, "defaultValue": f32(float(spec["image"]))}])


def build_emitter(system, spec):
    name = spec["name"]
    if not attempt(f"add emitter {name}", "AddEmitter", System=system, TemplateEmitter=FOUNTAIN, EmitterName=name):
        return
    e = EmitterEditor(system, name)
    if spec.get("thrown"):
        build_thrown(e, spec)
    else:
        build_timeline_sprite(e, spec)
    changes = {"Material": {"refPath": spec["material"]}, "SubImageSize": {"x": SHEET_COLUMNS, "y": SHEET_ROWS},
               "bSubImageBlend": False}
    if "pivot" in spec:
        changes["PivotInUVSpace"] = {"x": spec["pivot"][0], "y": spec["pivot"][1]}
    e.renderer(changes)


def reset_user_variables(system):
    names = [{"name": n, "type": FLOAT} for n in USER_VARIABLES]
    attempt("remove user variables", "RemoveUserVariables", System=system, VariablesToRemove=names)
    attempt("add user variables", "AddUserVariables", System=system, VariablesToAdd=[
        {"name": n, "type": FLOAT, "defaultValue": f32(v), "description": d} for n, (v, d) in USER_VARIABLES.items()])


def emitter_names(system):
    summary = call("GetSystemSummary", System={"refPath": system})["returnValue"]
    return [emitter["emitterName"] for emitter in summary["emitters"]]


def build_system(asset_name, specs):
    path = f"{FOLDER}/{asset_name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        # Rebuild in place: deleting a system the level references crashes the
        # editor and would break the placed actors. A placeholder emitter keeps
        # the system from ever being empty while the emitters are replaced; a
        # system emptied and refilled saves without errors but never activates.
        system = unreal.load_asset(path).get_path_name()
        call("AddEmitter", System=system, TemplateEmitter=FOUNTAIN, EmitterName=REBUILD_PLACEHOLDER)
        for name in emitter_names(system):
            if name != REBUILD_PLACEHOLDER:
                call("RemoveEmitter", EmitterToRemove={"System": system, "EmitterName": name})
        placeholder = REBUILD_PLACEHOLDER
    else:
        system = call("CreateNiagaraSystem", AssetName=asset_name, AssetPath=FOLDER,
                      TemplateSystem=SCAFFOLD)["returnValue"]["refPath"]
        placeholder = SCAFFOLD_EMITTER
    reset_user_variables(system)
    for spec in specs:
        build_emitter(system, spec)
    attempt(f"{asset_name} remove {placeholder}", "RemoveEmitter",
            EmitterToRemove={"System": system, "EmitterName": placeholder})
    return system


def report():
    for error in ERRORS:
        unreal.log_error("VineWhip build: " + error)
    if ERRORS:
        unreal.log_error(f"VineWhip build: {len(ERRORS)} problems; see errors above")
    else:
        unreal.log_warning("VineWhip systems built, compiled, and saved with no errors")


def save_when_compiled(systems):
    """Saves each system once its compile settles; editor ticks drive the compile."""
    pending = dict.fromkeys(systems)
    busy = [False]  # saving ticks Slate, which would re-enter this callback

    def tick(_delta):
        if busy[0]:
            return
        busy[0] = True
        try:
            for system in list(pending):
                result = pending[system]
                if result is None:
                    pending[system] = unreal.ToolsetRegistry.execute_tool(
                        TOOLSET, "GetSystemCompileState", json.dumps({"System": system}))
                    continue
                if not result.is_complete:
                    continue
                del pending[system]
                state = json.loads(result.value)["returnValue"] if result.value else {}
                if result.error or state.get("bHasErrors"):
                    ERRORS.append(f"{system} compile: {result.error or state}")
                asset = unreal.load_asset(system)
                if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
                    ERRORS.append(f"{system} save failed")
            if not pending:
                unreal.unregister_slate_post_tick_callback(handle)
                report()
        finally:
            busy[0] = False

    handle = unreal.register_slate_post_tick_callback(tick)


def main():
    if "-run=pythonscript" in unreal.SystemLibrary.get_command_line().lower():
        raise RuntimeError("Run build_vine_whip_systems.py in the full editor; see the module docstring")
    systems = [build_system(asset_name, specs) for asset_name, specs in EMITTERS.items()]
    save_when_compiled(systems)


main()
