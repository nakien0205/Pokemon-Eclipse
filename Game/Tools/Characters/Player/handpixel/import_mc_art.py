"""Build the hand-authored MC's Paper2D sprites and flipbooks from MC_sheet.png.

Run through Unreal MCP execute_tool_script with out/MC_sheet.json supplied as
DATA (see Game/Tools/Environment/StartTown/editor_rpc.py --script/--data).
The sheet texture must already be imported as T_MC_Overworld. Existing
destination assets are reused, so the script can be rerun after a redraw.
Does not touch BP_Trainer, its art, or any level.
"""
import json

ROOT = "/Game/Art/Characters/MC"
TEXTURE = ROOT + "/Textures/T_MC_Overworld"
SPRITE_TEMPLATE = "/Game/Art/trainer/idle/front_Sprite"
FLIPBOOK_TEMPLATE = "/Game/Art/trainer/front/front_walk"
# Front idle is 25 px tall; the old MC drew 843 px at 1 px per unit. Both use
# the Blueprint's 0.16 sprite scale, so this keeps the same on-screen height.
PIXELS_PER_UNIT = 25.0 / 843.0
IDLE_FPS = 7

ASSET = "editor_toolset.toolsets.asset.AssetTools."
OBJECT = "editor_toolset.toolsets.object.ObjectTools."


def call(tool, **arguments):
    return execute_tool(tool, json.dumps(arguments))["returnValue"]


def ref(path):
    return {"refPath": path + "." + path.rsplit("/", 1)[1]}


def ensure_copy(template, path):
    if not call(ASSET + "exists", path=path):
        call(ASSET + "duplicate", path=template, new_path=path)


def set_values(path, values):
    assert call(OBJECT + "set_properties", instance=ref(path), values=json.dumps(values)), path


def get_values(path, names):
    return json.loads(call(OBJECT + "get_properties", instance=ref(path), properties=names))


def run():
    cell = DATA["cell"]
    set_values(TEXTURE, {"filter": "TF_Nearest", "mipGenSettings": "TMGS_NoMipmaps",
                         "compressionSettings": "TC_EditorIcon",
                         "lODGroup": "TEXTUREGROUP_Pixels2D", "neverStream": True})
    sprites = {}
    for index, name in enumerate(DATA["frames"]):
        path = ROOT + "/Sprites/S_" + name
        ensure_copy(SPRITE_TEMPLATE, path)
        # The copied template still records its old 1254 px texture size, which
        # Paper2D would use to rescale the sprite. Record the real sheet size.
        set_values(path, {"sourceTextureDimension": {"x": len(DATA["frames"]) * cell, "y": cell}})
        set_values(path, {"sourceTexture": ref(TEXTURE),
                          "sourceUV": {"x": index * cell, "y": 0},
                          "sourceDimension": {"x": cell, "y": cell},
                          "pixelsPerUnrealUnit": PIXELS_PER_UNIT,
                          "pivotMode": "Custom",
                          "customPivotPoint": {"x": index * cell + cell / 2, "y": DATA["sole_row"]},
                          "spriteCollisionDomain": "None"})
        sprites[name] = path
    clips = dict(DATA["clips"])
    for view in ("Front", "Back", "Left"):
        clips["MC_%s_Idle" % view] = {"frames": ["MC_%s_Idle" % view], "fps": IDLE_FPS}
    flipbooks = {}
    for name, clip in clips.items():
        path = ROOT + "/Flipbooks/FB_" + name
        ensure_copy(FLIPBOOK_TEMPLATE, path)
        keys = [{"sprite": ref(sprites[frame]), "frameRun": 1} for frame in clip["frames"]]
        # The property tool rejects resizing and editing an array in one call,
        # so match the length first and write the final values second.
        current = get_values(path, ["keyFrames"])["keyFrames"]
        if len(current) != len(keys):
            set_values(path, {"keyFrames": current[:len(keys)] + keys[len(current):]})
        set_values(path, {"framesPerSecond": clip["fps"], "keyFrames": keys})
        saved = get_values(path, ["framesPerSecond", "keyFrames"])
        assert saved["framesPerSecond"] == clip["fps"], name
        assert [k["sprite"]["refPath"] for k in saved["keyFrames"]] == \
            [ref(sprites[frame])["refPath"] for frame in clip["frames"]], name
        flipbooks[name] = path
    paths = [TEXTURE] + list(sprites.values()) + list(flipbooks.values())
    call(ASSET + "save_assets", asset_paths=paths)
    dirty = [p for p in paths if call(ASSET + "is_dirty", asset_path=p)]
    first = get_values(sprites[DATA["frames"][1]], ["sourceUV", "sourceDimension", "sourceTexture",
                                                    "pivotMode", "customPivotPoint", "pixelsPerUnrealUnit",
                                                    "sourceTextureDimension"])
    return {"sprites": len(sprites), "flipbooks": sorted(flipbooks), "dirty_after_save": dirty,
            "sample_sprite": first}
