"""Generate the Ice Beam shape sprite sheet.

Writes a 2x2 sheet of pixel-art ice shapes. Like the Flamethrower cloud sheet,
it stores data, not final colour, so the Unreal material owns the palette:

    R = toon band  (0.0 outline, 0.5 body, 1.0 bright core)
    G = thickness  (low at the rim, 1.0 at the centre; drives fade-away)
    A = shape mask (1 inside the shape, 0 outside)

Cells (sub-image index, row-major):
    0 = beam streak   (long capsule along V; velocity-aligned beam segments)
    1 = ice shard     (faceted diamond along V)
    2 = sparkle       (four-point twinkle)
    3 = snow crystal  (six-armed crystal for the impact)

Deterministic: no randomness, the same file every run.

Usage:
    python generate_ice_beam_sheet.py [output.png]
"""

from __future__ import annotations

import math
import sys
from pathlib import Path
from typing import Callable

from PIL import Image

CELL_SIZE = 64
GRID = 2
OUTLINE_BAND = 0.14
CORE_BAND = 0.52

DEFAULT_OUTPUT = (
    Path(__file__).resolve().parents[3]
    / "SourceAssets/Presentation/Battle/MoveVFX/IceBeam/T_IceBeam_Sheet.png"
)

# A shape maps a cell-local point (-1..1 on both axes, +y down) to
# (thickness, band_override): thickness <= 0 is outside the shape, and a
# non-None override forces that toon band inside the outline.
Shape = Callable[[float, float], tuple[float, int | None]]
BODY, CORE = 128, 255


def diamond(x: float, y: float, half_width: float, half_height: float) -> float:
    """Return 1 at the centre of a diamond, falling to 0 at its edge."""
    return 1.0 - (abs(x) / half_width + abs(y) / half_height)


def rotate(x: float, y: float, degrees: float) -> tuple[float, float]:
    angle = math.radians(degrees)
    cos_a, sin_a = math.cos(angle), math.sin(angle)
    return x * cos_a - y * sin_a, x * sin_a + y * cos_a


def streak(x: float, y: float) -> tuple[float, int | None]:
    """A long capsule; the thickness is the distance to its centre segment."""
    half_length, radius = 0.78, 0.2
    nearest_y = max(-half_length, min(half_length, y))
    distance = math.hypot(x, y - nearest_y)
    taper = 1.0 - 0.35 * abs(nearest_y) / half_length
    return 1.0 - distance / (radius * taper), None


def shard(x: float, y: float) -> tuple[float, int | None]:
    """A tall diamond whose left facet is lit and right facet stays in body tone."""
    thickness = diamond(x, y, 0.42, 0.92)
    return thickness, CORE if x < -0.03 else BODY


def sparkle(x: float, y: float) -> tuple[float, int | None]:
    """A four-point twinkle built from two crossed thin diamonds."""
    arms = max(diamond(x, y, 0.16, 0.9), diamond(x, y, 0.9, 0.16))
    centre = 1.0 - math.hypot(x, y) / 0.3
    return max(arms, centre), None


def snow_crystal(x: float, y: float) -> tuple[float, int | None]:
    """Six arms, each with a pair of angled barbs, around a small hexagonal centre."""
    best = 0.0
    for degrees in (0.0, 60.0, 120.0):
        rx, ry = rotate(x, y, degrees)
        best = max(best, diamond(rx, ry, 0.12, 0.95))
        for barb_y in (-0.52, 0.52):
            for barb_angle in (-50.0, 50.0):
                bx, by = rotate(rx, ry - barb_y, barb_angle if barb_y > 0 else -barb_angle)
                best = max(best, diamond(bx, by + math.copysign(0.14, barb_y), 0.07, 0.2))
    hexagon = 1.0 - max(abs(x) * 0.866 + abs(y) * 0.5, abs(y)) / 0.24
    return max(best, hexagon), None


SHAPES: tuple[Shape, ...] = (streak, shard, sparkle, snow_crystal)


def draw_cell(sheet: Image.Image, index: int, shape: Shape) -> None:
    column, row = index % GRID, index // GRID
    for py in range(CELL_SIZE):
        for px in range(CELL_SIZE):
            x = (px + 0.5) / CELL_SIZE * 2.0 - 1.0
            y = (py + 0.5) / CELL_SIZE * 2.0 - 1.0
            thickness, band_override = shape(x, y)
            if thickness <= 0.0:
                continue
            thickness = min(thickness * 1.2, 1.0)
            if thickness < OUTLINE_BAND:
                band = 0
            elif band_override is not None:
                band = band_override
            elif thickness >= CORE_BAND:
                band = CORE
            else:
                band = BODY
            fade = int(round((0.12 + 0.88 * thickness) * 255))
            sheet.putpixel((column * CELL_SIZE + px, row * CELL_SIZE + py), (band, fade, 0, 255))


def main() -> None:
    output = Path(sys.argv[1]) if len(sys.argv) > 1 else DEFAULT_OUTPUT
    sheet = Image.new("RGBA", (CELL_SIZE * GRID, CELL_SIZE * GRID), (0, 0, 0, 0))
    for index, shape in enumerate(SHAPES):
        draw_cell(sheet, index, shape)
    output.parent.mkdir(parents=True, exist_ok=True)
    sheet.save(output)
    print(f"Wrote {output} ({sheet.width}x{sheet.height}, {GRID}x{GRID} cells)")


if __name__ == "__main__":
    main()
