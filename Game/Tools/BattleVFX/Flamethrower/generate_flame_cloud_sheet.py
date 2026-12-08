"""Generate the Flamethrower flame-cloud sprite sheet.

Writes a 2x2 sheet of pixel-art cloud puffs. The sheet stores data, not final
colour, so the Unreal material owns the palette:

    R = toon band  (0.0 outline, 0.5 body, 1.0 hot core)
    G = thickness  (low at the rim, 1.0 at the centre; drives burn-away)
    A = shape mask (1 inside the puff, 0 outside)

Deterministic: the same seed always produces the same file.

Usage:
    python generate_flame_cloud_sheet.py [output.png]
"""

from __future__ import annotations

import math
import random
import sys
from pathlib import Path

from PIL import Image

CELL_SIZE = 64
GRID = 2
SEED = 20261116
PUFFS_PER_CLOUD = (6, 8)
OUTLINE_BAND = 0.16
CORE_BAND = 0.58

DEFAULT_OUTPUT = (
    Path(__file__).resolve().parents[3]
    / "SourceAssets/Presentation/Battle/MoveVFX/Flamethrower/T_FlameCloud_Sheet.png"
)


def build_puffs(rng: random.Random) -> list[tuple[float, float, float]]:
    """Return (x, y, radius) circles forming one lumpy cloud inside a cell."""
    centre = CELL_SIZE / 2
    puffs = [(centre, centre, CELL_SIZE * 0.24)]
    for _ in range(rng.randint(*PUFFS_PER_CLOUD)):
        angle = rng.uniform(0, math.tau)
        distance = rng.uniform(CELL_SIZE * 0.12, CELL_SIZE * 0.24)
        radius = rng.uniform(CELL_SIZE * 0.11, CELL_SIZE * 0.19)
        puffs.append(
            (centre + math.cos(angle) * distance, centre + math.sin(angle) * distance, radius)
        )
    return puffs


def thickness_at(x: float, y: float, puffs: list[tuple[float, float, float]]) -> float:
    """Return 0 outside the cloud, rising to 1 at the centre of the thickest puff."""
    best = 0.0
    for px, py, radius in puffs:
        best = max(best, 1.0 - math.hypot(x - px, y - py) / radius)
    return best


def draw_cell(sheet: Image.Image, column: int, row: int, rng: random.Random) -> None:
    puffs = build_puffs(rng)
    for y in range(CELL_SIZE):
        for x in range(CELL_SIZE):
            thickness = thickness_at(x + 0.5, y + 0.5, puffs)
            if thickness <= 0.0:
                continue
            if thickness < OUTLINE_BAND:
                band = 0
            elif thickness < CORE_BAND:
                band = 128
            else:
                band = 255
            erosion = int(round((0.12 + 0.88 * min(thickness, 1.0)) * 255))
            sheet.putpixel(
                (column * CELL_SIZE + x, row * CELL_SIZE + y), (band, erosion, 0, 255)
            )


def main() -> None:
    output = Path(sys.argv[1]) if len(sys.argv) > 1 else DEFAULT_OUTPUT
    rng = random.Random(SEED)
    sheet = Image.new("RGBA", (CELL_SIZE * GRID, CELL_SIZE * GRID), (0, 0, 0, 0))
    for row in range(GRID):
        for column in range(GRID):
            draw_cell(sheet, column, row, rng)
    output.parent.mkdir(parents=True, exist_ok=True)
    sheet.save(output)
    print(f"Wrote {output} ({sheet.width}x{sheet.height}, {GRID}x{GRID} cells)")


if __name__ == "__main__":
    main()
