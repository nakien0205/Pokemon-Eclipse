"""Recover the native pixel grid of an enlarged reference sprite screenshot.

Usage:
    python measure_reference.py <screenshot.png> [--out <native.png>] [--period <n>]

Reference screenshots are usually scaled by a non-integer factor, so judging
them by eye gives the wrong level of detail. This finds how many screen pixels
make one sprite pixel, resamples one colour per sprite pixel, and reports the
true width and height to draw at. Study material only: never import the result.
"""
import argparse
from pathlib import Path

import numpy
from PIL import Image

MIN_PERIOD, PERIOD_STEP = 2, 0.01
ALPHA_CUTOFF = 128
RUN_EDGE_THRESHOLD = 60     # summed RGB change that counts as a new sprite pixel
SEARCH_SPREAD = 0.08        # refine the period within this fraction of the rough estimate


def _edge_profile(pixels, axis):
    """Return summed colour change between neighbouring screen pixels along one axis."""
    colour = pixels[:, :, :3].astype(float) * (pixels[:, :, 3:4] / 255.0)
    return numpy.abs(numpy.diff(colour, axis=axis)).sum(axis=2).sum(axis=1 - axis)


def _score(profile, period, offset):
    lines = numpy.round(numpy.arange(offset, len(profile) - 1, period)).astype(int)
    return profile[lines].mean()


def _run_lengths(pixels):
    """Return lengths of horizontal runs between strong colour changes."""
    colour = pixels[:, :, :3].astype(int)
    runs = []
    for row in colour[::3]:
        start = 0
        for x in range(1, len(row)):
            if numpy.abs(row[x] - row[x - 1]).sum() > RUN_EDGE_THRESHOLD:
                runs.append(x - start)
                start = x
    return [run for run in runs if run >= MIN_PERIOD]


def find_period(pixels):
    """Return the screen-pixels-per-sprite-pixel of an enlarged sprite.

    The commonest run of one colour is a single sprite pixel, which gives a
    rough period. Whole multiples line up with colour edges just as well, so
    the search for the exact value stays close to that rough estimate.
    """
    runs = _run_lengths(pixels)
    commonest = numpy.bincount(runs).argmax()
    rough = numpy.mean([run for run in runs if abs(run - commonest) <= 1])
    profile = _edge_profile(pixels, axis=1)
    periods = numpy.arange(rough * (1 - SEARCH_SPREAD), rough * (1 + SEARCH_SPREAD), PERIOD_STEP)
    return float(max(periods, key=lambda period: max(
        _score(profile, period, offset) for offset in numpy.arange(0, period, 0.25))))


def _offset(profile, period):
    return max(numpy.arange(0, period, 0.1), key=lambda offset: _score(profile, period, offset))


def to_native(image, period=None):
    """Return (native RGBA image, period) for an enlarged screenshot.

    Pass `period` to override detection when the reported size looks wrong.
    """
    pixels = numpy.array(image.convert("RGBA"))
    period = period or find_period(pixels)
    starts = []
    for axis in (1, 0):
        offset = _offset(_edge_profile(pixels, axis), period) + 1
        starts.append(numpy.arange(offset % period, pixels.shape[axis] - period + 0.5, period))
    native = numpy.zeros((len(starts[1]), len(starts[0]), 4), numpy.uint8)
    for row, top in enumerate(starts[1]):
        for column, left in enumerate(starts[0]):
            x, y = int(round(left + period / 2)), int(round(top + period / 2))
            cell = pixels[max(y - 1, 0):y + 2, max(x - 1, 0):x + 2].reshape(-1, 4)
            native[row, column] = numpy.median(cell, axis=0)
    native[native[:, :, 3] < ALPHA_CUTOFF] = 0
    rows, columns = numpy.where(native[:, :, 3] > 0)
    native = native[rows.min():rows.max() + 1, columns.min():columns.max() + 1]
    return Image.fromarray(native), period


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("screenshot")
    parser.add_argument("--out")
    parser.add_argument("--period", type=float, help="screen pixels per sprite pixel, if detection is wrong")
    arguments = parser.parse_args()
    native, period = to_native(Image.open(arguments.screenshot), arguments.period)
    print(f"{period:.2f} screen pixels per sprite pixel; native size {native.width}x{native.height}")
    if arguments.out:
        native.save(arguments.out)
        print("saved", Path(arguments.out).resolve())


if __name__ == "__main__":
    main()
