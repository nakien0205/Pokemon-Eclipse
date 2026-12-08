"""Hand-authored MC overworld sprites, drawn as explicit pixel grids.

This file is the MC's character definition for the shared sprite pipeline in
Game/Tools/Characters/SpritePipeline. Each view is a list of text rows; one
character is one native pixel. Running this file checks the definition and, if
it passes, exports native PNGs, the import sheet and previews into ./out.
No image generation is involved: every pixel is placed by the grids below.

Rules and method: docs/asset-pipeline/sprite-creation.md and
sprite-animation.md. Right-facing art is the Left art mirrored in engine.
"""
from pathlib import Path
import sys

NAME = "MC"
CANVAS = 32          # native canvas
SOLE_ROW = 30        # first empty row below the soles

# Unreal import target. Front idle is 25 px tall; the previous MC art drew
# 843 px at 1 px per unit. Both use the Blueprint's 0.16 sprite scale, so this
# ratio keeps the same on-screen height.
UNREAL_ROOT = "/Game/Art/Characters/MC"
PIXELS_PER_UNIT = 25.0 / 843.0

OUTLINE_KEYS = "Kr"  # dark grey, and red-brown around skin
# Fill colours allowed on the silhouette edge as part of the style: the side
# view's unoutlined face profile (o, s), the cap brim's top edge (O), and the
# darkest shade of a material standing in for outline (c, n).
OPEN_EDGE_KEYS = "oscnO"
# Rows from the top of each view's idle that every frame of that view must keep.
HEAD_LOCK_ROWS = {"Front": 14, "Back": 15, "Left": 16}

PALETTE = {
    ".": (0, 0, 0, 0),
    "K": (46, 45, 44, 255),      # outline
    "Y": (248, 196, 64, 255),    # cap
    "L": (252, 228, 128, 255),   # cap highlight
    "y": (226, 150, 44, 255),    # cap shade
    "O": (238, 112, 48, 255),    # orange brim / accents
    "P": (250, 156, 88, 255),    # orange highlight
    "W": (247, 243, 241, 255),   # white
    "T": (36, 100, 108, 255),    # hair / jacket teal
    "t": (66, 150, 148, 255),    # teal highlight
    "n": (26, 62, 76, 255),      # teal shade
    "S": (253, 225, 194, 255),   # skin
    "s": (254, 220, 190, 255),   # skin, second tone
    "o": (249, 176, 131, 255),   # skin shade
    "r": (157, 92, 87, 255),     # red-brown outline around skin
    "e": (112, 70, 54, 255),     # eye
    "C": (78, 84, 104, 255),     # shorts / backpack
    "c": (50, 56, 76, 255),      # shorts shade
}

FRONT_IDLE = [
    "......KKKKKK......",
    "....KKYYYYYYKK....",
    "...KYLLYYYYYYYK...",
    "..KYLLYYYYYYYYYK..",
    "..KYLYYYWWWWYYYK..",
    ".KYYYYYWWOOWWYYyK.",
    ".KYYYYYWOOOOWYYyK.",
    ".KYYYYYWWOOWWYYyK.",
    ".KyYYYYYWWWWYYYyK.",
    ".KyyYYYYYYYYYYyyK.",
    ".KOOPPPPPPPPPPOOK.",
    "KotTTOOOOOOOOTTtoK",
    "KSKtTTyyyyyyTTtKSK",
    ".KKooWtTTTTtWooKK.",
    "...KSWeSSSSeWsK...",
    "....KroSooSorK....",
    "...KKtKKrrKKtKK...",
    "..rKtKTWOOWTKtKr..",
    ".rssKKTWWWWTKKSsr.",
    "..KK.KTtWWtTK.KK..",
    ".....KCCcCCCK.....",
    ".....KCCccCCK.....",
    ".....KCcKKCcK.....",
    "....KWOc..cOWK....",
    ".....KK....KK.....",
]

# The two brim rows are written at full width; every other row is indented by
# two so the brim can project past the face.
_LEFT_HEAD = [
    ".......KKKKKK....",
    ".....KKYYYYYYKK..",
    "...KKLLYYYYYYYYK.",
    "..KYLLYYYYYYYYYyK",
    ".KWWYYYYYYYYYYYyK",
    ".KWOWYYYYYYYYYYyK",
    "KWOOWYYYYYYYYYyK.",
    "KWWOWYYYYYYYYYyK.",
    "KyWWYYYYYYYYYyyK.",
    "KyyYYYYYYYYYyyyK.",
]
_LEFT_BRIM = [
    "KOOOPPPPPOOOOTTTtK.",
    ".KKKKKyyyyTTTTTtnK.",
]
_LEFT_BODY = [
    ".osTtTTTTTTTTtnK.",
    ".ssseWooTrStnK...",
    ".oSsSSSSSroTK....",
    "..roooSSoKKK.....",
    "...KKTTTTtKK.....",
    ".....KTrrKCCK....",
    ".....KWTTTKCCK...",
    ".....KTKsTKCOCK..",
    ".....KTssTKCCK...",
    "......KoSWKCK....",
    "......KCCcKK.....",
    ".....KWOOK.......",
    "......KKK........",
]
LEFT_IDLE = [".." + row for row in _LEFT_HEAD] + _LEFT_BRIM + [".." + row for row in _LEFT_BODY]

BACK_IDLE = [
    "......KKKKKK......",
    "....KKYYYYYYKK....",
    "...KYLLYYYYYYYK...",
    "..KYLLYYYYYYYYYK..",
    "..KYLYYYYYYYYYYK..",
    ".KYYYYYYYYYYYYYyK.",
    ".KYYYYYYYYYYYYYyK.",
    ".KYYYYYYYYYYYYYyK.",
    ".KyYYYYKKKKYYYYyK.",
    ".KyyYYKTTTTKYYyyK.",
    ".KOOOOKTTTTKOOOOK.",
    "KoTtTTTTTTTTTTtToK",
    "KSKtTTTTTTTTTTtKSK",
    ".KKnTTTTTTTTTTnKK.",
    "...KnTnTTTTnTnK...",
    "....KKnrrrrnKK....",
    "...KKtKCCCCKtKK...",
    "..rKtKCCCCCCKtKr..",
    ".rssKKCOOOOCKKSsr.",
    "..KK.KCCCCCCK.KK..",
    ".....KcCCCCcK.....",
    ".....KCCccCCK.....",
    ".....KCcKKCcK.....",
    "....KOOc..cOOK....",
    ".....KK....KK.....",
]


def _mirror(rows):
    return [row[::-1] for row in rows]


def _pose(idle, head_rows, body):
    """Return the first head_rows of idle followed by body.

    Frames are bottom-aligned on the sole line when rendered, so a body with
    more rows than the idle raises the head and one with fewer rows lowers it.
    """
    assert all(len(row) == len(idle[0]) for row in body), [len(row) for row in body]
    return idle[:head_rows] + body


# Motion follows the reference clips studied in
# C:/Users/phong/Downloads/Solaris/characters/brendan (animations.json): walk is step, idle, opposite step, idle with the head one pixel
# higher on each step; run is stride, crouched mid pose, opposite stride, mid.

# --- Front -------------------------------------------------------------------
_FRONT_WALK = [                     # replaces rows from the chin down
    "..KKKroSooSorK....",
    ".KosStKKrrKKtK....",
    ".KorKKTWOOWTTKr...",
    "..KK.KTWWWWTKSsr..",
    ".....KTtWWtTKoSr..",
    ".....KCCcCCCKKK...",
    ".....KCCccCCK.....",
    ".....KCcCCcKK.....",
    ".....KCcCKOOK.....",
    ".....KWOcKKK......",
    "......KK..........",
]
_FRONT_RUN_MID = [                  # replaces rows from the eyes down
    "...KSWeooooeWsK...",
    "...KtoSSooSSotK...",
    "..KKtKroSSorKtKK..",
    ".KsoKKTWOOWTKKosK.",
    ".rsoKKTtWWtTKKosr.",
    "..KK.KCCcCCCK.KK..",
    ".....KCcKKCcK.....",
    ".....KWOKKOWK.....",
    "......KK..KK......",
]
_FRONT_RUN = [
    "...KSWeooooeWsKKK.",
    "....KroSooSorKK...",
    "...KtTKrrrrKTtK...",
    "...KtTTWOOWTTK....",
    "..KttKTWWWWTK.....",
    "..KtsKTtWWtTK.....",
    "..rssoKCCCCcK.....",
    "..KssK.KCcK.......",
    "...KK..KWOK.......",
    "........KK........",
]

# --- Back --------------------------------------------------------------------
_BACK_WALK = [                      # replaces rows from the neck down
    "....KKnrrrrnKK....",
    "...KKtKCCCCKtKKr..",
    "...KtKCCCCCCKtsor.",
    "..rsKKCOOOOCKKor..",
    ".rssKKCCCCCCK.KK..",
    "..KK.KcCCCCcK.....",
    ".....KCCccCCK.....",
    ".....KOOKKCcK.....",
    "......KK.KCcK.....",
    ".........KcOOK....",
    "..........KK......",
]
_BACK_RUN_MID = [
    "....KKnrrrrnKK....",
    ".rKKKKKCCCCKKKKKr.",
    "rsssTKCCCCCCKTsssr",
    "KsoKKKCOOOOCKKKosK",
    ".KK..KCCCCCCK..KK.",
    ".....KcCCCCcK.....",
    ".....KCCccCCK.....",
    ".....KCcKKCcK.....",
    ".....KOOKKOOK.....",
    "......KK..KK......",
]
_BACK_RUN = [
    "....KKnrrrrnKKsoK.",
    ".....KtCCCCCCKKK..",
    ".....KCCCCCCK.....",
    "...rrKCOOOOCK.....",
    "..rsotKCCCCCK.....",
    "..rssKcCCCCcK.....",
    "...KKK.KKCCcK.....",
    ".........KCCcK....",
    "..........KCcK....",
    "..........KOOK....",
    "...........KK.....",
]

# --- Left: rows from the chest down, at the 17-wide body indent ----------------
_LEFT_WALK_A = [                    # arm back, front foot stepping
    ".....KTrrKCCK....",
    ".....KWTTTKCCK...",
    ".....KTTKTsKCOK..",
    ".....KTWTKssKK...",
    ".....KCWWKsoK....",
    ".....KCCcKKOK....",
    "....KCCcKKOOK....",
    "..KKWOOK..KK.....",
    "...KKKK..........",
]
_LEFT_WALK_B = [                    # arm forward, front foot lifted
    ".....KTrrKCCK....",
    ".....KWTKTKCCK...",
    "...KKsTKTTKCOCK..",
    "..KsssKTWTKCCK...",
    "..KosKWWWWKCK....",
    "...KKCCCKCcKK....",
    "...KOOKK.KCcK....",
    "....KK..KWOOK....",
    ".........KKK.....",
]
_LEFT_RUN_MID = [                   # starts one row higher than the other Left poses
    "...KKKTTTtKK.....",
    "......KWTTTKKKK..",
    "......KTKsTTKCOK.",
    ".......KTssKKCK..",
    ".......KKKCCcK...",
    "........KOKWOK...",
    ".........KKKK....",
]
_LEFT_RUN_A = [
    "..KooKTTTKCCK....",
    "..rsoKWTTTKCssK..",
    "...rK.KTTTTKCsoK.",
    "......KWWWCKKK...",
    ".....KCCCCCcCOK..",
    "..KKKCCcKKKKKOK..",
    ".KWOOCKK.....KK..",
    "..KKKK...........",
]
_LEFT_RUN_B = [
    "...rKKTTTKCCKK...",
    "..KsoKKTTWTKoooK.",
    "..KsssTTTTTKKooK.",
    "...KKKWWWKCOCK...",
    "......KCCCCcCKK..",
    "....KKOCCCCCCcK..",
    ".....KKKKKKKKOOK.",
    ".............KKK.",
]

_LEFT_CHEST_ROW = len(_LEFT_HEAD) + len(_LEFT_BRIM) + 5


def _left(body, kept_rows=_LEFT_CHEST_ROW):
    return _pose(LEFT_IDLE, kept_rows, [".." + row for row in body])


FRAMES = {
    "MC_Front_Idle": FRONT_IDLE,
    "MC_Front_Walk_A": _pose(FRONT_IDLE, 15, _FRONT_WALK),
    "MC_Front_Walk_B": _pose(FRONT_IDLE, 15, _mirror(_FRONT_WALK)),
    "MC_Front_Run_A": _pose(FRONT_IDLE, 14, _FRONT_RUN),
    "MC_Front_Run_Mid": _pose(FRONT_IDLE, 14, _FRONT_RUN_MID),
    "MC_Front_Run_B": _pose(FRONT_IDLE, 14, _mirror(_FRONT_RUN)),
    "MC_Back_Idle": BACK_IDLE,
    "MC_Back_Walk_A": _pose(BACK_IDLE, 15, _BACK_WALK),
    "MC_Back_Walk_B": _pose(BACK_IDLE, 15, _mirror(_BACK_WALK)),
    "MC_Back_Run_A": _pose(BACK_IDLE, 15, _BACK_RUN),
    "MC_Back_Run_Mid": _pose(BACK_IDLE, 15, _BACK_RUN_MID),
    "MC_Back_Run_B": _pose(BACK_IDLE, 15, _mirror(_BACK_RUN)),
    "MC_Left_Idle": LEFT_IDLE,
    "MC_Left_Walk_A": _left(_LEFT_WALK_A),
    "MC_Left_Walk_B": _left(_LEFT_WALK_B),
    "MC_Left_Run_A": _left(_LEFT_RUN_A),
    "MC_Left_Run_Mid": _left(_LEFT_RUN_MID, _LEFT_CHEST_ROW - 1),
    "MC_Left_Run_B": _left(_LEFT_RUN_B),
}

# Playback order and frames per second, matching the reference clips.
CLIPS = {
    view: {
        "Walk": ([f"MC_{view}_Walk_A", f"MC_{view}_Idle", f"MC_{view}_Walk_B", f"MC_{view}_Idle"], 7),
        "Run": ([f"MC_{view}_Run_A", f"MC_{view}_Run_Mid", f"MC_{view}_Run_B", f"MC_{view}_Run_Mid"], 8),
    }
    for view in ("Front", "Back", "Left")
}


if __name__ == "__main__":
    sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "SpritePipeline"))
    from build_character import build
    sys.exit(build(__file__))
