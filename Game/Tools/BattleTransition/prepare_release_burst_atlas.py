"""Convert the approved black-background release concept into a crisp RGBA atlas."""

from pathlib import Path

from PIL import Image


ROOT = Path(__file__).resolve().parents[2]
SOURCE = (
    ROOT
    / "SourceAssets"
    / "Presentation"
    / "Battle"
    / "PokemonTransition"
    / "ReleaseDraft"
    / "PokemonReleaseBurst-pixel-v2.png"
)
OUTPUT = (
    ROOT
    / "SourceAssets"
    / "Presentation"
    / "Battle"
    / "PokemonTransition"
    / "ReleaseBurst"
    / "PokemonReleaseBurstAtlas.png"
)
FRAME_COUNT = 3
BACKGROUND_THRESHOLD = 8


def main() -> None:
    source = Image.open(SOURCE).convert("RGB")
    if source.width != source.height * FRAME_COUNT:
        raise RuntimeError(
            f"Expected a 3x1 square-cell sheet, got {source.width}x{source.height}"
        )

    rgba = Image.new("RGBA", source.size, (0, 0, 0, 0))
    source_pixels = source.load()
    output_pixels = rgba.load()
    opaque_count = 0
    for y in range(source.height):
        for x in range(source.width):
            red, green, blue = source_pixels[x, y]
            if max(red, green, blue) <= BACKGROUND_THRESHOLD:
                continue
            output_pixels[x, y] = (red, green, blue, 255)
            opaque_count += 1

    if opaque_count == 0:
        raise RuntimeError("The prepared release atlas contains no visible pixels")
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    rgba.save(OUTPUT, optimize=True)
    print(
        f"Prepared {OUTPUT} ({source.width}x{source.height}, "
        f"{opaque_count} visible pixels)"
    )


if __name__ == "__main__":
    main()
