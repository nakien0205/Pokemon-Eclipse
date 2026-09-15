"""Convert the owner-supplied Gen 7 symbol sheet into a UMG-compatible font.

The source sheet is read unchanged. Each opaque pixel becomes an outline square,
so the supplied numeral shapes are retained at any UI scale. Run with Python,
Pillow and fontTools; pass the source directory and destination .ttf path.
"""

import argparse
import json
from pathlib import Path

from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen
from PIL import Image


def build_font(source: Path, destination: Path) -> None:
    manifest = json.loads((source / "00_manifest.json").read_text())
    sheet = Image.open(source / "00_sheet0.png").convert("RGBA")
    glyph_info = manifest["textureInfo"]["glyph"]
    columns = manifest["textureInfo"]["sheetInfo"]["cols"]
    unit = 64
    glyphs = {}
    metrics = {}
    character_map = {}
    order = [".notdef"]

    for character, index in manifest["glyphMap"].items():
        name = f"uni{ord(character):04X}"
        order.append(name)
        character_map[ord(character)] = name
        pen = TTGlyphPen(None)
        origin_x = (index % columns) * (glyph_info["width"] + 1) + 1
        origin_y = (index // columns) * (glyph_info["height"] + 1) + 1
        for y in range(glyph_info["height"]):
            for x in range(glyph_info["width"]):
                red, green, blue, alpha = sheet.getpixel((origin_x + x, origin_y + y))
                if min(red, green, blue, alpha) < 128:
                    continue
                left = x * unit
                bottom = (glyph_info["baseline"] - y - 1) * unit
                pen.moveTo((left, bottom))
                pen.lineTo((left, bottom + unit))
                pen.lineTo((left + unit, bottom + unit))
                pen.lineTo((left + unit, bottom))
                pen.closePath()
        glyphs[name] = pen.glyph()
        metrics[name] = (manifest["glyphWidths"][str(index)]["char"] * unit, 0)

    # The sheet's L glyph already contains the complete level label. Existing
    # localized "Lv. N" strings therefore need zero-width v and period glyphs.
    for character in "v.":
        name = f"uni{ord(character):04X}"
        order.append(name)
        character_map[ord(character)] = name
        glyphs[name] = TTGlyphPen(None).glyph()
        metrics[name] = (0, 0)
    metrics[character_map[ord(" ")]] = (3 * unit, 0)
    glyphs[".notdef"] = glyphs[character_map[ord("?")]]
    metrics[".notdef"] = metrics[character_map[ord("?")]]

    font = FontBuilder(16 * unit, isTTF=True)
    font.setupGlyphOrder(order)
    font.setupCharacterMap(character_map)
    font.setupGlyf(glyphs)
    font.setupHorizontalMetrics(metrics)
    font.setupHorizontalHeader(ascent=12 * unit, descent=-4 * unit)
    font.setupNameTable({"familyName": "Gen 7 Special", "styleName": "Regular",
                         "uniqueFontIdentifier": "SolarusLocalGen7Special",
                         "fullName": "Gen 7 Special", "psName": "Gen7Special"})
    font.setupOS2(sTypoAscender=12 * unit, sTypoDescender=-4 * unit,
                 usWinAscent=12 * unit, usWinDescent=4 * unit)
    font.setupPost()
    font.setupMaxp()
    destination.parent.mkdir(parents=True, exist_ok=True)
    font.save(destination)
    print(f"Built {destination} ({len(character_map)} mapped characters)")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    arguments = parser.parse_args()
    build_font(arguments.source, arguments.destination)
