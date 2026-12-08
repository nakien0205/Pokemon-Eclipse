"""Generate the Vine Whip shape sprite sheet.

Writes a 6x5 sheet of 128-pixel cells. Like the Ice Beam sheet, it stores
data, not final colour, so the Unreal materials own the palettes:

    R = toon band  (0.0 outline, 0.5 body, 1.0 bright core)
    G = thickness  (low at the rim, 1.0 at the centre; drives fade-away)
    A = shape mask (1 inside the shape, 0 outside)

The vines are hand-posed animation frames: a vine grows out of a hole in the
ground beside the target, coils back, whips across the target, recoils, and
sinks back. Each frame is a smooth curve through a few control points, so
reposing means editing VINE_FRAMES. Every frame's base sits at VINE_BASE,
the sprite pivot.

Cells (sub-image index, row-major):
    0-9   left vine frames, base bottom-left, whipping to the right:
          0 sprout, 1 rise, 2 tall, 3 coiled wind-up, 4 swing, 5 strike,
          6 follow-through, 7 recoil, 8 sinking, 9 stub
    10-19 right vine frames (the left frames mirrored)
    20    ground crack     (announce: where a vine will break out)
    21    hole, back       (dark opening and its far rim; drawn behind the vine)
    22    hole, front lip  (near rim of torn earth; drawn in front of the vine)
    23    dirt clod
    24    impact splash    (the impact frame over the target)
    25    splash shards    (the splash breaking apart)
    26    shock ring
    27-29 empty (a vine emitter shows an empty cell while its vine is hidden)

Small shapes are drawn at a lower resolution and enlarged without smoothing,
so every shape keeps about the same pixel size on screen as the battle sprites.

Deterministic: no randomness, the same file every run.

Usage:
    python generate_vine_whip_sheet.py [output.png]
"""

from __future__ import annotations

import math
import sys
from pathlib import Path
from typing import Callable

import numpy as np
from PIL import Image

CELL_SIZE = 128
COLUMNS, ROWS = 6, 5
OUTLINE_BAND = 0.16
CORE_BAND = 0.5
OUTLINE, BODY, CORE = 0, 128, 255

DEFAULT_OUTPUT = (
    Path(__file__).resolve().parents[3]
    / "SourceAssets/Presentation/Battle/MoveVFX/VineWhip/T_VineWhip_Sheet.png"
)

# Vine frames, drawn at full cell resolution (about 5 world units per pixel).
# The target's centre is about 60 pixels right of the base and its head about
# 85 pixels up, so the strike frames land on its upper body.
VINE_BASE = (40.0, 127.0)  # pixel; the emitter pivot is VINE_BASE / CELL_SIZE
VINE_BASE_RADIUS, VINE_TIP_RADIUS = 5.5, 1.6

# Each frame is a smooth curve through these points (pixels, +y down),
# starting at VINE_BASE. A frame with a curl continues past its last point
# as a fiddlehead: (length in pixels, turn in degrees, + curls away from the
# target, tightness exponent). Its bend grows smoothly from nothing, so the
# curl has no kink where it leaves the stem.
VINE_FRAMES = (
    dict(points=((41, 117), (38, 109))),                                     # 0 sprout
    dict(points=((42, 102), (37, 84), (30, 75))),                            # 1 rise
    dict(points=((43, 98), (38, 70), (30, 53), (21, 49))),                   # 2 tall
    dict(points=((42, 100), (41, 60)), curl=(112.0, 520.0, 1.6)),             # 3 coiled wind-up
    dict(points=((44, 98), (52, 62), (68, 40), (90, 34), (106, 42))),        # 4 swing
    dict(points=((45, 98), (55, 64), (72, 44), (92, 42), (104, 58), (106, 82))),   # 5 strike
    dict(points=((46, 100), (58, 70), (76, 54), (96, 60), (110, 82), (116, 104))),  # 6 follow-through
    dict(points=((43, 95), (46, 62), (43, 40), (36, 32))),                   # 7 recoil
    dict(points=((41, 104), (38, 89), (32, 83))),                            # 8 sinking
    dict(points=((41, 119), (39, 113))),                                     # 9 stub
)
# Leaves along each vine: (fraction of that frame's length, side).
VINE_LEAVES = ((0.3, 1.0), (0.5, -1.0), (0.7, 1.0))
# Strike frames get speed lines behind the tip: frame index -> arc span (deg).
VINE_SPEED_LINES = {5: 70.0, 6: 35.0}
LIGHT = np.array([-0.6, -0.8])  # light from the upper left (image +y is down)


def catmull_rom(points, samples_per_span=24):
    """A smooth curve through points (the end points are repeated as tangents)."""
    padded = [points[0]] + list(points) + [points[-1]]
    curve = []
    for i in range(1, len(padded) - 2):
        p0, p1, p2, p3 = (np.array(padded[j], dtype=float) for j in (i - 1, i, i + 1, i + 2))
        for k in range(samples_per_span):
            t = k / samples_per_span
            curve.append(0.5 * (2 * p1 + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t
                                + (-p0 + 3 * p1 - 3 * p2 + p3) * t ** 3))
    curve.append(np.array(points[-1], dtype=float))
    return curve


def vine_centreline(frame):
    """Points along the vine from its base."""
    curve = catmull_rom([VINE_BASE] + list(frame["points"]))
    if "curl" in frame:
        length, turn, tightness = frame["curl"]
        (ax, ay), (ex, ey) = curve[-2], curve[-1]
        heading = math.atan2(-(ey - ay), ex - ax)  # maths angle, +y up
        steps = 120
        x, y = ex, ey
        for k in range(1, steps + 1):
            t = (k - 0.5) / steps
            a = heading + math.radians(turn) * t ** tightness
            x += math.cos(a) * length / steps
            y -= math.sin(a) * length / steps
            curve.append(np.array((x, y)))
    return np.array(curve)


def segment_distances(px, py, points):
    """For each pixel: distance to the polyline, path fraction there, and the offset vector."""
    best = np.full(px.shape, np.inf)
    best_t = np.zeros(px.shape)
    best_ox = np.zeros(px.shape)
    best_oy = np.zeros(px.shape)
    count = len(points) - 1
    for i in range(count):
        ax, ay = points[i]
        bx, by = points[i + 1]
        dx, dy = bx - ax, by - ay
        length2 = dx * dx + dy * dy or 1e-9
        u = np.clip(((px - ax) * dx + (py - ay) * dy) / length2, 0.0, 1.0)
        ox, oy = px - (ax + u * dx), py - (ay + u * dy)
        d = np.hypot(ox, oy)
        closer = d < best
        best = np.where(closer, d, best)
        best_t = np.where(closer, (i + u) / count, best_t)
        best_ox = np.where(closer, ox, best_ox)
        best_oy = np.where(closer, oy, best_oy)
    return best, best_t, best_ox, best_oy


def leaf_thickness(px, py, centre, direction, half_length, half_width):
    """A pointed leaf along direction from centre: 1 on its axis, 0 at its edge."""
    ux, uy = direction
    rx = (px - centre[0]) * ux + (py - centre[1]) * uy
    ry = -(px - centre[0]) * uy + (py - centre[1]) * ux
    along = rx / half_length
    width = half_width * np.clip(1.0 - along ** 2, 0.0, None)
    with np.errstate(divide="ignore", invalid="ignore"):
        t = np.where(np.abs(along) < 1.0, 1.0 - np.abs(ry) / np.maximum(width, 1e-6), 0.0)
    return t, ry


def draw_vine(pose_index: int):
    """One vine frame: band, thickness, mask arrays at CELL_SIZE."""
    points = vine_centreline(VINE_FRAMES[pose_index])
    py, px = np.mgrid[0:CELL_SIZE, 0:CELL_SIZE] + 0.5
    dist, t, ox, oy = segment_distances(px, py, points)
    radius = VINE_BASE_RADIUS + (VINE_TIP_RADIUS - VINE_BASE_RADIUS) * t
    thickness = 1.0 - dist / radius
    lit = (ox * LIGHT[0] + oy * LIGHT[1]) > 0.0
    band = np.where(lit & (thickness > 0.25), CORE, BODY)
    # A dark groove along the vine's shaded side reads as a twisted stem.
    groove = (~lit) & (thickness > 0.3) & (thickness < 0.5)
    band = np.where(groove, OUTLINE, band)

    # Leaves sprout only where the vine has grown that far, and only on the
    # stem: a curled tip stays a clean spiral.
    stem = np.array(catmull_rom([VINE_BASE] + list(VINE_FRAMES[pose_index]["points"])))
    lengths = np.concatenate([[0.0], np.cumsum(np.hypot(*np.diff(stem, axis=0).T))])
    total = lengths[-1]
    full_length = np.hypot(*np.diff(points, axis=0).T).sum()
    for fraction, side in VINE_LEAVES:
        if total * (1.0 - fraction) < 10.0:
            continue  # too close to the tip of a short vine
        index = min(int(np.searchsorted(lengths, fraction * total)), len(stem) - 2)
        along_grown = fraction * total / full_length  # radius taper runs over the whole vine
        (ax, ay), (bx, by) = stem[index], stem[index + 1]
        tangent = np.array([bx - ax, by - ay])
        tangent /= np.linalg.norm(tangent) or 1.0
        normal = np.array([-tangent[1], tangent[0]]) * side
        direction = tangent * 0.55 + normal * 0.83
        direction /= np.linalg.norm(direction)
        r = VINE_BASE_RADIUS + (VINE_TIP_RADIUS - VINE_BASE_RADIUS) * along_grown
        centre = (ax + normal[0] * (r + 6.5) + tangent[0] * 2.0, ay + normal[1] * (r + 6.5) + tangent[1] * 2.0)
        leaf_t, across = leaf_thickness(px, py, centre, direction, 9.0, 3.6)
        on_leaf = leaf_t > thickness
        leaf_band = np.where(np.abs(across) < 0.6, OUTLINE, np.where(across * side < 0, CORE, BODY))
        band = np.where(on_leaf, leaf_band, band)
        thickness = np.maximum(thickness, leaf_t)

    if pose_index in VINE_SPEED_LINES:
        span = math.radians(VINE_SPEED_LINES[pose_index])
        tip = points[-1]
        pivot = points[int(len(points) * 0.45)]
        reach = math.hypot(tip[0] - pivot[0], tip[1] - pivot[1])
        tip_angle = math.atan2(tip[1] - pivot[1], tip[0] - pivot[0])
        for k, scale in enumerate((0.78, 0.92, 1.06)):
            arc = []
            for j in range(24):
                a = tip_angle - span * (0.15 + 0.85 * j / 23)
                arc.append((pivot[0] + reach * scale * math.cos(a), pivot[1] + reach * scale * math.sin(a)))
            d, _, _, _ = segment_distances(px, py, np.array(arc))
            line_t = 1.0 - d / 1.1
            on_line = (line_t > 0.0) & (line_t > thickness)
            band = np.where(on_line, CORE, band)
            thickness = np.maximum(thickness, np.where(on_line, 0.7, 0.0))
    return finish(band, thickness)


def finish(band, thickness):
    """Apply the outline rule and pack (band, fade, mask) arrays."""
    inside = thickness > 0.0
    thickness = np.clip(thickness * 1.2, 0.0, 1.0)
    band = np.where(thickness < OUTLINE_BAND, OUTLINE, band)
    fade = np.round((0.12 + 0.88 * thickness) * 255)
    return (np.where(inside, band, 0).astype(np.uint8), np.where(inside, fade, 0).astype(np.uint8),
            np.where(inside, 255, 0).astype(np.uint8))


# Small shapes map a cell-local point (-1..1 on both axes, +y down) to
# (thickness, band or None); they are drawn at a lower resolution.
Shape = Callable[[np.ndarray, np.ndarray], tuple[np.ndarray, np.ndarray | None]]


def draw_small(shape: Shape, resolution: int):
    py, px = np.mgrid[0:resolution, 0:resolution] + 0.5
    x = px / resolution * 2.0 - 1.0
    y = py / resolution * 2.0 - 1.0
    thickness, band = shape(x, y)
    if band is None:
        band = np.where(np.clip(thickness * 1.2, 0, 1) >= CORE_BAND, CORE, BODY)
    arrays = finish(band, thickness)
    scale = CELL_SIZE // resolution
    return tuple(np.kron(a, np.ones((scale, scale), dtype=np.uint8)) for a in arrays)


def jagged(angle, *terms):
    return 1.0 + sum(a * np.sin(f * angle + p) for a, f, p in terms)


def ground_crack(x, y):
    """A zigzag split in the ground with two pebbles kicked up."""
    zig = 0.07 * np.sign(np.sin(x * 14.0)) * np.abs(np.sin(x * 14.0)) ** 0.5
    line = 1.0 - np.abs(y - 0.1 - zig) / (0.06 * (1.0 - np.abs(x) / 0.75).clip(0, None) + 1e-6)
    line = np.where(np.abs(x) < 0.75, line, 0.0)
    band = np.full(x.shape, OUTLINE)
    for cx, cy, r in ((-0.3, -0.12, 0.08), (0.25, -0.2, 0.07)):
        pebble = 1.0 - np.hypot(x - cx, y - cy) / r
        band = np.where(pebble > line, np.where(y < cy, CORE, BODY), band)
        line = np.maximum(line, pebble)
    return line, band


HOLE_CENTRE_Y, HOLE_RX, HOLE_RY = 0.1, 0.78, 0.24


def hole_radius(x, y):
    """Elliptical distance from the hole centre with a torn edge (1 on the edge)."""
    angle = np.arctan2(y - HOLE_CENTRE_Y, x)
    edge = jagged(angle, (0.1, 5, 0.3), (0.06, 11, 1.7))
    return np.hypot(x / HOLE_RX, (y - HOLE_CENTRE_Y) / HOLE_RY) / edge


def hole_back(x, y):
    """The dark opening and its far rim of earth."""
    r = hole_radius(x, y)
    opening = 1.0 - r
    rim = 1.0 - np.abs(r - 1.18) / 0.2
    far = y < HOLE_CENTRE_Y + 0.02
    rim = np.where(far, rim, 0.0)
    thickness = np.maximum(np.where(opening > 0, 0.9, 0.0), rim)
    band = np.where(opening > 0, OUTLINE, np.where(y < HOLE_CENTRE_Y - 0.25, CORE, BODY))
    return thickness, band


def hole_front(x, y):
    """The near rim of torn earth with clods heaped on it."""
    r = hole_radius(x, y)
    lip = 1.0 - np.abs(r - 1.05) / 0.28
    near = y > HOLE_CENTRE_Y - 0.02
    lip = np.where(near, lip, 0.0)
    band = np.where(y < HOLE_CENTRE_Y + 0.2, CORE, BODY)
    for cx, cy, rad in ((-0.62, 0.12, 0.16), (-0.25, 0.33, 0.14), (0.18, 0.34, 0.15), (0.58, 0.18, 0.15),
                        (0.86, 0.04, 0.1), (-0.88, 0.0, 0.1)):
        clod = 1.0 - np.hypot(x - cx, (y - cy) * 1.25) / rad
        band = np.where(clod > lip, np.where(y < cy - rad * 0.2, CORE, BODY), band)
        lip = np.maximum(lip, clod)
    return lip, band


def dirt_clod(x, y):
    """An irregular lump of earth, lit from the upper left."""
    angle = np.arctan2(y, x)
    r = np.hypot(x, y) / (0.62 * jagged(angle, (0.16, 3, 0.4), (0.1, 7, 2.1)))
    band = np.where(x + y < -0.15, CORE, BODY)
    return 1.0 - r, band


# Splash spikes: (angle degrees, length, width) clockwise from the top.
SPLASH_SPIKES = ((-90, 1.0, 0.16), (-55, 0.7, 0.12), (-22, 0.92, 0.14), (12, 0.6, 0.11), (40, 0.86, 0.15),
                 (75, 0.66, 0.12), (105, 0.9, 0.14), (140, 0.58, 0.11), (168, 0.95, 0.15),
                 (200, 0.64, 0.12), (232, 0.88, 0.14))
SPLASH_DROPS = ((-72, 0.93, 0.07), (-5, 0.97, 0.06), (58, 0.9, 0.07), (125, 0.86, 0.06), (185, 0.94, 0.07),
                (250, 0.95, 0.06))


def impact_splash(x, y):
    """The impact frame: a heavy core burst with tapering splash spikes and loose droplets."""
    distance = np.hypot(x, y)
    angle = np.arctan2(y, x)
    core = 1.0 - distance / (0.36 * jagged(angle, (0.12, 6, 0.0), (0.06, 13, 0.9)))
    thickness = core
    for degrees, length, width in SPLASH_SPIKES:
        a = math.radians(degrees)
        along = x * math.cos(a) + y * math.sin(a)
        across = -x * math.sin(a) + y * math.cos(a)
        taper = width * np.clip(1.0 - along / (0.95 * length), 0.0, None)
        spike = np.where((along > 0) & (along < 0.95 * length), 1.0 - np.abs(across) / np.maximum(taper, 1e-6), 0.0)
        thickness = np.maximum(thickness, spike)
    for degrees, reach, radius in SPLASH_DROPS:
        a = math.radians(degrees)
        drop = 1.0 - np.hypot(x - reach * math.cos(a), y - reach * math.sin(a)) / radius
        thickness = np.maximum(thickness, drop)
    band = np.where(distance < 0.3, CORE, np.where(np.clip(thickness * 1.2, 0, 1) > 0.72, CORE, BODY))
    return thickness, band


def splash_shards(x, y):
    """The splash breaking apart: a broken ring of stretched droplets flying outward."""
    distance = np.hypot(x, y)
    angle = np.arctan2(y, x)
    thickness = np.zeros(x.shape)
    for k in range(10):
        a = math.radians(k * 36.0 + 9.0 * (k % 3))
        reach = 0.72 + 0.12 * ((k * 7) % 3) / 2.0
        along = x * math.cos(a) + y * math.sin(a) - reach
        across = -x * math.sin(a) + y * math.cos(a)
        shard = 1.0 - np.hypot(along / 0.17, across / 0.055)
        thickness = np.maximum(thickness, shard)
    ring = 1.0 - np.abs(distance - 0.55) / 0.035
    ring = np.where(np.sin(angle * 5.0 + 0.6) > 0.2, ring, 0.0)
    thickness = np.maximum(thickness, ring)
    return thickness, None


def shock_ring(x, y):
    """A thin ring; its centre line is the bright core."""
    return 1.0 - np.abs(np.hypot(x, y) - 0.8) / 0.09, None


SMALL_CELLS = (
    (ground_crack, 64), (hole_back, 64), (hole_front, 64), (dirt_clod, 16), (impact_splash, 128),
    (splash_shards, 128), (shock_ring, 64),
)


def put_cell(sheet: np.ndarray, index: int, arrays) -> None:
    band, fade, mask = arrays
    column, row = index % COLUMNS, index // COLUMNS
    y0, x0 = row * CELL_SIZE, column * CELL_SIZE
    sheet[y0:y0 + CELL_SIZE, x0:x0 + CELL_SIZE, 0] = band
    sheet[y0:y0 + CELL_SIZE, x0:x0 + CELL_SIZE, 1] = fade
    sheet[y0:y0 + CELL_SIZE, x0:x0 + CELL_SIZE, 3] = mask


def build_sheet() -> Image.Image:
    sheet = np.zeros((ROWS * CELL_SIZE, COLUMNS * CELL_SIZE, 4), dtype=np.uint8)
    frame_count = len(VINE_FRAMES)
    for pose in range(frame_count):
        arrays = draw_vine(pose)
        put_cell(sheet, pose, arrays)
        put_cell(sheet, frame_count + pose, tuple(a[:, ::-1] for a in arrays))
    for offset, (shape, resolution) in enumerate(SMALL_CELLS):
        put_cell(sheet, 2 * frame_count + offset, draw_small(shape, resolution))
    return Image.fromarray(sheet, "RGBA")


def main() -> None:
    output = Path(sys.argv[1]) if len(sys.argv) > 1 else DEFAULT_OUTPUT
    sheet = build_sheet()
    output.parent.mkdir(parents=True, exist_ok=True)
    sheet.save(output)
    print(f"Wrote {output} ({sheet.width}x{sheet.height}, {COLUMNS}x{ROWS} cells)")


if __name__ == "__main__":
    main()
