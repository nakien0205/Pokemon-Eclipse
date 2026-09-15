"""Extract the owner's 18 type badges without resizing or changing RGBA pixels."""

import argparse
import hashlib
import json
from pathlib import Path

from PIL import Image


def split_badges(source: Path, destination: Path):
    sheet = Image.open(source).convert("RGBA")
    if sheet.size != (1024, 1024):
        raise ValueError("Expected the owner's 1024 x 1024 summary_ui.png")
    cells = {"normal": (588, 440), "fighting": (804, 440)}
    rows = (
        ("flying", "poison", "ground", "rock"),
        ("bug", "ghost", "steel", "fire"),
        ("water", "grass", "electric", "psychic"),
        ("ice", "dragon", "dark", "fairy"),
    )
    for row, names in enumerate(rows):
        for column, name in enumerate(names):
            cells[name] = (4 + 216 * column, 528 + 88 * row)
    destination.mkdir(parents=True, exist_ok=True)
    manifest = {"source_sha256": hashlib.sha256(source.read_bytes()).hexdigest(),
                "size": [200, 80], "badges": {}}
    for name, (x, y) in cells.items():
        bounds = (x, y, x + 200, y + 80)
        badge = sheet.crop(bounds)
        alpha_bounds = badge.getchannel("A").getbbox()
        if not alpha_bounds or not (0 < alpha_bounds[0] < alpha_bounds[2] < 200
                                   and 0 < alpha_bounds[1] < alpha_bounds[3] < 80):
            raise ValueError(f"Badge {name} touches the crop edge: {alpha_bounds}")
        path = destination / f"T_TypeBadge_{name}.png"
        if path.exists():
            raise FileExistsError(path)
        badge.save(path)
        assert Image.open(path).convert("RGBA").tobytes() == badge.tobytes()
        manifest["badges"][name] = {"bounds": bounds, "alpha_bounds": alpha_bounds}
    (destination / "type_badges.json").write_text(json.dumps(manifest, indent=2) + "\n")
    print(json.dumps(manifest, indent=2))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    split_badges(args.source, args.destination)
