"""Each checker rule passes a sound character and fails the one flaw it guards.

Run from the repository root:
    python -m unittest discover -s Game/Tools/Characters/SpritePipeline/tests
"""
import copy
from pathlib import Path
import sys
import types
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from sprite_checks import ERROR, WARN, check_character
from sprite_model import VIEWS, character_from_module
import sprite_render

PALETTE = {".": (0, 0, 0, 0), "K": (40, 40, 40, 255), "A": (200, 60, 60, 255),
           "B": (60, 60, 200, 255)}
# A sound 5x6 figure: two locked head rows, then a body that the step redraws.
IDLE = [".KKK.",
        "KAAAK",
        "KAAAK",
        "KBBBK",
        "KBKBK",
        "KK.KK"]
STEP = [".KKK.",
        "KAAAK",
        "KAAAK",
        "KBBBK",
        "KKBBK",
        ".KKKK"]


def sound_module():
    """Return a definition module that passes every rule."""
    module = types.SimpleNamespace()
    module.NAME = "T"
    module.CANVAS = 8
    module.SOLE_ROW = 7
    module.PALETTE = dict(PALETTE)
    module.OUTLINE_KEYS = "K"
    module.HEAD_LOCK_ROWS = {view: 2 for view in VIEWS}
    module.FRAMES = {}
    module.CLIPS = {}
    for view in VIEWS:
        module.FRAMES[f"T_{view}_Idle"] = list(IDLE)
        module.FRAMES[f"T_{view}_Walk_A"] = list(STEP)
        module.CLIPS[view] = {"Walk": ([f"T_{view}_Walk_A", f"T_{view}_Idle"], 7)}
    return module


def findings(module, severity=ERROR):
    return [f for f in check_character(character_from_module(module)) if f.severity == severity]


def rules(module, severity=ERROR):
    return {f.rule for f in findings(module, severity)}


class SpriteCheckTests(unittest.TestCase):
    def setUp(self):
        self.module = copy.deepcopy(sound_module())

    def test_sound_character_has_no_findings(self):
        self.assertEqual(check_character(character_from_module(self.module)), [])

    def test_authored_right_view_is_rejected(self):
        self.module.FRAMES["T_Right_Idle"] = list(IDLE)
        self.assertIn("names", rules(self.module))

    def test_missing_idle_is_rejected(self):
        del self.module.FRAMES["T_Back_Idle"]
        self.assertIn("names", rules(self.module))

    def test_ragged_rows_are_rejected(self):
        self.module.FRAMES["T_Front_Idle"][0] = ".KKK"
        self.assertIn("grid", rules(self.module))

    def test_key_outside_palette_is_rejected(self):
        self.module.FRAMES["T_Front_Idle"][1] = "KAZAK"
        self.assertIn("grid", rules(self.module))

    def test_empty_bottom_row_is_rejected(self):
        self.module.FRAMES["T_Front_Idle"].append(".....")
        self.assertIn("grid", rules(self.module))

    def test_semitransparent_colour_is_rejected(self):
        self.module.PALETTE["A"] = (200, 60, 60, 128)
        self.assertIn("palette", rules(self.module))

    def test_near_duplicate_colours_warn(self):
        self.module.PALETTE["B"] = (201, 61, 61, 255)
        self.assertIn("palette", rules(self.module, WARN))

    def test_single_fill_pixel_on_edge_is_within_the_style(self):
        self.module.FRAMES["T_Front_Idle"][1] = "AAAAK"
        self.assertNotIn("outline", rules(self.module))

    def test_broken_outline_is_rejected(self):
        self.module.FRAMES["T_Front_Idle"][1:4] = ["AAAAA", "AAAAA", "BBBBB"]
        self.assertIn("outline", rules(self.module))

    def test_declared_open_edge_is_allowed(self):
        self.module.FRAMES["T_Front_Idle"][1:4] = ["AAAAA", "AAAAA", "BBBBB"]
        self.module.OPEN_EDGE_KEYS = "AB"
        self.assertNotIn("outline", rules(self.module))

    def test_edge_waiver_applies_to_its_frame_only(self):
        self.module.FRAMES["T_Front_Idle"][1:4] = ["AAAAA", "AAAAA", "BBBBB"]
        self.module.FRAMES["T_Back_Idle"][1:4] = ["AAAAA", "AAAAA", "BBBBB"]
        self.module.EDGE_WAIVERS = {"T_Front_Idle": "AB"}
        self.assertEqual([f.where for f in findings(self.module) if f.rule == "outline"],
                         ["T_Back_Idle"])

    def test_solid_outline_block_warns(self):
        self.module.FRAMES["T_Front_Idle"][4] = "KKKBK"
        self.assertIn("outline-weight", rules(self.module, WARN))

    def test_stray_pixel_is_rejected(self):
        self.module.FRAMES["T_Front_Idle"] = [row + "..." for row in IDLE]
        self.module.FRAMES["T_Front_Idle"][0] = ".KKK...K"
        self.assertIn("single-shape", rules(self.module))

    def test_changed_head_row_is_rejected(self):
        self.module.FRAMES["T_Front_Walk_A"][1] = "KABAK"
        self.assertIn("head-lock", rules(self.module))

    def test_exempt_frame_may_change_its_head(self):
        self.module.FRAMES["T_Front_Walk_A"][1] = "KABAK"
        self.module.HEAD_LOCK_EXEMPT = ["T_Front_Walk_A"]
        self.assertNotIn("head-lock", rules(self.module))

    def test_large_height_change_is_rejected(self):
        self.module.CANVAS, self.module.SOLE_ROW = 12, 11
        self.module.FRAMES["T_Front_Walk_A"] = STEP[:3] + ["KBBBK"] * 3 + STEP[3:]
        self.assertIn("height", rules(self.module))

    def test_large_mass_change_is_rejected(self):
        self.module.FRAMES["T_Front_Walk_A"] = [".KKK.", "KAAAK", "KKKKK"]
        self.assertIn("mass", rules(self.module))

    def test_clip_with_unknown_frame_is_rejected(self):
        self.module.CLIPS["Front"]["Walk"] = (["T_Front_Walk_A", "T_Front_Nope"], 7)
        self.assertIn("clips", rules(self.module))

    def test_duplicate_consecutive_frames_are_rejected(self):
        self.module.FRAMES["T_Front_Walk_A"] = list(IDLE)
        self.assertIn("clips", rules(self.module))

    def test_action_missing_a_view_is_rejected(self):
        del self.module.CLIPS["Back"]["Walk"]
        self.assertIn("clips", rules(self.module))

    def test_held_frame_is_accepted_and_reaches_the_manifest(self):
        self.module.CLIPS["Front"]["Walk"] = ([("T_Front_Walk_A", 3), "T_Front_Idle"], 7)
        character = character_from_module(self.module)
        self.assertEqual(check_character(character), [])
        clips = sprite_render.manifest(character)["clips"]
        self.assertEqual(clips["T_Front_Walk"]["runs"], [3, 1])
        self.assertNotIn("runs", clips["T_Back_Walk"])

    def test_run_below_one_is_rejected(self):
        self.module.CLIPS["Front"]["Walk"] = ([("T_Front_Walk_A", 0), "T_Front_Idle"], 7)
        self.assertIn("clips", rules(self.module))

    def test_single_view_action_passes_when_declared(self):
        self.module.CLIPS["Left"]["Fish"] = (["T_Left_Walk_A", "T_Left_Idle"], 7)
        self.assertIn("clips", rules(self.module))
        self.module.ACTION_VIEWS = {"Fish": ["Left"]}
        self.assertEqual(findings(self.module), [])

    def test_view_outside_declared_action_views_is_rejected(self):
        self.module.ACTION_VIEWS = {"Walk": ["Left"]}
        self.assertIn("clips", rules(self.module))

    def test_manifest_carries_identity_and_unreal_target(self):
        self.module.UNREAL_ROOT = "/Game/Art/Characters/T"
        self.module.PIXELS_PER_UNIT = 0.5
        manifest = sprite_render.manifest(character_from_module(self.module))
        self.assertEqual(manifest["name"], "T")
        self.assertEqual(manifest["unreal"], {"root": "/Game/Art/Characters/T", "pixels_per_unit": 0.5})
        self.assertEqual(manifest["idles"]["Back"], "T_Back_Idle")

    def test_unused_frame_warns(self):
        self.module.FRAMES["T_Front_Spare"] = list(STEP)
        self.assertIn("clips", rules(self.module, WARN))


if __name__ == "__main__":
    unittest.main()
