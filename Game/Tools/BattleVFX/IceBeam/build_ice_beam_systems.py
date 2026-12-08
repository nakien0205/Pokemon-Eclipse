"""Build NS_IceBeam and NS_IceBeamImpact (Unreal editor Python, full editor).

Both systems follow the project's move-effect contract (see Flamethrower):
every emitter's spawn rate reads a curve indexed by
frac((Engine.Time - User.StartTime) / User.LoopDuration), so the presenter's
StartTime/LoopDuration parameters drive one shared timeline and the editor
preview loops freely with StartTime = 0. Shapes come from T_IceBeam_Sheet via
M_IceBeam; each emitter picks one sub-image.

Rerunning rebuilds the listed emitters in place (the assets keep their
identity, so placed actors stay bound); manual edits to those emitters are lost.

NS_IceBeam sits at the attacker's mouth and is aimed (actor rotation, local
+X) at the target. NS_IceBeamImpact sits on the target. Edit the EMITTERS
tables to retune.

Run in the full editor (after build_ice_beam_material.py), e.g. Tools > Execute
Python Script, or UnrealEditor.exe <uproject> -ExecCmds="py <this file>". The
systems are saved only after Niagara finishes compiling them; a commandlet
cannot wait for that and would save stale system scripts that never activate.
"""
import json
import time

import unreal

FOLDER = "/Game/VFX/Moves/IceBeam"
MATERIAL = f"{FOLDER}/M_IceBeam.M_IceBeam"
SCAFFOLD = "/Game/VFX/Moves/Flamethrower/NS_FlamethrowerFlame.NS_FlamethrowerFlame"
SCAFFOLD_EMITTER = "FlameClouds"
FOUNTAIN = "/Niagara/DefaultAssets/Templates/Emitters/Fountain.Fountain"
SCALE_SPRITE_SIZE = "/Niagara/Modules/Update/Size/ScaleSpriteSize.ScaleSpriteSize"
SPRITE_ROTATION_RATE = "/Niagara/Modules/Update/Orientation/SpriteRotationRate.SpriteRotationRate"
FLOAT_FROM_CURVE = "/Niagara/DynamicInputs/ValueFromCurve/FloatFromCurve.FloatFromCurve"
RANDOM_RANGE_FLOAT = "/Niagara/DynamicInputs/UniformRange/V2/RandomRangeFloat.RandomRangeFloat"
TIMELINE = "frac((Engine.Time - User.StartTime) / User.LoopDuration)"
LOOP_SECONDS = 3.2
TOOLSET = "NiagaraToolsets.NiagaraToolset_System"

# Sheet sub-images (see generate_ice_beam_sheet.py).
STREAK, SHARD, SPARKLE, CRYSTAL = 0, 1, 2, 3

# Timeline windows are fractions of LoopDuration. The beam needs ~0.4 s to
# reach the target, so the impact starts ~0.12 after the beam.
# List order is emitter order. Keep each system's sparkle emitter first: in UE
# 5.8 a crystal emitter built as the first emitter of these systems runs as
# ExecutionState Disabled (no particles), while the same emitter later in the
# list runs normally. Draw order comes from each emitter's sort value instead.
EMITTERS = {
    "NS_IceBeam": [
        dict(name="Sparkles", image=SPARKLE, window=(0.14, 0.80), rate=46, life=(0.28, 0.46),
             size=(22, 36), color=(0.95, 1.0, 1.0), speed=(900, 2500), cone=7, radius=14, drag=0.5,
             spin=90, sort=3, size_curve=[(0, 0), (0.3, 1.2), (1, 0)]),
        dict(name="MuzzleCrystal", image=CRYSTAL, window=(0.03, 0.80), rate=22, life=(0.22, 0.3),
             size=(96, 130), color=(0.85, 0.95, 1.0), speed=(0, 20), cone=180, radius=4, drag=0,
             spin=200, size_curve=[(0, 0.35), (0.45, 1.1), (1, 0)]),
        dict(name="BeamOuter", image=STREAK, window=(0.12, 0.78), rate=80, life=(0.38, 0.40),
             size2=((120, 130), (140, 160)), color=(0.42, 0.68, 1.0), speed=(2560, 2640), cone=0.6,
             radius=6, drag=0, aligned=True, sort=0, alpha_curve=[(0, 1), (0.85, 1), (1, 0.45)]),
        dict(name="BeamStreaks", image=STREAK, window=(0.12, 0.78), rate=150, life=(0.38, 0.40),
             size2=((56, 96), (70, 124)), color=(1.0, 1.0, 1.0), speed=(2560, 2640), cone=0.4,
             radius=2, drag=0, aligned=True, sort=1, alpha_curve=[(0, 1), (0.85, 1), (1, 0.45)]),
        dict(name="IceShards", image=SHARD, window=(0.14, 0.78), rate=32, life=(0.44, 0.52),
             size2=((26, 44), (34, 60)), color=(0.9, 0.97, 1.0), speed=(1950, 2250), cone=5,
             radius=10, drag=0, aligned=True, sort=2, alpha_curve=[(0, 1), (0.8, 1), (1, 0.25)]),
    ],
    "NS_IceBeamImpact": [
        dict(name="ImpactSparkles", image=SPARKLE, window=(0.24, 0.86), rate=42, life=(0.2, 0.36),
             size=(22, 40), color=(1.0, 1.0, 1.0), speed=(0, 60), from_point=True, radius=70, drag=1,
             spin=120, sort=2, size_curve=[(0, 0), (0.3, 1.2), (1, 0)]),
        dict(name="FrostCrystals", image=CRYSTAL, window=(0.24, 0.86), rate=26, life=(0.45, 0.7),
             size=(46, 80), color=(0.9, 0.97, 1.0), speed=(120, 260), from_point=True, radius=40,
             drag=3, spin=160, sort=0, size_curve=[(0, 0.2), (0.35, 1.25), (1, 0)]),
        dict(name="ImpactShards", image=SHARD, window=(0.24, 0.80), rate=36, life=(0.3, 0.45),
             size2=((24, 40), (32, 56)), color=(0.85, 0.95, 1.0), speed=(500, 820), cone=55,
             radius=20, drag=4, aligned=True, sort=1, alpha_curve=[(0, 1), (0.7, 1), (1, 0.2)]),
    ],
}

USER_VARIABLES = {
    "User.LoopDuration": (LOOP_SECONDS, "Length in seconds of one Ice Beam timeline (charge, beam, fade). "
                          "Must match on NS_IceBeam and NS_IceBeamImpact; the presenter sets it to the binding duration."),
    "User.StartTime": (0.0, "World time (seconds) at which the effect timeline starts. "
                       "Leave 0 for a free-running editor preview."),
}

FLOAT = {"classStructOrEnum": {"refPath": "/Script/Niagara.NiagaraFloat"}}
ERRORS = []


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


def f32(number):
    return value("/Script/Niagara.NiagaraFloat", {"value": number})


def vec3(x, y, z):
    return value("/Script/CoreUObject.Vector3f", {"x": x, "y": y, "z": z})


def vec2(x, y):
    return value("/Script/CoreUObject.Vector2f", {"x": x, "y": y})


def color(r, g, b):
    return value("/Script/CoreUObject.LinearColor", {"r": r, "g": g, "b": b, "a": 1.0})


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

    def renderer(self, changes):
        ref = self.ref(renderer=0)
        current = attempt(f"{self.name} renderer read", "GetRendererData", RendererRef=ref)
        if not current:
            return
        properties = json.loads(current["returnValue"]["propertyValues"])
        properties.update(changes)
        attempt(f"{self.name} renderer write", "SetRendererData", Renderer=ref,
                RendererData={"propertyValues": json.dumps(properties)})


def build_emitter(system, spec):
    name = spec["name"]
    if not attempt(f"add emitter {name}", "AddEmitter", System=system, TemplateEmitter=FOUNTAIN, EmitterName=name):
        return
    e = EmitterEditor(system, name)
    EU, PS, PU = "EmitterUpdateScript", "ParticleSpawnScript", "ParticleUpdateScript"

    e.set_curve_input(EU, "SpawnRate", "SpawnRate", window_curve(*spec["window"], spec["rate"]), TIMELINE)

    e.set(PS, "InitializeParticle", ["Lifetime Mode"], enum("/Niagara/Enums/ENiagara_LifetimeMode.ENiagara_LifetimeMode", "NewEnumerator1"))
    e.set(PS, "InitializeParticle", ["Lifetime Min"], f32(spec["life"][0]))
    e.set(PS, "InitializeParticle", ["Lifetime Max"], f32(spec["life"][1]))
    e.set(PS, "InitializeParticle", ["Color Mode"], enum("/Niagara/Enums/ENiagara_ColorInitializationMode.ENiagara_ColorInitializationMode", "NewEnumerator1"))
    e.set(PS, "InitializeParticle", ["Color"], color(*spec["color"]))
    size_enum = "/Niagara/Enums/ENiagara_SizeScaleMode.ENiagara_SizeScaleMode"
    if "size2" in spec:
        (min_x, min_y), (max_x, max_y) = spec["size2"]
        e.set(PS, "InitializeParticle", ["Sprite Size Mode"], enum(size_enum, "NewEnumerator2"))
        e.set(PS, "InitializeParticle", ["Sprite Size Min"], vec2(min_x, min_y))
        e.set(PS, "InitializeParticle", ["Sprite Size Max"], vec2(max_x, max_y))
    else:
        e.set(PS, "InitializeParticle", ["Sprite Size Mode"], enum(size_enum, "NewEnumerator1"))
        e.set(PS, "InitializeParticle", ["Uniform Sprite Size Min"], f32(spec["size"][0]))
        e.set(PS, "InitializeParticle", ["Uniform Sprite Size Max"], f32(spec["size"][1]))
    if spec.get("spin"):
        e.set(PS, "InitializeParticle", ["Sprite Rotation Mode"], enum("/Niagara/Enums/ENiagara_SpriteRotationMode.ENiagara_SpriteRotationMode", "NewEnumerator2"))

    e.set(PS, "ShapeLocation", ["Shape Primitive"], enum("/Niagara/Enums/Location/ENiagara_LocationShapes.ENiagara_LocationShapes", "NewEnumerator0"))
    e.set(PS, "ShapeLocation", ["Sphere Radius"], f32(spec["radius"]))

    velocity_enum = "/Niagara/Enums/Utility/ENiagara_VelocityMode.ENiagara_VelocityMode"
    if spec.get("from_point"):
        e.set(PS, "AddVelocity", ["Velocity Mode"], enum(velocity_enum, "NewEnumerator1"))
    else:
        e.set(PS, "AddVelocity", ["Velocity Mode"], enum(velocity_enum, "NewEnumerator2"))
        e.set(PS, "AddVelocity", ["Cone Axis"], vec3(1, 0, 0))
        e.set(PS, "AddVelocity", ["Cone Angle"], f32(spec["cone"]))
    e.set(PS, "AddVelocity", ["Velocity Speed"], dynamic(RANDOM_RANGE_FLOAT))
    e.set(PS, "AddVelocity", ["Velocity Speed", "Minimum"], f32(spec["speed"][0]))
    e.set(PS, "AddVelocity", ["Velocity Speed", "Maximum"], f32(spec["speed"][1]))

    attempt(f"{name} remove gravity", "RemoveModule", ModuleToRemove=e.ref(PU, "GravityForce"))
    e.set(PU, "Drag", ["Drag"], f32(spec["drag"]))
    if "alpha_curve" in spec:
        e.set_curve_input(PU, "ScaleColor", "Scale Alpha", spec["alpha_curve"])
    if "size_curve" in spec:
        module = e.add_module(PU, SCALE_SPRITE_SIZE)
        if module:
            e.set(PU, module, ["Scale Sprite Size Mode"], enum("/Niagara/Enums/SpriteRenderer/ENiagara_ScaleSpriteSize.ENiagara_ScaleSpriteSize", "NewEnumerator1"))
            e.set(PU, module, ["Uniform Curve Sprite Scale"], curve(spec["size_curve"]))
            # Scale from the spawn size; the default (current size) compounds every frame.
            e.set(PU, module, ["Initial Sprite Size"],
                  linked("Particles.Initial.SpriteSize", "/Script/CoreUObject.Vector2f"))
    if spec.get("spin"):
        module = e.add_module(PU, SPRITE_ROTATION_RATE)
        if module:
            e.set(PU, module, ["Rotation Rate"], f32(spec["spin"]))

    attempt(f"{name} sub-image", "AddSetParametersModule", ModuleLocationRef=e.ref(PS), Parameters=[{
        "variable": {"name": "Particles.SubImageIndex", "type": FLOAT}, "defaultValue": f32(float(spec["image"]))}])
    changes = {"Material": {"refPath": MATERIAL}, "SubImageSize": {"x": 2, "y": 2}, "bSubImageBlend": False,
               "SortOrderHint": spec.get("sort", 0)}
    if spec.get("aligned"):
        changes["Alignment"] = "VelocityAligned"
    e.renderer(changes)


def reset_user_variables(system):
    names = [{"name": n, "type": FLOAT} for n in USER_VARIABLES]
    attempt("remove user variables", "RemoveUserVariables", System=system, VariablesToRemove=names)
    attempt("add user variables", "AddUserVariables", System=system, VariablesToAdd=[
        {"name": n, "type": FLOAT, "defaultValue": f32(v), "description": d} for n, (v, d) in USER_VARIABLES.items()])


def build_system(asset_name, specs):
    path = f"{FOLDER}/{asset_name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        # Rebuild in place: deleting a system the level references crashes the
        # editor and would break the placed actors.
        system = unreal.load_asset(path).get_path_name()
        for spec in specs:
            try:
                call("RemoveEmitter", EmitterToRemove={"System": system, "EmitterName": spec["name"]})
            except RuntimeError:
                pass  # emitter not present yet
        created = False
    else:
        system = call("CreateNiagaraSystem", AssetName=asset_name, AssetPath=FOLDER,
                      TemplateSystem=SCAFFOLD)["returnValue"]["refPath"]
        created = True
    reset_user_variables(system)
    for spec in specs:
        build_emitter(system, spec)
    if created:
        attempt(f"{asset_name} remove scaffold", "RemoveEmitter",
                EmitterToRemove={"System": system, "EmitterName": SCAFFOLD_EMITTER})
    return system


def report():
    for error in ERRORS:
        unreal.log_error("IceBeam build: " + error)
    if ERRORS:
        unreal.log_error(f"IceBeam build: {len(ERRORS)} problems; see errors above")
    else:
        unreal.log_warning("IceBeam systems built, compiled, and saved with no errors")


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
        raise RuntimeError("Run build_ice_beam_systems.py in the full editor; see the module docstring")
    systems = [build_system(asset_name, specs) for asset_name, specs in EMITTERS.items()]
    save_when_compiled(systems)


main()
