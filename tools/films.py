# SPDX-License-Identifier: GPL-3.0-or-later

"""Checks the films' tables in lib/films/films.cpp against their makers' figures.

Run: python3 tools/films.py
The makers' figures and their sources are in docs/research/film-reciprocity.md.
They are typed here as each maker prints them. From them the script works out
each film's points, prints them as lib/films/films.cpp types them, and fails
unless the table there has them: every row a maker publishes is a point of the
film's table, the table has no other point, and it starts where the maker says
correction does. Films whose maker publishes an exponent (Ilford, Kentmere,
Harman) are not here, and nor are the films with no figures: test/test_films
has those, and every row here once more, through the meter's own sums.

Model (docs/adr/0007): a film's points are metered times and the corrected
time for each. Between two points the corrected time is on a straight line
when both times are taken as logarithms, so the curve passes through every
point as it is typed. Below the first point nothing is corrected. Past the
last, the line of the last stretch carries on, and the meter marks the time as
one it cannot stand behind.

How a maker's row becomes a point:

- A time or a multiplier is the corrected time for that metered time.
- Stops are a lens opening, as Fuji states and as Kodak's "Change Aperture"
  says; Bergger does not say, and is read the same way. The time in the row is
  given through a lens opened that far, so its metered time is that many stops
  shorter: opened() below.
- Two figures for one time, which are a range ("1 - 2 sec") or two rows that
  disagree: every film here that has them is a negative film, and the longer
  is taken: longer() below.
- The first point is the longest time the maker says needs no correction,
  uncorrected. A maker that gives a step has no such time (Fuji: "less than
  120 seconds"): its first point is its first corrected row, and nothing is
  corrected under that row's metered time.
"""
import re
import sys
from math import log, log2
from pathlib import Path

TABLE = Path(__file__).parent.parent / "lib/films/films.cpp"

# A typed point may be this far, in stops, from the maker's: it is typed to a
# thousandth of a second.
ROUNDING = 0.001

# In place of the longest uncorrected time, for a maker that gives a step.
STEP = None


def opened(seconds, stops):
    """A row in stops: `seconds` given through a lens opened that many stops."""
    return (seconds / 2 ** stops, seconds)


def longer(*seconds):
    """Two figures a maker gives for one time, for a negative film."""
    return max(seconds)


# The name on the screen: (the longest time the maker says needs no correction,
# [(metered s, the maker's corrected s), ...]), using the maker's time where it
# prints one and its stops otherwise.
#
# Kodak: an "adjusted" time for each "indicated" time, or "Change Aperture" and
# only the lens opening. Its table for Tri-X is its average for most of its
# black-and-white films (docs/research/reciprocity-accuracy.md), and the meter
# follows it all the same.
TRI_X = (1 / 10, [(1, 2), (10, 50), (100, 1200)])
# Foma: a "lengthening of exposure" and a "correction of aperture number". The
# lengthening is the time. At 1 s they disagree for Fomapan 400: 1.5x, or one
# stop, which is 2x.
FOMAPAN_400 = (1 / 2, [(1, longer(1.5, 2)), (10, 60), (100, 800)])
# Rollei: its rows at 1 s and 2 s are ranges, "1 - 2 sec" and "3 - 4 sec".
RETRO_80S = (1 / 2, [(1, longer(1, 2)), (2, longer(3, 4)), (4, 8), (8, 24), (15, 60), (30, 180)])
FILMS = {
    # Fuji: +1/2 stop from 120 s to 1000 s, and none "less than 120 seconds".
    "Acros II": (STEP, [opened(120, 1 / 2), opened(1000, 1 / 2)]),
    "CHS 100 II": (1, [(2, 3), (4, 8), (8, 20), (15, 45)]),
    "Fomapan 100": (1 / 2, [(1, 2), (10, 80), (100, 1600)]),
    "Fomapan 200": (1 / 2, [(1, 3), (10, 90), (100, 1800)]),
    "Fomapan 400": FOMAPAN_400,
    # Bergger: in stops, and none for "exposures shorter than one second".
    "Pancro 400": (STEP, [opened(1, 1 / 2), opened(10, 1), opened(60, 2)]),
    # Fuji: one row, +1/3 stop at 4 minutes, and none to 128 s.
    "Provia 100F": (128, [opened(240, 1 / 3)]),
    "Retro 80S": RETRO_80S,
    "Retropan320": FOMAPAN_400,  # Foma prints Fomapan 400's table for it
    "RPX 25": (1, [(2, 3), (10, 20), (20, 50), (50, 180)]),
    "RPX 100": (1, [(2, 3), (5, 8), (10, 25), (20, 75), (30, 150)]),
    "RPX 400": (1 / 2, [(1, 2), (5, 10), (10, 30), (15, 55), (20, 80)]),
    "Superpan200": RETRO_80S,  # Rollei prints Retro 80S's table for it
    "T-Max 100": (1 / 10, [opened(1, 1 / 3), (10, 15), (100, 200)]),
    "T-Max 400": (1, [opened(10, 1 / 3), (100, 300)]),
    "Tri-X 320": TRI_X,  # Kodak prints one table for both
    "Tri-X 400": TRI_X,
    # Fuji: in stops, with a colour filter fitted (see the research file).
    "Velvia 50": (1, [opened(4, 1 / 3), opened(8, 1 / 2), opened(16, 2 / 3), opened(32, 1)]),
    "Velvia 100": (60, [opened(120, 1 / 3), opened(240, 1 / 2), opened(480, 2 / 3)]),
}


def points(uncorrected_to, rows):
    """A film's points: where correction starts, and then each of its maker's rows."""
    return ([] if uncorrected_to is STEP else [(uncorrected_to, uncorrected_to)]) + rows


def typed_tables(source):
    """The table each film has in lib/films/films.cpp, by the film's name."""
    number = r" *([\d.]+)f"
    arrays = {
        name: [(float(m), float(c)) for m, c in re.findall(r"\{%s,%s\}" % (number, number), rows)]
        for name, rows in re.findall(r"constexpr ReciprocityPoint (\w+)\[\] = \{(.*?)\n\};", source, re.S)
    }
    return {
        film: arrays.get(array)
        for film, array in re.findall(r'\{"([^"]+)", +[\d.]+f, table\((\w+)\)', source)
    }


def same(typed, made):
    """Whether a typed table is the one made from the maker's rows, to its rounding."""
    return typed is not None and len(typed) == len(made) and all(
        abs(log2(a / b)) < ROUNDING for one, other in zip(typed, made) for a, b in zip(one, other))


if __name__ == "__main__":
    typed = typed_tables(TABLE.read_text())
    unchecked = sorted(set(typed) - set(FILMS))
    if unchecked:
        sys.exit("tools/films.py has no maker's rows to check these films' tables against: %s"
                 % ", ".join(unchecked))
    wrong = []
    for name, (uncorrected_to, rows) in FILMS.items():
        made = points(uncorrected_to, rows)
        # A table is a curve: both times go up from each point to the next, and
        # there are two points at least, for the last stretch to carry on from.
        assert len(made) >= 2 and all(
            before < after for one, other in zip(made, made[1:]) for before, after in zip(one, other)), name
        (m0, c0), (m1, c1) = made[-2:]
        print("%s: figures end at a metered %g s, and carry on at a slope of %.2f%s" % (
            name, m1, log(c1 / c0) / log(m1 / m0), ", from a step" if uncorrected_to is STEP else ""))
        for metered, corrected in made:
            print("    {%7.3ff, %6.1ff}," % (metered, corrected))
        if not same(typed.get(name), made):
            wrong.append(name)
    # After every table, so that a new film's points are printed to type in.
    if wrong:
        sys.exit("lib/films/films.cpp does not have these points for: %s" % ", ".join(wrong))
