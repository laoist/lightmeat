# SPDX-License-Identifier: GPL-3.0-or-later
#
# This file draws the lightmeat mark, as dots. The licence above is for the
# file. The name "lightmeat" and the mark are not licensed: they may be used to
# say where this work came from, and not as the name or the mark of anything
# else (README.md, "Licence").

"""Draws the mark as dots for the meter's own screen, which shows it in the
switch-on picture (docs/spec-v1.md, "Screen and controls").

  python3 tools/draw_mark.py           prints the dots, one character to a dot, and
                                       fails if lib/display/mark_dots.h has others
  python3 tools/draw_mark.py --write   writes lib/display/mark_dots.h

The shapes are the ones in tools/brand.py, which docs/mark.svg is drawn from,
so the mark has one source. The screen has one colour, so this is the mark's
one-colour form (docs/brand.md): the slab is lit, and the bone and the line of
fat are cut out of it.

How: each dot is looked at in 16 places, and is lit when at least half of them
are inside the slab and outside the bone and the fat.
"""
import math
import pathlib
import re
import sys
import textwrap

import brand
from licences import notice

TABLE = brand.ROOT / "lib/display/mark_dots.h"
# How many dots tall. The name stands under the mark in the large text, whose
# tallest letters start 39 dots down, so this leaves two dark rows between them.
HEIGHT = 37
PLACES = 4  # each dot is looked at in this many places across, and as many down
STEPS = 24  # each curve is taken as this many straight lines


def outline(path):
    """A path of M, L, C and Z, which is all brand.py's paths use, as points
    joined by straight lines."""
    points = []
    for command, numbers in re.findall(r"([MLCZ])([^MLCZ]*)", path):
        n = [float(number) for number in numbers.split()]
        if command in "ML":
            points.append((n[0], n[1]))
        elif command == "C":
            x, y = points[-1]
            for step in range(1, STEPS + 1):
                t = step / STEPS
                u = 1 - t
                points.append((u ** 3 * x + 3 * u * u * t * n[0] + 3 * u * t * t * n[2] + t ** 3 * n[4],
                               u ** 3 * y + 3 * u * u * t * n[1] + 3 * u * t * t * n[3] + t ** 3 * n[5]))
    return points


def inside(shape, x, y):
    """Whether a point is inside a closed outline: a line from it to the left
    crosses the outline an odd number of times."""
    odd = False
    for (x1, y1), (x2, y2) in zip(shape, shape[1:] + shape[:1]):
        if (y1 > y) != (y2 > y) and x < x1 + (y - y1) * (x2 - x1) / (y2 - y1):
            odd = not odd
    return odd


def distance(line, x, y):
    """How far a point is from a line of joined points."""
    nearest = math.inf
    for (x1, y1), (x2, y2) in zip(line, line[1:]):
        along_x, along_y = x2 - x1, y2 - y1
        t = ((x - x1) * along_x + (y - y1) * along_y) / (along_x ** 2 + along_y ** 2)
        t = max(0, min(1, t))
        nearest = min(nearest, math.hypot(x - x1 - t * along_x, y - y1 - t * along_y))
    return nearest


def dots():
    """The mark as rows of dots, top row first: "#" is lit and "." is dark."""
    slab, fat = outline(brand.SLAB), outline(brand.FAT)
    bone_x, bone_y, outer, inner = brand.BONE
    left, top = min(x for x, _ in slab), min(y for _, y in slab)
    size = (max(y for _, y in slab) - top) / HEIGHT  # one dot, in the mark's own units
    width = math.ceil((max(x for x, _ in slab) - left) / size)

    def lit(x, y):
        return (inside(slab, x, y) and not inner <= math.hypot(x - bone_x, y - bone_y) <= outer
                and distance(fat, x, y) > brand.FAT_WIDTH / 2)

    def dot(column, row):
        places = [(left + (column + (i + 0.5) / PLACES) * size, top + (row + (j + 0.5) / PLACES) * size)
                  for i in range(PLACES) for j in range(PLACES)]
        return "#" if 2 * sum(lit(x, y) for x, y in places) >= len(places) else "."

    return ["".join(dot(column, row) for column in range(width)) for row in range(HEIGHT)]


def table(rows):
    """The dots as lib/display/mark_dots.h: a row of the table is a row of
    dots, with the dots themselves in the comment beside it."""
    width = len(rows[0])
    lines = [
        "// " + notice(TABLE.relative_to(brand.ROOT).as_posix()),
        "//",
        *("// " + line for line in textwrap.wrap(brand.KEPT_BACK, 77)),
        "",
        "#pragma once",
        "#include <cstdint>",
        "",
        "// The mark as dots, for the switch-on picture: its one-colour form, with the",
        "// bone and the line of fat cut out of the slab (docs/brand.md).",
        "//",
        "// Written by tools/draw_mark.py from the shapes docs/mark.svg is drawn from,",
        "// and not to be changed by hand: tools/check.sh fails if the two differ. Each",
        "// row is a row of dots, 8 to a byte with the lowest bit at the left, as the",
        "// screen library's XBM drawing takes them.",
        "const int kMarkWidth = %d;" % width,
        "const int kMarkHeight = %d;" % len(rows),
        "const uint8_t kMarkDots[] = {",
    ]
    for row in rows:
        padded = row.ljust(-(-width // 8) * 8, ".")
        octets = [sum(1 << bit for bit in range(8) if padded[at + bit] == "#") for at in range(0, len(padded), 8)]
        lines.append("    %s  // %s" % (" ".join("0x%02x," % octet for octet in octets), row))
    return "\n".join(lines + ["};", ""])


if __name__ == "__main__":
    rows = dots()
    print("\n".join(rows))
    if sys.argv[1:] == ["--write"]:
        TABLE.write_text(table(rows))
        print("wrote %s" % TABLE.relative_to(brand.ROOT))
    elif not TABLE.exists() or TABLE.read_text() != table(rows):
        sys.exit("lib/display/mark_dots.h does not have these dots: python3 tools/draw_mark.py --write")
