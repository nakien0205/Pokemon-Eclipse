"""Character sprite definition: the data contract every hand-pixel character fills in.

A character is a Python module that declares its palette, frames and clips as
plain data. `load_character` reads such a module into a `Character`. This file
owns only that contract; checking lives in sprite_checks.py and export in
sprite_render.py.
"""
from dataclasses import dataclass, field
import importlib.util
from pathlib import Path

VIEWS = ("Front", "Back", "Left")
TRANSPARENT_KEY = "."


@dataclass(frozen=True)
class Clip:
    """One flipbook: frame names in playback order, each frame's hold, and the frame rate.

    `runs[i]` is how many frame-times `frames[i]` stays on screen; 1 is a normal frame.
    """
    name: str
    view: str
    action: str
    frames: tuple
    fps: float
    runs: tuple


@dataclass(frozen=True)
class Character:
    """Everything needed to check and export one character's sprites."""
    name: str
    canvas: int
    sole_row: int
    palette: dict
    frames: dict
    clips: tuple
    outline_keys: frozenset
    open_edge_keys: frozenset
    head_lock_rows: dict
    head_lock_exempt: frozenset = field(default_factory=frozenset)
    edge_waivers: dict = field(default_factory=dict)
    action_views: dict = field(default_factory=dict)
    unreal_root: str = ""
    pixels_per_unit: float = 0.0

    def views_for(self, action):
        """Return the views an action must be authored in; all three unless declared."""
        return tuple(self.action_views.get(action, VIEWS))

    def view_of(self, frame_name):
        """Return the view a frame belongs to, taken from its name."""
        return frame_name.split("_")[1]

    def idle_name(self, view):
        """Return the name of a view's idle frame, the anchor for that view."""
        return f"{self.name}_{view}_Idle"


def load_character(path):
    """Load a character definition module from a file path.

    Required module attributes: NAME, CANVAS, SOLE_ROW, PALETTE, FRAMES, CLIPS,
    OUTLINE_KEYS, HEAD_LOCK_ROWS. Optional: OPEN_EDGE_KEYS, HEAD_LOCK_EXEMPT,
    EDGE_WAIVERS (frame name -> extra fill keys tolerated on that frame's edge),
    ACTION_VIEWS (action -> the views it is authored in, when fewer than three),
    UNREAL_ROOT and PIXELS_PER_UNIT (needed only for the Unreal import).
    FRAMES maps "<NAME>_<View>_<Pose>" to a list of equal-length text rows.
    CLIPS maps view -> action -> (playback order, frames per second). Each entry
    of the order is a frame name, or (frame name, run) to hold that frame for
    `run` frame-times.
    """
    path = Path(path).resolve()
    spec = importlib.util.spec_from_file_location(path.stem, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return character_from_module(module)


def character_from_module(module):
    """Build a Character from an already imported definition module."""
    name = module.NAME
    clips = []
    for view, actions in module.CLIPS.items():
        for action, (order, fps) in actions.items():
            entries = [(entry, 1) if isinstance(entry, str) else tuple(entry) for entry in order]
            clips.append(Clip(f"{name}_{view}_{action}", view, action,
                              tuple(frame for frame, _ in entries), fps,
                              tuple(run for _, run in entries)))
    clips = tuple(clips)
    return Character(
        name=name,
        canvas=module.CANVAS,
        sole_row=module.SOLE_ROW,
        palette=dict(module.PALETTE),
        frames={frame: list(rows) for frame, rows in module.FRAMES.items()},
        clips=clips,
        outline_keys=frozenset(module.OUTLINE_KEYS),
        open_edge_keys=frozenset(getattr(module, "OPEN_EDGE_KEYS", "")),
        head_lock_rows=dict(module.HEAD_LOCK_ROWS),
        head_lock_exempt=frozenset(getattr(module, "HEAD_LOCK_EXEMPT", ())),
        edge_waivers=dict(getattr(module, "EDGE_WAIVERS", {})),
        action_views={action: tuple(views)
                      for action, views in getattr(module, "ACTION_VIEWS", {}).items()},
        unreal_root=getattr(module, "UNREAL_ROOT", ""),
        pixels_per_unit=getattr(module, "PIXELS_PER_UNIT", 0.0))
