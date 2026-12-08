"""Rules a hand-pixel character must pass before it is exported or imported.

`check_character` returns a list of findings. An ERROR blocks export; a WARN is
reported for the author to judge. Each rule is one small function so a failure
names exactly what is wrong and where. The rules encode
docs/asset-pipeline/sprite-creation.md and sprite-animation.md.
"""
from dataclasses import dataclass

from sprite_model import TRANSPARENT_KEY, VIEWS

ERROR, WARN = "ERROR", "WARN"

MAX_PALETTE_COLOURS = 24        # opaque colours per character
MIN_COLOUR_DISTANCE = 12        # below this two colours read as one: a near-duplicate
MAX_HEIGHT_CHANGE = 2           # rows a frame may be taller or shorter than its idle
MAX_MASS_CHANGE = 0.25          # opaque-pixel count change allowed against the idle
MIN_MOVING_PIXELS = 4           # consecutive clip frames must differ by at least this
MAX_LOOSE_EDGE_SHARE = 0.15     # share of edge pixels that may be fill; references reach 0.14


@dataclass(frozen=True)
class Finding:
    """One rule result: severity, the rule's name, where, and what is wrong."""
    severity: str
    rule: str
    where: str
    message: str

    def __str__(self):
        return f"{self.severity} {self.rule} [{self.where}] {self.message}"


def _opaque(rows):
    return {(x, y) for y, row in enumerate(rows) for x, key in enumerate(row)
            if key != TRANSPARENT_KEY}


def _placed(character, rows):
    """Return {(x, y): key} for a frame at its canvas position."""
    left = (character.canvas - len(rows[0])) // 2
    top = character.sole_row - len(rows)
    return {(left + x, top + y): key for y, row in enumerate(rows)
            for x, key in enumerate(row) if key != TRANSPARENT_KEY}


def check_names(character):
    """Frame and clip names follow <NAME>_<View>_<Pose> and views are authored ones."""
    found = []
    for frame in character.frames:
        parts = frame.split("_")
        if len(parts) < 3 or parts[0] != character.name:
            found.append(Finding(ERROR, "names", frame, "expected <NAME>_<View>_<Pose>"))
        elif parts[1] == "Right":
            found.append(Finding(ERROR, "names", frame,
                                 "do not author Right; it is Left mirrored in engine"))
        elif parts[1] not in VIEWS:
            found.append(Finding(ERROR, "names", frame, f"unknown view {parts[1]}"))
    for view in VIEWS:
        if character.idle_name(view) not in character.frames:
            found.append(Finding(ERROR, "names", view, "view has no Idle frame"))
    return found


def check_grid(character):
    """Rows are rectangular, use only palette keys, fit the canvas, and touch the sole line."""
    found = []
    for frame, rows in character.frames.items():
        widths = {len(row) for row in rows}
        if len(widths) != 1:
            found.append(Finding(ERROR, "grid", frame, f"rows have different widths {sorted(widths)}"))
            continue
        unknown = sorted({key for row in rows for key in row} - set(character.palette))
        if unknown:
            found.append(Finding(ERROR, "grid", frame, f"keys not in palette: {''.join(unknown)}"))
        if widths.pop() > character.canvas or len(rows) > character.sole_row:
            found.append(Finding(ERROR, "grid", frame, "frame does not fit the canvas"))
        if not rows[-1].strip(TRANSPARENT_KEY):
            found.append(Finding(ERROR, "grid", frame, "bottom row is empty; soles must sit on the sole line"))
        if not rows[0].strip(TRANSPARENT_KEY):
            found.append(Finding(ERROR, "grid", frame, "top row is empty; trim it so height is measured truthfully"))
    return found


def check_palette(character):
    """Palette is small, fully opaque or fully clear, free of near-duplicates, and fully used."""
    found = []
    opaque = {key: rgba for key, rgba in character.palette.items() if key != TRANSPARENT_KEY}
    for key, rgba in opaque.items():
        if rgba[3] != 255:
            found.append(Finding(ERROR, "palette", key, "colour must be fully opaque; no soft edges"))
    if len(opaque) > MAX_PALETTE_COLOURS:
        found.append(Finding(ERROR, "palette", character.name,
                             f"{len(opaque)} colours; limit is {MAX_PALETTE_COLOURS}"))
    keys = sorted(opaque)
    for index, first in enumerate(keys):
        for second in keys[index + 1:]:
            distance = sum(abs(a - b) for a, b in zip(opaque[first][:3], opaque[second][:3]))
            if distance < MIN_COLOUR_DISTANCE:
                found.append(Finding(WARN, "palette", first + second,
                                     f"near-duplicate colours (distance {distance}); merge or separate them"))
    used = {key for rows in character.frames.values() for row in rows for key in row}
    for key in keys:
        if key not in used:
            found.append(Finding(WARN, "palette", key, "colour is never used"))
    return found


def check_outline(character):
    """The silhouette edge is almost entirely outline colour.

    The style references leave a few fill pixels on the edge of every frame
    (1 to 10 of about 70), so a small share is allowed. Declared open edges,
    such as the side view's face profile, do not count toward that share.
    """
    found = []
    allowed = character.outline_keys | character.open_edge_keys
    for frame in character.edge_waivers:
        if frame not in character.frames:
            found.append(Finding(ERROR, "outline", frame, "edge waiver names a frame that does not exist"))
    for frame, rows in character.frames.items():
        cells = {(x, y): key for y, row in enumerate(rows) for x, key in enumerate(row)
                 if key != TRANSPARENT_KEY}
        edge = [key for (x, y), key in cells.items() if any(
            (x + dx, y + dy) not in cells for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))]
        tolerated = allowed | set(character.edge_waivers.get(frame, ""))
        loose = [key for key in edge if key not in tolerated]
        if len(loose) > MAX_LOOSE_EDGE_SHARE * len(edge):
            found.append(Finding(ERROR, "outline", frame,
                                 f"{len(loose)} of {len(edge)} edge pixels are fill colours "
                                 f"({''.join(sorted(set(loose)))}); the outline is breaking up"))
    return found


def check_outline_weight(character):
    """Outlines stay one pixel thick: no solid 2x2 block of outline colour."""
    found = []
    for frame, rows in character.frames.items():
        for y in range(len(rows) - 1):
            for x in range(len(rows[0]) - 1):
                block = {rows[y][x], rows[y][x + 1], rows[y + 1][x], rows[y + 1][x + 1]}
                if block <= character.outline_keys:
                    found.append(Finding(WARN, "outline-weight", f"{frame} row {y} col {x}",
                                         "2x2 block of outline; check it is not a bulky cluster"))
    return found


def check_single_shape(character):
    """A frame is one connected shape: no stray pixels floating beside the character."""
    found = []
    for frame, rows in character.frames.items():
        remaining = _opaque(rows)
        shapes = 0
        while remaining:
            shapes += 1
            stack = [remaining.pop()]
            while stack:
                x, y = stack.pop()
                for dx in (-1, 0, 1):
                    for dy in (-1, 0, 1):
                        if (x + dx, y + dy) in remaining:
                            remaining.remove((x + dx, y + dy))
                            stack.append((x + dx, y + dy))
        if shapes != 1:
            found.append(Finding(ERROR, "single-shape", frame, f"{shapes} separate shapes; expected 1"))
    return found


def check_against_idle(character):
    """Each frame keeps its view's idle head, height and overall mass."""
    found = []
    for frame, rows in character.frames.items():
        view = character.view_of(frame)
        idle = character.frames.get(character.idle_name(view))
        if idle is None or rows is idle:
            continue
        locked = character.head_lock_rows.get(view, 0)
        if frame not in character.head_lock_exempt and rows[:locked] != idle[:locked]:
            first = next(i for i in range(locked) if i >= len(rows) or rows[i] != idle[i])
            found.append(Finding(ERROR, "head-lock", frame,
                                 f"row {first} differs from the idle; the top {locked} rows must match"))
        change = len(rows) - len(idle)
        if abs(change) > MAX_HEIGHT_CHANGE:
            found.append(Finding(ERROR, "height", frame,
                                 f"{change:+d} rows against the idle; limit is {MAX_HEIGHT_CHANGE}"))
        mass, idle_mass = len(_opaque(rows)), len(_opaque(idle))
        if abs(mass - idle_mass) > MAX_MASS_CHANGE * idle_mass:
            found.append(Finding(ERROR, "mass", frame,
                                 f"{mass} opaque pixels against {idle_mass} in the idle; the character changed size"))
    return found


def check_clips(character):
    """Clips reference real frames of one view, move every frame, and leave no orphan frames.

    A pose that should linger is given a run greater than 1. It is never
    repeated as consecutive entries, which this rule rejects as a dead frame.
    """
    found = []
    used = set()
    for clip in character.clips:
        used.update(clip.frames)
        missing = [frame for frame in clip.frames if frame not in character.frames]
        if missing:
            found.append(Finding(ERROR, "clips", clip.name, f"unknown frames {missing}"))
            continue
        if clip.fps <= 0:
            found.append(Finding(ERROR, "clips", clip.name, "fps must be positive"))
        if any(not isinstance(run, int) or run < 1 for run in clip.runs):
            found.append(Finding(ERROR, "clips", clip.name, "each frame run must be a whole number of 1 or more"))
        if len(clip.frames) < 2:
            found.append(Finding(ERROR, "clips", clip.name, "a moving clip needs at least two frames"))
        if any(character.view_of(frame) != clip.view for frame in clip.frames):
            found.append(Finding(ERROR, "clips", clip.name, "clip mixes frames from different views"))
        for index, frame in enumerate(clip.frames):
            following = clip.frames[(index + 1) % len(clip.frames)]
            first = _placed(character, character.frames[frame])
            second = _placed(character, character.frames[following])
            moved = sum(1 for cell in first.keys() | second.keys() if first.get(cell) != second.get(cell))
            if moved < MIN_MOVING_PIXELS:
                found.append(Finding(ERROR, "clips", clip.name,
                                     f"{frame} -> {following} changes {moved} pixels; the frame is a hold or a duplicate"))
    actions = {clip.action for clip in character.clips}
    for action, declared in character.action_views.items():
        if action not in actions:
            found.append(Finding(ERROR, "clips", action, "ACTION_VIEWS names an action with no clips"))
        if not declared or any(view not in VIEWS for view in declared):
            found.append(Finding(ERROR, "clips", action, f"ACTION_VIEWS must list one or more of {VIEWS}"))
    for action in sorted(actions):
        views = {clip.view for clip in character.clips if clip.action == action}
        required = character.views_for(action)
        for view in required:
            if view not in views:
                found.append(Finding(ERROR, "clips", f"{action} {view}", "action is missing this view"))
        for view in sorted(views - set(required)):
            found.append(Finding(ERROR, "clips", f"{action} {view}",
                                 "view is authored but not listed in ACTION_VIEWS for this action"))
    idles = {character.idle_name(view) for view in VIEWS}
    for frame in character.frames:
        if frame not in used and frame not in idles:
            found.append(Finding(WARN, "clips", frame, "frame is not used by any clip"))
    return found


RULES = (check_names, check_grid, check_palette, check_outline, check_outline_weight,
         check_single_shape, check_against_idle, check_clips)


def check_character(character):
    """Run every rule and return all findings. Later rules assume names and grids are sound."""
    found = check_names(character) + check_grid(character)
    if any(finding.severity == ERROR for finding in found):
        return found
    for rule in RULES[2:]:
        found.extend(rule(character))
    return found
