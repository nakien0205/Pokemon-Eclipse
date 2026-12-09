"""Generate Earthquake's three source textures.

Like the other move sheets, every texture stores data, not final colour, so
the Unreal materials own the palettes:

    R = toon band  (0.0 outline, 0.5 body, 1.0 bright core)
    G = thickness  (drives the fade-away: low G disappears first as particle
                    alpha falls, and appears last as it rises)
    A = shape mask (1 inside the shape, 0 outside)

T_Earthquake_Sheet.png, 4x2 cells of 128 pixels (sub-image index, row-major):
    0 dust puff     (gathering dust, stomp puffs, dust kicked up by debris)
    1 dust cloud    (the impact burst and the lingering cloud)
    2 shock ring    (broken ring on the ground at the stomp)
    3 rock chunk    (debris thrown up along the crack, falling rocks)
    4 rock spike    (spikes erupting under the target)
    5 debris        (a scatter of small stones)
    6 ground burst  (radial fissures on the ground under the target)
    7 solid square  (the black backdrop card)

T_Earthquake_Ground.png, 512x512: the cracked-earth layer laid over the field
floor. Raised plates split by dark cracks, lit from the upper left, inside a
ragged oval. G rises toward the centre and varies per plate, so the layer
appears and dissolves plate by plate from the edge.

T_Earthquake_Crack.png, 256x64: the crack that races from the user to the
target. G falls along its length (high at the left, user end), so as particle
alpha rises the crack grows left to right.

Small shapes are drawn at a lower resolution and enlarged without smoothing,
so every texture keeps about the battle sprites' pixel size (about 5 world
units per pixel at the planned sprite sizes).

Deterministic: no randomness (noise is a fixed hash), the same files every run.

Usage:
    python generate_earthquake_textures.py [output folder]
"""

from __future__ import annotations

import math
import sys
from pathlib import Path
from typing import Callable

import numpy as np
from PIL import Image

OUTLINE, BODY, CORE = 0, 128, 255
OUTLINE_BAND = 0.16
CORE_BAND = 0.5
CELL_SIZE = 128
COLUMNS, ROWS = 4, 2
GROUND_SIZE = 512
CRACK_WIDTH, CRACK_HEIGHT = 256, 64

DEFAULT_OUTPUT = (
    Path(__file__).resolve().parents[3] / "SourceAssets/Presentation/Battle/MoveVFX/Earthquake"
)


# ---------------------------------------------------------------- helpers

def grid(width: int, height: int):
    """Pixel-centre coordinates from -1 to 1 on both axes (+y down)."""
    py, px = np.mgrid[0:height, 0:width] + 0.5
    return px / width * 2.0 - 1.0, py / height * 2.0 - 1.0


def jagged(angle, *terms):
    return 1.0 + sum(a * np.sin(f * angle + p) for a, f, p in terms)


def hash01(ix, iy, seed: float):
    """A fixed hash of integer coordinates to 0..1 (deterministic noise)."""
    value = np.sin(ix * 127.1 + iy * 311.7 + seed * 74.7) * 43758.5453
    return value - np.floor(value)


def pack(band, thickness, inside):
    """Pack (band, fade, mask) channels; fade follows the shared 0.12 floor."""
    fade = np.round((0.12 + 0.88 * np.clip(thickness, 0.0, 1.0)) * 255)
    return (np.where(inside, band, 0).astype(np.uint8), np.where(inside, fade, 0).astype(np.uint8),
            np.where(inside, 255, 0).astype(np.uint8))


def finish(band, thickness):
    """Apply the outline rule used by every move sheet, then pack."""
    inside = thickness > 0.0
    thickness = np.clip(thickness * 1.2, 0.0, 1.0)
    band = np.where(thickness < OUTLINE_BAND, OUTLINE, band)
    return pack(band, thickness, inside)


def to_image(arrays) -> Image.Image:
    band, fade, mask = arrays
    rgba = np.zeros(band.shape + (4,), dtype=np.uint8)
    rgba[..., 0], rgba[..., 1], rgba[..., 3] = band, fade, mask
    return Image.fromarray(rgba, "RGBA")


# ------------------------------------------------------------ sheet cells

# A shape maps cell-local points to (thickness, band or None).
Shape = Callable[[np.ndarray, np.ndarray], tuple[np.ndarray, np.ndarray | None]]


def lobes(x, y, circles, wobble):
    """Union of lumpy circles; each lobe is lit on its own upper left."""
    thickness = np.full(x.shape, -1.0)
    band = np.full(x.shape, BODY)
    for k, (cx, cy, radius) in enumerate(circles):
        angle = np.arctan2(y - cy, x - cx)
        lobe = 1.0 - np.hypot(x - cx, y - cy) / (radius * jagged(angle, (wobble, 7, k * 1.9)))
        lit = (x - cx) + (y - cy) < -0.45 * radius
        band = np.where(lobe > thickness, np.where(lit, CORE, BODY), band)
        thickness = np.maximum(thickness, lobe)
    return thickness, band


def dust_puff(x, y):
    """A lumpy round puff of a few lobes."""
    return lobes(x, y, ((0.0, 0.08, 0.5), (-0.4, 0.22, 0.32), (0.38, 0.2, 0.34), (0.06, -0.32, 0.36)), 0.08)


def dust_cloud(x, y):
    """A wide billowing cloud with a flattened base."""
    thickness, band = lobes(x, y, ((-0.58, 0.22, 0.32), (-0.22, 0.0, 0.42), (0.22, -0.06, 0.44),
                                   (0.6, 0.2, 0.32), (0.0, 0.3, 0.42), (-0.4, -0.2, 0.26)), 0.06)
    thickness = np.where(y > 0.48, thickness * np.clip((0.62 - y) / 0.14, 0.0, 1.0), thickness)
    return thickness, band


def shock_ring(x, y):
    """A broken ring; its centre line is the bright core."""
    angle = np.arctan2(y, x)
    width = 0.1 * np.clip(0.6 + 0.5 * np.sin(6 * angle + 0.4) + 0.3 * np.sin(11 * angle + 1.3), 0.0, 1.0)
    thickness = 1.0 - np.abs(np.hypot(x, y) - 0.8) / np.maximum(width, 1e-6)
    return np.where(width > 0.02, thickness, -1.0), None


def rock_chunk(x, y):
    """A faceted rock: the upper-left face lit, the rest in body tone."""
    angle = np.arctan2(y, x)
    thickness = 1.0 - np.hypot(x, y) / (0.74 * jagged(angle, (0.14, 3, 0.5), (0.08, 5, 2.0)))
    return thickness, np.where(x * 0.7 + y * 0.7 < -0.1, CORE, BODY)


def spike(x, y, base, tip, half_width):
    """Thickness of a jagged rock spike from base to tip, and its signed side."""
    (bx, by), (tx, ty) = base, tip
    length = math.hypot(tx - bx, ty - by)
    ux, uy = (tx - bx) / length, (ty - by) / length
    along = ((x - bx) * ux + (y - by) * uy) / length
    across = (x - bx) * -uy + (y - by) * ux
    width = half_width * np.clip(1.0 - along, 0.0, None) ** 0.9 * (1.0 + 0.12 * np.sin(along * 13.0))
    thickness = np.where((along >= 0) & (along <= 1), 1.0 - np.abs(across) / np.maximum(width, 1e-6), -1.0)
    return thickness, across


def rock_spike(x, y):
    """A tall jagged shard bursting up from the ground, with a smaller spur."""
    main, main_side = spike(x, y, (0.05, 0.95), (0.08, -0.95), 0.42)
    spur, spur_side = spike(x, y, (-0.32, 0.95), (-0.62, 0.15), 0.18)
    side = np.where(main >= spur, main_side, spur_side)
    return np.maximum(main, spur), np.where(side < -0.01, CORE, BODY)


def debris(x, y):
    """A scatter of small stones, each lit on its upper left."""
    thickness = np.full(x.shape, -1.0)
    band = np.full(x.shape, BODY)
    for k, (cx, cy, radius) in enumerate(((-0.55, -0.4, 0.17), (0.1, -0.62, 0.12), (0.52, -0.2, 0.19),
                                          (-0.18, 0.16, 0.21), (0.46, 0.52, 0.14), (-0.62, 0.56, 0.12))):
        angle = np.arctan2(y - cy, x - cx)
        stone = 1.0 - np.hypot(x - cx, y - cy) / (radius * jagged(angle, (0.15, 3, k * 1.7)))
        band = np.where(stone > thickness, np.where((x - cx) + (y - cy) < -0.04, CORE, BODY), band)
        thickness = np.maximum(thickness, stone)
    return thickness, band


def ground_burst(x, y):
    """Fissures radiating from a broken pit; the pit and crack centres glow."""
    distance = np.hypot(x, y)
    angle = np.arctan2(y, x)
    thickness = 1.0 - distance / (0.24 * jagged(angle, (0.15, 5, 0.7), (0.08, 9, 2.2)))
    for k, (degrees, length) in enumerate(((-80, 0.95), (-30, 0.78), (15, 0.92), (62, 0.7),
                                           (110, 0.9), (158, 0.75), (205, 0.93))):
        a = math.radians(degrees)
        along = x * math.cos(a) + y * math.sin(a)
        across = -x * math.sin(a) + y * math.cos(a) + 0.03 * np.sign(np.sin(along * 9.0 + k))
        width = 0.11 * np.clip(1.0 - along / length, 0.0, None) ** 0.8
        arm = np.where((along > 0) & (along < length), 1.0 - np.abs(across) / np.maximum(width, 1e-6), -1.0)
        thickness = np.maximum(thickness, arm)
    band = np.where((distance < 0.2) | (np.clip(thickness * 1.2, 0, 1) > 0.6), CORE, BODY)
    return thickness, band


def solid_square(x, y):
    """A full square for the black backdrop card."""
    return np.ones(x.shape), np.full(x.shape, BODY)


SHEET_CELLS: tuple[tuple[Shape, int], ...] = (
    (dust_puff, 32), (dust_cloud, 128), (shock_ring, 128), (rock_chunk, 16),
    (rock_spike, 32), (debris, 32), (ground_burst, 128), (solid_square, 16),
)


def draw_cell(shape: Shape, resolution: int):
    x, y = grid(resolution, resolution)
    thickness, band = shape(x, y)
    if band is None:
        band = np.where(np.clip(thickness * 1.2, 0, 1) >= CORE_BAND, CORE, BODY)
    scale = CELL_SIZE // resolution
    return tuple(np.kron(a, np.ones((scale, scale), dtype=np.uint8)) for a in finish(band, thickness))


def build_sheet() -> Image.Image:
    channels = [np.zeros((ROWS * CELL_SIZE, COLUMNS * CELL_SIZE), dtype=np.uint8) for _ in range(3)]
    for index, (shape, resolution) in enumerate(SHEET_CELLS):
        y0, x0 = (index // COLUMNS) * CELL_SIZE, (index % COLUMNS) * CELL_SIZE
        for channel, cell in zip(channels, draw_cell(shape, resolution)):
            channel[y0:y0 + CELL_SIZE, x0:x0 + CELL_SIZE] = cell
    return to_image(channels)


# ---------------------------------------------------- cracked-earth layer

PLATE_CELLS = 8  # jittered plate centres per side


def build_ground() -> Image.Image:
    x, y = grid(GROUND_SIZE, GROUND_SIZE)
    # Voronoi plates: nearest and second-nearest jittered centre.
    gx, gy = (x + 1.0) * PLATE_CELLS / 2.0, (y + 1.0) * PLATE_CELLS / 2.0
    cell_x, cell_y = np.floor(gx), np.floor(gy)
    nearest = np.full(x.shape, 9.0)
    second = np.full(x.shape, 9.0)
    plate = np.zeros(x.shape)
    for dx in (-1, 0, 1):
        for dy in (-1, 0, 1):
            ix, iy = cell_x + dx, cell_y + dy
            centre_x = ix + 0.15 + 0.7 * hash01(ix, iy, 1.0)
            centre_y = iy + 0.15 + 0.7 * hash01(ix, iy, 2.0)
            distance = np.hypot(gx - centre_x, gy - centre_y)
            closer = distance < nearest
            second = np.where(closer, nearest, np.minimum(second, distance))
            plate = np.where(closer, hash01(ix, iy, 3.0), plate)
            nearest = np.where(closer, distance, nearest)
    pixel = PLATE_CELLS / GROUND_SIZE  # one pixel in plate units
    crack = (second - nearest) < pixel * (2.2 + 1.6 * plate)
    # A plate's upper-left edge is raised into the light.
    lit = ~crack & np.roll(crack, (3, 3), axis=(0, 1))

    angle = np.arctan2(y, x)
    radius = np.hypot(x / 0.95, y / 0.8) / jagged(angle, (0.07, 5, 0.9), (0.05, 9, 2.4), (0.03, 17, 0.2))
    inside = radius < 1.0
    band = np.where(crack | (radius > 0.95), OUTLINE, np.where(lit, CORE, BODY))
    thickness = np.clip((1.0 - radius) * 1.8, 0.0, 1.0) * (0.72 + 0.28 * plate)
    return to_image(pack(band, thickness, inside))


# ------------------------------------------------------------ racing crack

# Centre line in pixels (u along the strip, v across), user end first.
CRACK_POINTS = ((3, 31), (21, 26), (40, 33), (52, 38), (71, 29), (84, 31), (104, 40), (119, 33),
                (130, 27), (151, 36), (165, 33), (181, 25), (199, 31), (206, 37), (226, 29), (253, 34))
# Side branches: (start, end, half width).
CRACK_BRANCHES = (((52, 37), (63, 52), 1.6), ((104, 39), (113, 56), 1.8), ((130, 29), (141, 11), 1.6),
                  ((181, 26), (192, 9), 1.8), ((206, 36), (217, 51), 1.5))
CRACK_PEBBLES = ((20, 40, 2.2), (66, 22, 2.0), (118, 45, 2.4), (170, 20, 2.0), (222, 42, 2.2))


def segment_distance(u, v, start, end):
    (su, sv), (eu, ev) = start, end
    du, dv = eu - su, ev - sv
    t = np.clip(((u - su) * du + (v - sv) * dv) / (du * du + dv * dv), 0.0, 1.0)
    return np.hypot(u - (su + t * du), v - (sv + t * dv)), t


def build_crack() -> Image.Image:
    v, u = np.mgrid[0:CRACK_HEIGHT, 0:CRACK_WIDTH] + 0.5
    distance = np.full(u.shape, 1e9)
    centre_v = np.zeros(u.shape)
    for start, end in zip(CRACK_POINTS, CRACK_POINTS[1:]):
        d, t = segment_distance(u, v, start, end)
        closer = d < distance
        centre_v = np.where(closer, start[1] + t * (end[1] - start[1]), centre_v)
        distance = np.minimum(distance, d)
    half_width = 4.6 - 1.4 * u / CRACK_WIDTH
    fissure = distance < half_width
    lip = ~fissure & (distance < half_width + 2.6)
    for start, end, width in CRACK_BRANCHES:
        d, t = segment_distance(u, v, start, end)
        fissure |= d < width * (1.0 - 0.6 * t)
    pebbles = np.zeros(u.shape, dtype=bool)
    lit_pebbles = np.zeros(u.shape, dtype=bool)
    for pu, pv, radius in CRACK_PEBBLES:
        pebble = np.hypot(u - pu, v - pv) < radius
        pebbles |= pebble
        lit_pebbles |= pebble & (u - pu + v - pv < -0.5)
    inside = fissure | lip | pebbles
    band = np.where(fissure, OUTLINE, np.where((lip & (v < centre_v)) | lit_pebbles, CORE, BODY))
    thickness = 1.0 - u / CRACK_WIDTH
    return to_image(pack(band, thickness, inside))


# ------------------------------------------------------------------- main

def main() -> None:
    folder = Path(sys.argv[1]) if len(sys.argv) > 1 else DEFAULT_OUTPUT
    folder.mkdir(parents=True, exist_ok=True)
    for name, image in (("T_Earthquake_Sheet", build_sheet()), ("T_Earthquake_Ground", build_ground()),
                        ("T_Earthquake_Crack", build_crack())):
        path = folder / f"{name}.png"
        image.save(path)
        print(f"Wrote {path} ({image.width}x{image.height})")


if __name__ == "__main__":
    main()
