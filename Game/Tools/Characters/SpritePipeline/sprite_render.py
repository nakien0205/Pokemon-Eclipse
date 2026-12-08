"""Export a checked character: native PNG frames, sheet, manifest and previews.

Rendering is exact: one grid character becomes one pixel, and every preview is
a nearest-neighbour enlargement of those same pixels. Nothing here resamples,
smooths or recolours.
"""
import json

from PIL import Image

from sprite_model import VIEWS

PREVIEW_SCALE = 12
PREVIEW_BACKGROUND = (120, 168, 104, 255)


def render(character, rows):
    """Return one frame on the character's canvas, centred, soles on the sole line."""
    canvas = character.canvas
    image = Image.new("RGBA", (canvas, canvas), (0, 0, 0, 0))
    left = (canvas - len(rows[0])) // 2
    top = character.sole_row - len(rows)
    for y, row in enumerate(rows):
        for x, key in enumerate(row):
            image.putpixel((left + x, top + y), character.palette[key])
    return image


def enlarge(image):
    """Return an exact nearest-neighbour enlargement on the preview background."""
    size = (image.width * PREVIEW_SCALE, image.height * PREVIEW_SCALE)
    preview = Image.new("RGBA", size, PREVIEW_BACKGROUND)
    preview.alpha_composite(image.resize(size, Image.NEAREST))
    return preview


def strip(character, images):
    """Return the images side by side on one transparent native-size sheet."""
    canvas = character.canvas
    sheet = Image.new("RGBA", (canvas * len(images), canvas), (0, 0, 0, 0))
    for index, image in enumerate(images):
        sheet.alpha_composite(image, (index * canvas, 0))
    return sheet


def _clip_entry(clip):
    entry = {"frames": list(clip.frames), "fps": clip.fps}
    if any(run != 1 for run in clip.runs):
        entry["runs"] = list(clip.runs)
    return entry


def manifest(character):
    """Return the import manifest: identity, Unreal target, cell size, frame order and clips."""
    return {"name": character.name,
            "unreal": {"root": character.unreal_root, "pixels_per_unit": character.pixels_per_unit},
            "cell": character.canvas, "sole_row": character.sole_row,
            "frames": list(character.frames),
            "idles": {view: character.idle_name(view) for view in VIEWS},
            "clips": {clip.name: _clip_entry(clip) for clip in character.clips}}


def export(character, out):
    """Write every output for a character into the directory `out`."""
    name, canvas = character.name, character.canvas
    (out / "frames").mkdir(parents=True, exist_ok=True)
    (out / "previews").mkdir(exist_ok=True)
    native = {frame: render(character, rows) for frame, rows in character.frames.items()}
    for frame, image in native.items():
        image.save(out / "frames" / f"{frame}_{canvas}x{canvas}.png")
    views = [view for view in VIEWS if character.idle_name(view) in native]
    review_rows = [strip(character, [native[f] for f in native if character.view_of(f) == view])
                   for view in views]
    for clip in character.clips:
        frames = [enlarge(native[frame]).convert("RGB") for frame in clip.frames]
        frames[0].save(out / "previews" / f"{clip.name}.gif", save_all=True,
                       append_images=frames[1:], loop=0,
                       duration=[round(1000 * run / clip.fps) for run in clip.runs])
    review = Image.new("RGBA", (max(row.width for row in review_rows), canvas * len(review_rows)),
                       (0, 0, 0, 0))
    for index, row in enumerate(review_rows):
        review.alpha_composite(row, (0, index * canvas))
    enlarge(review).save(out / f"{name}_review.png")
    enlarge(strip(character, [native[character.idle_name(view)] for view in views])).save(
        out / f"{name}_Idle_review.png")
    strip(character, list(native.values())).save(out / f"{name}_sheet.png")
    (out / f"{name}_sheet.json").write_text(json.dumps(manifest(character), indent=2))
    return {"frames": len(native), "clips": len(character.clips)}
