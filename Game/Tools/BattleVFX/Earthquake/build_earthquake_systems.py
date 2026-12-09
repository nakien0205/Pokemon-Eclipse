"""Build Earthquake's Niagara systems (Unreal editor Python, full editor).

    NS_EarthquakeBackdrop  a black card behind the user for the User shot
                           (0-1.0 s); placed per side on that camera's line
                           of sight, beyond the user
    NS_Earthquake          on the user's feet: dust gathers, then the stomp
                           (shock ring on the ground, dust puffs) at 0.6 s
    NS_EarthquakeField     over the field: the cracked-earth layer, the crack
                           racing to the target with debris and dust, and the
                           impact under the target (ground burst, shock ring,
                           rock spikes, thrown rocks, dust burst, lingering
                           dust)

Every system follows the project's move-effect contract (see Vine Whip): each
emitter reads the timeline fraction
frac((Engine.Time - User.StartTime) / User.LoopDuration), so the presenter's
StartTime/LoopDuration drive one shared 4.5 s timeline and the editor preview
loops freely with StartTime = 0.

NS_Earthquake and NS_EarthquakeField stand on the floor at the user's feet,
turned so local +X points at the target, which sits at local
(USER_TO_TARGET, 0, 0). One asset serves both sides; only the actor's place
and turn differ. Their emitters simulate in local space, so ground sprites
turn with the actor.

Emitter kinds:
- Timeline sprites (default) never move; they show one sub-image whose size
  and alpha follow the timeline, and are hidden (size 0) outside their
  window. They keep spawning a few particles a second for the whole window,
  so a long frame cannot skip them.
- flat=True sprites lie on the ground (face up) instead of facing the camera.
- kind="particles" are ordinary particles: thrown in a cone, pulled by
  gravity, sized and faded over their life.

Every size, place, and speed is in world units (1 unit = 1 cm). Rerunning
rebuilds the systems in place (the assets keep their identity, so placed
actors stay bound); every emitter is replaced and manual edits are lost.
Edit the tables below to retune.

Run in the full editor (after build_earthquake_materials.py), e.g. Tools >
Execute Python Script, or UnrealEditor.exe <uproject> -ExecCmds="py <this
file>". The systems are saved only after Niagara finishes compiling them; a
commandlet cannot wait for that and would save stale system scripts that
never activate.
"""
import json
import time

import unreal

FOLDER = "/Game/VFX/Moves/Earthquake"
ROCK = f"{FOLDER}/M_Earthquake.M_Earthquake"
DUST = f"{FOLDER}/MI_EarthquakeDust.MI_EarthquakeDust"
IMPACT = f"{FOLDER}/MI_EarthquakeImpact.MI_EarthquakeImpact"
BACKDROP = f"{FOLDER}/MI_EarthquakeBackdrop.MI_EarthquakeBackdrop"
GROUND = f"{FOLDER}/M_EarthquakeGround.M_EarthquakeGround"
CRACK = f"{FOLDER}/M_EarthquakeCrack.M_EarthquakeCrack"
SCAFFOLD = "/Game/VFX/Moves/Flamethrower/NS_FlamethrowerFlame.NS_FlamethrowerFlame"
SCAFFOLD_EMITTER = "FlameClouds"
REBUILD_PLACEHOLDER = "RebuildPlaceholder"
FOUNTAIN = "/Niagara/DefaultAssets/Templates/Emitters/Fountain.Fountain"
SCALE_SPRITE_SIZE = "/Niagara/Modules/Update/Size/ScaleSpriteSize.ScaleSpriteSize"
SPRITE_ROTATION_RATE = "/Niagara/Modules/Update/Orientation/SpriteRotationRate.SpriteRotationRate"
FLOAT_FROM_CURVE = "/Niagara/DynamicInputs/ValueFromCurve/FloatFromCurve.FloatFromCurve"
RANDOM_RANGE_FLOAT = "/Niagara/DynamicInputs/UniformRange/V2/RandomRangeFloat.RandomRangeFloat"
TIMELINE = "frac((Engine.Time - User.StartTime) / User.LoopDuration)"
LOOP_SECONDS = 4.5
TOOLSET = "NiagaraToolsets.NiagaraToolset_System"

# Must match USER_TO_TARGET in place_earthquake_in_foundation.py: the distance
# on the floor from the user's card to the target's card.
USER_TO_TARGET = 1459.0

# T_Earthquake_Sheet sub-images (see generate_earthquake_textures.py).
SHEET = (4, 2)
DUST_PUFF, DUST_CLOUD, SHOCK_RING, ROCK_CHUNK, ROCK_SPIKE, DEBRIS, GROUND_BURST, SOLID = range(8)
SINGLE = (1, 1)  # T_Earthquake_Ground and T_Earthquake_Crack are one image each

# Heights of ground sprites above the floor (z = 0). The podiums under the
# Pokemon rise to z = 10, so sprites at a Pokemon's feet sit just above them;
# layers are stepped so they never fight over depth.
LAYER_Z, CRACK_Z, STOMP_Z, BURST_Z, IMPACT_RING_Z = 2.0, 4.0, 12.0, 14.0, 16.0

# The crack runs from the user (u = 3 px) to the target (u = 253 px) of its
# 256 x 64 texture.
CRACK_LENGTH = USER_TO_TARGET * 256.0 / 250.0
CRACK_SIZE = (CRACK_LENGTH, CRACK_LENGTH / 2.5)  # stretched across so the line reads in the wide shot
CRACK_SECONDS = (1.0, 2.0)  # the crack races from the user to the target
IMPACT_SECONDS = 2.0  # the impact under the target, the brightest moment
BOTTOM_PIVOT = (0.5, 1.0)
SPIKE_PIVOT = (0.5, 0.97)  # the spike's base in its cell


def fraction(seconds):
    return seconds / LOOP_SECONDS


def number(x):
    return f"{x:.5f}"


def crack_front(z):
    """HLSL offset: the point racing along the crack from the user to the target."""
    start, end = fraction(CRACK_SECONDS[0]), fraction(CRACK_SECONDS[1])
    return (f"float3({number(USER_TO_TARGET)} * saturate((F - {number(start)}) / {number(end - start)}), "
            f"0.0, {number(z)})")


EMITTERS = {
    "NS_EarthquakeBackdrop": [
        dict(name="Backdrop", material=BACKDROP, image=SOLID, window=(0.0, 0.98), size=3200, rate=120,
             offset=(0.0, 0.0, 0.0), local=False),
    ],
    "NS_Earthquake": [
        # 0-0.6 s: dust drifts in low from all sides and gathers at the feet.
        dict(name="GatherDust", kind="particles", material=DUST, image=DUST_PUFF, window=(0.0, 0.5),
             rate=40, life=(0.38, 0.48), size=(60, 95), ring=320, offset=(0.0, 0.0, 12.0),
             inward=(0.0, 0.0, 12.0, 640.0), size_curve=[(0, 0.6), (0.5, 1.0), (1, 0.25)],
             alpha_curve=[(0, 0), (0.15, 1), (0.8, 1), (1, 0)]),
        # 0.6 s: the stomp.
        dict(name="StompRing", material=IMPACT, image=SHOCK_RING, window=(0.6, 1.05), size=540, flat=True,
             size_scale=[(0.6, 0.35), (1.0, 1.7)], alpha=[(0.6, 1.0), (0.8, 1.0), (1.05, 0.2)],
             offset=(0.0, 0.0, STOMP_Z)),
        dict(name="StompPuffs", kind="particles", material=DUST, image=DUST_PUFF, window=(0.6, 0.66),
             rate=200, life=(0.5, 0.75), size=(95, 150), ring=70, offset=(0.0, 0.0, STOMP_Z), speed=(380, 560),
             cone=82, drag=3.0, size_curve=[(0, 0.5), (0.35, 1.1), (1, 1.2)],
             alpha_curve=[(0, 1), (0.6, 1), (1, 0)]),
    ],
    "NS_EarthquakeField": [
        # 1.0-2.0 s: debris and dust burst from the crack's racing front.
        dict(name="CrackDebris", kind="particles", material=ROCK, image=DEBRIS, window=CRACK_SECONDS,
             rate=45, life=(0.45, 0.65), size=(40, 62), offset=crack_front(8.0), speed=(380, 640),
             cone=25, gravity=2000, spin=300, alpha_curve=[(0, 1), (0.8, 1), (1, 0)]),
        dict(name="CrackDust", kind="particles", material=DUST, image=DUST_PUFF,
             window=(CRACK_SECONDS[0], CRACK_SECONDS[1] + 0.05), rate=14, life=(0.6, 0.9), size=(80, 120),
             offset=crack_front(6.0), speed=(60, 140), cone=45, drag=1.0,
             size_curve=[(0, 0.5), (0.3, 1.0), (1, 1.2)], alpha_curve=[(0, 1), (0.6, 1), (1, 0)]),
        # 1.0 s on: the cracked-earth layer over the field; fades from 3.8 s.
        dict(name="GroundLayer", material=GROUND, sheet=SINGLE, image=0, window=(1.0, LOOP_SECONDS),
             size=2300, flat=True, alpha=[(1.0, 0.0), (1.45, 1.0), (3.8, 1.0), (LOOP_SECONDS, 0.0)],
             offset=(USER_TO_TARGET / 2.0, 0.0, LAYER_Z)),
        # The crack grows from the user's end as its alpha rises.
        dict(name="Crack", material=CRACK, sheet=SINGLE, image=0, window=(1.0, LOOP_SECONDS),
             size2=CRACK_SIZE, flat=True,
             alpha=[(1.0, 0.0), (CRACK_SECONDS[1], 1.0), (3.8, 1.0), (LOOP_SECONDS, 0.0)],
             offset=(USER_TO_TARGET / 2.0, 0.0, CRACK_Z)),
        # 2.0 s: the impact under the target.
        dict(name="ImpactBurst", material=IMPACT, image=GROUND_BURST, window=(IMPACT_SECONDS, 2.9), size=1000,
             flat=True, size_scale=[(2.0, 0.4), (2.3, 1.25), (2.9, 1.4)],
             alpha=[(2.0, 1.0), (2.45, 1.0), (2.9, 0.15)], offset=(USER_TO_TARGET, 0.0, BURST_Z)),
        dict(name="ImpactRing", material=IMPACT, image=SHOCK_RING, window=(IMPACT_SECONDS, 2.6), size=700,
             flat=True, size_scale=[(2.0, 0.5), (2.6, 2.2)], alpha=[(2.0, 1.0), (2.6, 0.2)],
             offset=(USER_TO_TARGET, 0.0, IMPACT_RING_Z)),
        dict(name="RockSpikes", kind="particles", material=ROCK, image=ROCK_SPIKE,
             window=(IMPACT_SECONDS, 2.12), rate=75, life=(0.75, 0.95), size=(220, 320), ring=280,
             offset=(USER_TO_TARGET, 0.0, 6.0), pivot=SPIKE_PIVOT,
             size_curve=[(0, 0.05), (0.1, 1.15), (0.18, 1.0), (0.7, 1.0), (1, 0)]),
        dict(name="ImpactRocks", kind="particles", material=ROCK, image=ROCK_CHUNK,
             window=(IMPACT_SECONDS, 2.15), rate=130, life=(1.1, 1.5), size=(70, 120), radius=80,
             offset=(USER_TO_TARGET, 0.0, 40.0), speed=(750, 1150), cone=32, gravity=2100, spin=280,
             alpha_curve=[(0, 1), (0.85, 1), (1, 0)]),
        dict(name="DustBurst", kind="particles", material=DUST, image=DUST_CLOUD,
             window=(IMPACT_SECONDS, 2.2), rate=70, life=(1.3, 1.8), size=(230, 360), ring=140,
             offset=(USER_TO_TARGET, 0.0, STOMP_Z), speed=(220, 420), cone=80, drag=2.2, gravity=-60,
             size_curve=[(0, 0.35), (0.25, 1.0), (1, 1.25)], alpha_curve=[(0, 1), (0.65, 1), (1, 0)]),
        # 2.3-4.5 s: dust lingers around the target while the rocks fall back.
        dict(name="LingeringDust", kind="particles", material=DUST, image=DUST_CLOUD, window=(2.3, 3.6),
             rate=9, life=(1.2, 1.6), size=(260, 400), ring=320, offset=(USER_TO_TARGET, 0.0, CRACK_Z),
             speed=(20, 60), cone=60, drag=0.5, gravity=-40,
             size_curve=[(0, 0.6), (0.4, 1.0), (1, 1.15)], alpha_curve=[(0, 0), (0.25, 1), (0.7, 1), (1, 0)]),
    ],
}

TIMELINE_SPRITE_RATE = 12  # particles per second while a timeline sprite is visible
SPAWN_LEAD_SECONDS = 0.02  # timeline sprites start spawning this long before they appear

USER_VARIABLES = {
    "User.LoopDuration": (LOOP_SECONDS, "Length in seconds of one Earthquake timeline. Must match on every "
                          "Earthquake system; the presenter sets it to the binding duration."),
    "User.StartTime": (0.0, "World time (seconds) at which the effect timeline starts. "
                       "Leave 0 for a free-running editor preview."),
}

FLOAT = {"classStructOrEnum": {"refPath": "/Script/Niagara.NiagaraFloat"}}
VECTOR = {"classStructOrEnum": {"refPath": "/Script/CoreUObject.Vector3f"}}
VECTOR2 = {"classStructOrEnum": {"refPath": "/Script/CoreUObject.Vector2f"}}
COLOR = {"classStructOrEnum": {"refPath": "/Script/CoreUObject.LinearColor"}}
ERRORS = []


def ramp_expression(keys):
    """HLSL: (seconds, value) keys interpolated linearly at timeline fraction F, held at both ends."""
    terms = [number(keys[0][1])]
    for (t0, v0), (t1, v1) in zip(keys, keys[1:]):
        span = fraction(t1) - fraction(t0)
        terms.append(f"{number(v1 - v0)} * saturate((F - {number(fraction(t0))}) / {number(span)})")
    return " + ".join(terms)


def gate_expression(window):
    """HLSL: 1 while timeline fraction F is inside the (start, end) window in seconds, else 0."""
    start, end = window
    gate = f"(1.0 - step({number(fraction(end))}, F))" if end < LOOP_SECONDS else "1.0"
    if start > 0.0:
        gate = f"step({number(fraction(start))}, F) * {gate}"
    return gate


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


def linked(name, struct):
    return value("/Script/NiagaraEditor.NiagaraExt_StackInputData_Linked",
                 {"linkedVariable": {"name": name, "type": {"classStructOrEnum": {"refPath": struct}}}})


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
    start, end = max(fraction(start), 0.0), min(fraction(end), 1.0)
    keys = [(0.0, 0.0), (start - 0.001, 0.0)] if start > 0.001 else []
    keys += [(start, rate), (end, rate)]
    if end < 0.999:
        keys += [(end + 0.001, 0.0), (1.0, 0.0)]
    return keys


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

    def set_parameter(self, script, name, type_definition, default, expression=None):
        """Adds a SetParameters module that assigns name: a constant, or an HLSL expression."""
        top = attempt(f"{self.name} set {name}", "AddSetParametersModule", ModuleLocationRef=self.ref(script),
                      Parameters=[{"variable": {"name": name, "type": type_definition}, "defaultValue": default}])
        if top and expression:
            self.set(script, top["returnValue"]["moduleName"], [name], hlsl(expression))

    def update_properties(self, label, read_tool, read_key, write_tool, write_key, data_key, changes, ref):
        current = attempt(f"{self.name} {label} read", read_tool, **{read_key: ref})
        if not current:
            return
        properties = json.loads(current["returnValue"]["propertyValues"])
        properties.update(changes)
        attempt(f"{self.name} {label} write", write_tool,
                **{write_key: ref, data_key: {"propertyValues": json.dumps(properties)}})

    def renderer(self, changes):
        self.update_properties("renderer", "GetRendererData", "RendererRef", "SetRendererData", "Renderer",
                               "RendererData", changes, self.ref(renderer=0))

    def emitter(self, changes):
        self.update_properties("emitter", "GetEmitterData", "EmitterRef", "SetEmitterData", "Emitter",
                               "EmitterData", changes, self.ref())


EU, PS, PU = "EmitterUpdateScript", "ParticleSpawnScript", "ParticleUpdateScript"
LIFETIME_ENUM = "/Niagara/Enums/ENiagara_LifetimeMode.ENiagara_LifetimeMode"
COLOR_ENUM = "/Niagara/Enums/ENiagara_ColorInitializationMode.ENiagara_ColorInitializationMode"
SIZE_ENUM = "/Niagara/Enums/ENiagara_SizeScaleMode.ENiagara_SizeScaleMode"
SHAPE_ENUM = "/Niagara/Enums/Location/ENiagara_LocationShapes.ENiagara_LocationShapes"
VELOCITY_ENUM = "/Niagara/Enums/Utility/ENiagara_VelocityMode.ENiagara_VelocityMode"
ROTATION_ENUM = "/Niagara/Enums/ENiagara_SpriteRotationMode.ENiagara_SpriteRotationMode"
OFFSET_ENUM = "/Niagara/Enums/Transforms/ENiagara_OffsetMode.ENiagara_OffsetMode"
SCALE_SIZE_ENUM = "/Niagara/Enums/SpriteRenderer/ENiagara_ScaleSpriteSize.ENiagara_ScaleSpriteSize"
SPACE_ENUM = "/Script/Niagara.ENiagaraCoordinateSpace"
SPHERE, RING = "NewEnumerator0", "NewEnumerator4"
VELOCITY_LINEAR, VELOCITY_CONE = "NewEnumerator0", "NewEnumerator2"
ROTATION_RANDOM, ROTATION_UNSET = "NewEnumerator2", "NewEnumerator3"


def set_common(e, spec, life, spawn_window, rate):
    """Spawn rate, lifetime, colour, rotation, and position shared by both emitter kinds."""
    e.set_curve_input(EU, "SpawnRate", "SpawnRate", window_curve(*spawn_window, rate), TIMELINE)
    e.set(PS, "InitializeParticle", ["Lifetime Mode"], enum(LIFETIME_ENUM, "NewEnumerator1"))
    e.set(PS, "InitializeParticle", ["Lifetime Min"], f32(life[0]))
    e.set(PS, "InitializeParticle", ["Lifetime Max"], f32(life[1]))
    e.set(PS, "InitializeParticle", ["Color Mode"], enum(COLOR_ENUM, "NewEnumerator1"))
    e.set(PS, "InitializeParticle", ["Color"], color(1.0, 1.0, 1.0))
    # Spinning sprites start at a random angle; the rest stand upright.
    rotation = ROTATION_RANDOM if spec.get("spin") else ROTATION_UNSET
    e.set(PS, "InitializeParticle", ["Sprite Rotation Mode"], enum(ROTATION_ENUM, rotation))
    if "ring" in spec:
        e.set(PS, "ShapeLocation", ["Shape Primitive"], enum(SHAPE_ENUM, RING))
        e.set(PS, "ShapeLocation", ["Ring Radius"], f32(spec["ring"]))
    else:
        e.set(PS, "ShapeLocation", ["Shape Primitive"], enum(SHAPE_ENUM, SPHERE))
        e.set(PS, "ShapeLocation", ["Sphere Radius"], f32(spec.get("radius", 0.01)))
    # The offset is in the actor's local space, so it turns with the actor.
    e.set(PS, "ShapeLocation", ["Offset Mode"], enum(OFFSET_ENUM, "NewEnumerator0"))
    offset = spec["offset"]
    e.set(PS, "ShapeLocation", ["Offset"], hlsl(at_timeline(offset)) if isinstance(offset, str) else vec3(*offset))
    e.set(PS, "ShapeLocation", ["Offset Coordinate Space"], enum(SPACE_ENUM, "Local"))


def build_timeline_sprite(e, spec):
    """A still sprite whose size and alpha follow the timeline; size 0 outside its window."""
    start, end = spec["window"]
    spawn_start = max(start - SPAWN_LEAD_SECONDS, 0.0)
    life = end - spawn_start  # the earliest particle lasts until the window closes
    set_common(e, spec, (life, life), (spawn_start, end), spec.get("rate", TIMELINE_SPRITE_RATE))
    size_x, size_y = spec.get("size2", (spec.get("size"), spec.get("size")))
    e.set(PS, "InitializeParticle", ["Sprite Size Mode"], enum(SIZE_ENUM, "NewEnumerator2"))
    e.set(PS, "InitializeParticle", ["Sprite Size Min"], vec2(size_x, size_y))
    e.set(PS, "InitializeParticle", ["Sprite Size Max"], vec2(size_x, size_y))
    e.set(PS, "AddVelocity", ["Velocity Mode"], enum(VELOCITY_ENUM, VELOCITY_LINEAR))
    e.set(PS, "AddVelocity", ["Velocity"], vec3(0.0, 0.0, 0.0))
    e.remove_module(PU, "GravityForce")
    e.remove_module(PU, "ScaleColor")
    scale = ramp_expression(spec["size_scale"]) if "size_scale" in spec else "1.0"
    e.set_parameter(PU, "Particles.SpriteSize", VECTOR2, vec2(size_x, size_y), at_timeline(
        f"float2({number(size_x)}, {number(size_y)}) * ({scale}) * {gate_expression(spec['window'])}"))
    if "alpha" in spec:
        e.set_parameter(PU, "Particles.Color", COLOR, color(1.0, 1.0, 1.0),
                        at_timeline(f"float4(1.0, 1.0, 1.0, {ramp_expression(spec['alpha'])})"))


def build_particles(e, spec):
    """Ordinary particles: thrown in a cone (or drawn inward), sized and faded over their life."""
    set_common(e, spec, spec["life"], spec["window"], spec["rate"])
    e.set(PS, "InitializeParticle", ["Sprite Size Mode"], enum(SIZE_ENUM, "NewEnumerator1"))
    e.set(PS, "InitializeParticle", ["Uniform Sprite Size Min"], f32(spec["size"][0]))
    e.set(PS, "InitializeParticle", ["Uniform Sprite Size Max"], f32(spec["size"][1]))
    if "speed" in spec:
        e.set(PS, "AddVelocity", ["Velocity Mode"], enum(VELOCITY_ENUM, VELOCITY_CONE))
        e.set(PS, "AddVelocity", ["Cone Axis"], vec3(0.0, 0.0, 1.0))
        e.set(PS, "AddVelocity", ["Cone Angle"], f32(spec["cone"]))
        e.set(PS, "AddVelocity", ["Velocity Speed"], dynamic(RANDOM_RANGE_FLOAT))
        e.set(PS, "AddVelocity", ["Velocity Speed", "Minimum"], f32(spec["speed"][0]))
        e.set(PS, "AddVelocity", ["Velocity Speed", "Maximum"], f32(spec["speed"][1]))
    else:
        e.set(PS, "AddVelocity", ["Velocity Mode"], enum(VELOCITY_ENUM, VELOCITY_LINEAR))
        e.set(PS, "AddVelocity", ["Velocity"], vec3(0.0, 0.0, 0.0))
    if "inward" in spec:
        # Straight at a local point (x, y, z) at a fixed speed.
        x, y, z, speed = spec["inward"]
        e.set_parameter(PS, "Particles.Velocity", VECTOR, vec3(0.0, 0.0, 0.0),
                        f"normalize(float3({number(x)}, {number(y)}, {number(z)}) - Particles.Position)"
                        f" * {number(speed)}")
    if spec.get("gravity"):
        e.set(PU, "GravityForce", ["Gravity"], vec3(0.0, 0.0, -spec["gravity"]))
    else:
        e.remove_module(PU, "GravityForce")
    e.set(PU, "Drag", ["Drag"], f32(spec.get("drag", 0.0)))
    if "alpha_curve" in spec:
        e.set_curve_input(PU, "ScaleColor", "Scale Alpha", spec["alpha_curve"])
    else:
        e.remove_module(PU, "ScaleColor")
    if "size_curve" in spec:
        module = e.add_module(PU, SCALE_SPRITE_SIZE)
        if module:
            e.set(PU, module, ["Scale Sprite Size Mode"], enum(SCALE_SIZE_ENUM, "NewEnumerator1"))
            e.set(PU, module, ["Uniform Curve Sprite Scale"], curve(spec["size_curve"]))
            # Scale from the spawn size; the default (current size) compounds every frame.
            e.set(PU, module, ["Initial Sprite Size"],
                  linked("Particles.Initial.SpriteSize", "/Script/CoreUObject.Vector2f"))
    if spec.get("spin"):
        module = e.add_module(PU, SPRITE_ROTATION_RATE)
        if module:
            e.set(PU, module, ["Rotation Rate"], f32(spec["spin"]))


def build_emitter(system, spec):
    name = spec["name"]
    if not attempt(f"add emitter {name}", "AddEmitter", System=system, TemplateEmitter=FOUNTAIN, EmitterName=name):
        return
    e = EmitterEditor(system, name)
    if spec.get("local", True):
        e.emitter({"bLocalSpace": True})
    if spec.get("kind") == "particles":
        build_particles(e, spec)
    else:
        build_timeline_sprite(e, spec)
    e.set_parameter(PS, "Particles.SubImageIndex", FLOAT, f32(float(spec["image"])))
    columns, rows = spec.get("sheet", SHEET)
    changes = {"Material": {"refPath": spec["material"]}, "SubImageSize": {"x": columns, "y": rows},
               "bSubImageBlend": False}
    if spec.get("flat"):
        # Lie on the ground: face up, the texture's U along local +X (toward the target);
        # that needs the texture's top toward local -Y (checked in editor captures).
        e.set_parameter(PS, "Particles.SpriteFacing", VECTOR, vec3(0.0, 0.0, 1.0))
        e.set_parameter(PS, "Particles.SpriteAlignment", VECTOR, vec3(0.0, -1.0, 0.0))
        changes.update(FacingMode="CustomFacingVector", Alignment="CustomAlignment")
    else:
        # Upright particles (dust, spikes) stand on their base so the floor never cuts them;
        # spinning ones (rocks, debris) turn about their centre.
        upright = spec.get("kind") == "particles" and not spec.get("spin")
        pivot = spec.get("pivot", BOTTOM_PIVOT if upright else None)
        if pivot:
            changes["PivotInUVSpace"] = {"x": pivot[0], "y": pivot[1]}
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
        unreal.log_error("Earthquake build: " + error)
    if ERRORS:
        unreal.log_error(f"Earthquake build: {len(ERRORS)} problems; see errors above")
    else:
        unreal.log_warning("Earthquake systems built, compiled, and saved with no errors")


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
        raise RuntimeError("Run build_earthquake_systems.py in the full editor; see the module docstring")
    systems = [build_system(asset_name, specs) for asset_name, specs in EMITTERS.items()]
    save_when_compiled(systems)


main()
