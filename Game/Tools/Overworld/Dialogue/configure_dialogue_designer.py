"""Assign real speech-box preview assets and editable text/layout properties."""
import json
from pathlib import Path
import unreal
from editor_toolset.toolsets.blueprint import BlueprintTools
from editor_toolset.toolsets.object import ObjectTools


ROOT = "/Game/UI/Overworld/Dialogue"
PATH = ROOT + "/WBP_NPCDialogue"
REGIONS = [(562, 105, 110), (534, 75, 60), (564, 125, 120)]
TAIL_REGIONS = [(724, 715, 828, 696, 723.5), (696, 724, 849, 667, 736), (726, 747, 854, 697, 768)]
SOURCE_SCALE = 450 / 1499
PREVIEW_INDEX = 2


def checked_set(obj, values):
    schema = json.loads(ObjectTools.list_properties(obj))
    values = {(name if name in schema else name[0].lower() + name[1:]): value for name, value in values.items()}
    unknown = set(values) - set(schema)
    if unknown:
        raise RuntimeError(f"Unknown properties on {obj}: {unknown}")
    ObjectTools.set_properties(obj, json.dumps(values))


def run():
    blueprint = unreal.load_asset(PATH)
    BlueprintTools.compile_blueprint(blueprint, warnings_as_errors=True)
    widgets = {name: unreal.find_object(None, PATH + ".WBP_NPCDialogue:WidgetTree." + name)
               for name in ("DialogueStack", "MeasuredBody", "BodyLayers", "FrameBody", "MessageText", "TailSize", "SpeakerTail")}
    cdo = BlueprintTools.get_default_object(blueprint)
    frame_brushes, tail_brushes = [], []
    tail_sizes, tail_offsets, tail_tips, tail_overlaps = [], [], [], []
    for index, (height, horizontal, vertical) in enumerate(REGIONS, 1):
        base = json.loads(ObjectTools.get_properties(widgets["FrameBody"], ["brush"]))["brush"]
        base["resourceObject"] = {"refPath": ROOT + f"/Materials/MI_Textbox_{index}_Body.MI_Textbox_{index}_Body"}
        base["drawAs"] = "Box"
        base["imageSize"] = {"x": 450, "y": height * SOURCE_SCALE}
        base["margin"] = {"left": horizontal / 1499, "right": horizontal / 1499,
                          "top": vertical / height, "bottom": vertical / height}
        frame_brushes.append(base)
        tail = json.loads(ObjectTools.get_properties(widgets["SpeakerTail"], ["brush"]))["brush"]
        tail["resourceObject"] = {"refPath": ROOT + f"/Materials/MI_Textbox_{index}_Tail.MI_Textbox_{index}_Tail"}
        tail["drawAs"] = "Image"
        baseline, left, right, top, tip_x = TAIL_REGIONS[index - 1]
        size = {"x": (right - left) * SOURCE_SCALE, "y": (808 - top) * SOURCE_SCALE}
        tail["imageSize"] = size
        tail_brushes.append(tail)
        tail_sizes.append(size)
        tail_offsets.append({"x": ((left + right) / 2 - 836.5) * SOURCE_SCALE, "y": 0})
        tail_tips.append({"x": (tip_x - 836.5) * SOURCE_SCALE, "y": 0})
        tail_overlaps.append((baseline - top) * SOURCE_SCALE)
    checked_set(cdo, {"FrameBrushes": frame_brushes, "TailBrushes": tail_brushes,
        "TextStyleTables": [{"refPath": ROOT + f"/Styles/DT_TextboxText_{i}.DT_TextboxText_{i}"} for i in (1, 2, 3)],
        "TailSizes": tail_sizes, "TailOffsets": tail_offsets, "TailTipOffsets": tail_tips, "TailOverlaps": tail_overlaps,
        "SpeakerWorldOffset": {"x": 0, "y": 0, "z": 90}})
    checked_set(widgets["FrameBody"], {"brush": frame_brushes[PREVIEW_INDEX]})
    checked_set(widgets["SpeakerTail"], {"brush": tail_brushes[PREVIEW_INDEX]})
    checked_set(widgets["MessageText"], {"textStyleSet": {"refPath": ROOT + "/Styles/DT_TextboxText_3.DT_TextboxText_3"},
        "text": "I was up late finishing some work. Now I can barely keep my eyes open.",
        "wrapTextAt": 420.0, "autoWrapText": False, "lineHeightPercentage": 1.15})
    checked_set(widgets["MeasuredBody"], {"widthOverride": 484.0, "heightOverride": 188.0,
        "bOverride_WidthOverride": True, "bOverride_HeightOverride": True})
    checked_set(widgets["TailSize"], {"widthOverride": tail_sizes[PREVIEW_INDEX]["x"], "heightOverride": tail_sizes[PREVIEW_INDEX]["y"],
        "bOverride_WidthOverride": True, "bOverride_HeightOverride": True})
    widgets["TailSize"].set_render_translation(unreal.Vector2D(tail_offsets[PREVIEW_INDEX]["x"], 0))
    for name in ("FrameBody", "MessageText"):
        slot = widgets[name].get_editor_property("slot")
        values = {"horizontalAlignment": "HAlign_Fill", "verticalAlignment": "VAlign_Fill"}
        if name == "MessageText":
            values["padding"] = {"left": 32, "right": 32, "top": 24, "bottom": 24}
        checked_set(slot, values)
    checked_set(widgets["TailSize"].get_editor_property("slot"), {
        "horizontalAlignment": "HAlign_Center", "verticalAlignment": "VAlign_Top",
        "padding": {"left": 0, "right": 0, "top": -tail_overlaps[PREVIEW_INDEX], "bottom": 0}})
    checked_set(cdo, {"visibility": "HitTestInvisible"})
    if "BodyPadding" in BlueprintTools.list_variables(blueprint):
        BlueprintTools.remove_variable(blueprint, "BodyPadding")
    BlueprintTools.compile_blueprint(blueprint, warnings_as_errors=True)
    if not unreal.EditorAssetLibrary.save_loaded_asset(blueprint, only_if_is_dirty=False):
        raise RuntimeError("Saving speech WBP failed")
    report = Path(unreal.Paths.project_dir()) / "../production/evidence/worker-dialogue-20261003/speech-designer.json"
    report.write_text(json.dumps({"preview": "variant 3 with first test message", "wrap_width": 420,
        "independent_widgets": list(widgets), "frame_brushes": frame_brushes,
        "tail_sizes": tail_sizes, "tail_offsets": tail_offsets,
        "tail_tip_offsets": tail_tips, "tail_overlaps": tail_overlaps}, indent=2))


run()
