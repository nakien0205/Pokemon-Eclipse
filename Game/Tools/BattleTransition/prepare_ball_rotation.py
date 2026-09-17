"""Turn the approved 4x3 ball sheet into a transparent, centered Paper 2D atlas.

The generated source includes a printed checkerboard. The black outer contour
defines each ball's silhouette; this script changes only the outside pixels.
"""

from argparse import ArgumentParser
from pathlib import Path

from PIL import Image


COLUMNS = 4
ROWS = 3
OUTPUT_CELL_SIZE = 288
OUTLINE_DARKNESS = 85


def extract_frame(source: Image.Image, column: int, row: int) -> Image.Image:
    cell_width = source.width // COLUMNS
    cell_height = source.height // ROWS
    cell = source.crop(
        (
            column * cell_width,
            row * cell_height,
            (column + 1) * cell_width,
            (row + 1) * cell_height,
        )
    ).convert("RGB")
    pixels = cell.load()
    mask = Image.new("L", cell.size)
    mask_pixels = mask.load()
    left = cell_width // 10
    right = cell_width - left
    occupied_rows = 0
    for y in range(cell_height):
        outline = [
            x
            for x in range(left, right)
            if max(pixels[x, y]) < OUTLINE_DARKNESS
        ]
        if not outline:
            continue
        occupied_rows += 1
        for x in range(outline[0], outline[-1] + 1):
            mask_pixels[x, y] = 255
    if occupied_rows < cell_height // 3:
        raise ValueError(f"No usable ball outline in cell ({column}, {row})")
    bounds = mask.getbbox()
    if bounds is None:
        raise ValueError(f"Empty ball in cell ({column}, {row})")
    rgba = cell.convert("RGBA")
    rgba.putalpha(mask)
    ball = rgba.crop(bounds)
    if ball.width > OUTPUT_CELL_SIZE or ball.height > OUTPUT_CELL_SIZE:
        raise ValueError(f"Ball exceeds output cell in ({column}, {row})")
    frame = Image.new("RGBA", (OUTPUT_CELL_SIZE, OUTPUT_CELL_SIZE))
    frame.alpha_composite(
        ball,
        ((OUTPUT_CELL_SIZE - ball.width) // 2, (OUTPUT_CELL_SIZE - ball.height) // 2),
    )
    return frame


def main() -> None:
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    source = Image.open(args.source)
    if source.size != (1448, 1086):
        raise ValueError(f"Unexpected approved sheet size: {source.size}")
    atlas = Image.new(
        "RGBA", (COLUMNS * OUTPUT_CELL_SIZE, ROWS * OUTPUT_CELL_SIZE)
    )
    for row in range(ROWS):
        for column in range(COLUMNS):
            atlas.alpha_composite(
                extract_frame(source, column, row),
                (column * OUTPUT_CELL_SIZE, row * OUTPUT_CELL_SIZE),
            )
    args.output.parent.mkdir(parents=True, exist_ok=True)
    atlas.save(args.output)
    print(f"Saved {args.output}: {atlas.size}, {atlas.mode}")


if __name__ == "__main__":
    main()
