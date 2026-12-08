"""Editor-side script: build or verify one character's Paper2D sprites and flipbooks.

Runs inside Unreal MCP execute_tool_script with the character's manifest
(`<NAME>_sheet.json`) supplied as DATA; use import_character.py to launch it.
Works for any character: every name and path comes from the manifest.

Asset layout under the manifest's Unreal root:
    Textures/T_<NAME>_Overworld     the imported sheet (must already exist)
    Sprites/S_<frame>               one per frame
    Flipbooks/FB_<clip>             one per clip, plus FB_<NAME>_<View>_Idle

With DATA["verify_only"] set, nothing is written: existing assets are compared
with the manifest and every difference is returned.
"""
import json

# New sprites and flipbooks start as copies of these existing Paper2D assets,
# because the available tools cannot create either type from nothing. Every
# setting that matters is then overwritten from the manifest.
SPRITE_TEMPLATE = "/Game/Art/trainer/idle/front_Sprite"
FLIPBOOK_TEMPLATE = "/Game/Art/trainer/front/front_walk"
IDLE_FPS = 7
TEXTURE_SETTINGS = {"filter": "TF_Nearest", "mipGenSettings": "TMGS_NoMipmaps",
                    "compressionSettings": "TC_EditorIcon",
                    "lODGroup": "TEXTUREGROUP_Pixels2D", "neverStream": True}

ASSET = "editor_toolset.toolsets.asset.AssetTools."
OBJECT = "editor_toolset.toolsets.object.ObjectTools."


def call(tool, **arguments):
    return execute_tool(tool, json.dumps(arguments))["returnValue"]


def ref(path):
    return {"refPath": path + "." + path.rsplit("/", 1)[1]}


def exists(path):
    return call(ASSET + "exists", path=path)


def set_values(path, values):
    assert call(OBJECT + "set_properties", instance=ref(path), values=json.dumps(values)), path


def get_values(path, names):
    return json.loads(call(OBJECT + "get_properties", instance=ref(path), properties=names))


def same(actual, expected):
    """Compare a read-back value with an expected one, tolerating float rounding."""
    if isinstance(expected, dict):
        return isinstance(actual, dict) and all(same(actual.get(k), v) for k, v in expected.items())
    if isinstance(expected, list):
        return isinstance(actual, list) and len(actual) == len(expected) and \
            all(same(a, e) for a, e in zip(actual, expected))
    if isinstance(expected, float) or isinstance(actual, float):
        return abs(float(actual) - float(expected)) < 1e-6
    return actual == expected


def expected_assets():
    """Return (texture path, {sprite path: values}, {flipbook path: values}) from DATA."""
    name, root, cell = DATA["name"], DATA["unreal"]["root"], DATA["cell"]
    assert root and DATA["unreal"]["pixels_per_unit"] > 0, \
        "definition needs UNREAL_ROOT and PIXELS_PER_UNIT"
    texture = root + "/Textures/T_" + name + "_Overworld"
    sprite_path = {frame: root + "/Sprites/S_" + frame for frame in DATA["frames"]}
    sprites = {}
    for index, frame in enumerate(DATA["frames"]):
        sprites[sprite_path[frame]] = {
            # A copied template records its own texture size, which Paper2D
            # would use to rescale the sprite. Record the real sheet size.
            "sourceTextureDimension": {"x": len(DATA["frames"]) * cell, "y": cell},
            "sourceTexture": ref(texture),
            "sourceUV": {"x": index * cell, "y": 0},
            "sourceDimension": {"x": cell, "y": cell},
            "pixelsPerUnrealUnit": DATA["unreal"]["pixels_per_unit"],
            "pivotMode": "Custom",
            "customPivotPoint": {"x": index * cell + cell / 2, "y": DATA["sole_row"]},
            "spriteCollisionDomain": "None"}
    clips = dict(DATA["clips"])
    for view, idle in DATA["idles"].items():
        if idle in sprite_path:
            clips[idle] = {"frames": [idle], "fps": IDLE_FPS}
    flipbooks = {}
    for clip_name, clip in clips.items():
        runs = clip.get("runs", [1] * len(clip["frames"]))
        flipbooks[root + "/Flipbooks/FB_" + clip_name] = {
            "framesPerSecond": clip["fps"],
            "keyFrames": [{"sprite": ref(sprite_path[frame]), "frameRun": run}
                          for frame, run in zip(clip["frames"], runs)]}
    return texture, sprites, flipbooks


def differences(path, expected):
    if not exists(path):
        return [path + ": missing"]
    actual = get_values(path, list(expected))
    return [path + ": " + key for key, value in expected.items() if not same(actual.get(key), value)]


def write_flipbook(path, values):
    # The property tool rejects resizing and editing an array in one call, so
    # match the length first and write the final values second.
    keys = values["keyFrames"]
    current = get_values(path, ["keyFrames"])["keyFrames"]
    if len(current) != len(keys):
        set_values(path, {"keyFrames": current[:len(keys)] + keys[len(current):]})
    set_values(path, values)


def run():
    texture, sprites, flipbooks = expected_assets()
    assert exists(texture), texture + " is not imported yet"
    if not DATA.get("verify_only"):
        set_values(texture, TEXTURE_SETTINGS)
        for path, values in sprites.items():
            if not exists(path):
                call(ASSET + "duplicate", path=SPRITE_TEMPLATE, new_path=path)
            set_values(path, {"sourceTextureDimension": values["sourceTextureDimension"]})
            set_values(path, values)
        for path, values in flipbooks.items():
            if not exists(path):
                call(ASSET + "duplicate", path=FLIPBOOK_TEMPLATE, new_path=path)
            write_flipbook(path, values)
        call(ASSET + "save_assets", asset_paths=[texture] + list(sprites) + list(flipbooks))
    mismatches = differences(texture, TEXTURE_SETTINGS)
    for path, values in list(sprites.items()) + list(flipbooks.items()):
        mismatches += differences(path, values)
    paths = [texture] + list(sprites) + list(flipbooks)
    dirty = [path for path in paths if exists(path) and call(ASSET + "is_dirty", asset_path=path)]
    return {"character": DATA["name"], "verify_only": bool(DATA.get("verify_only")),
            "sprites": len(sprites), "flipbooks": len(flipbooks),
            "mismatches": mismatches, "dirty": dirty}
