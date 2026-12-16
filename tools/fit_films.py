"""Fits a threshold and exponent to each maker's published reciprocity figures.

Run: python3 tools/fit_films.py
The makers' figures and their sources are in docs/research/film-reciprocity.md.
The results are typed into lib/films/films.cpp, and the script fails if a film
there has other numbers than it prints. Films whose maker publishes the
exponent itself (Ilford, Kentmere, Harman) are not here, and nor are the films
built in uncorrected.

Model (docs/adr/0001): above the threshold,
    corrected = threshold * (metered / threshold) ** exponent
which is a straight line on log-log axes. Its slope is the exponent, and the
threshold is where it meets "no correction".

What is minimised: the worst error, in stops, against the maker's rows that
carry a correction. The line is the one whose furthest row is as near as it
can be, so no row is favoured over another. A row the maker gives as a range
("1 - 2 sec") is in error only by how far the line falls outside the range.

How: the best such line is always parallel to a line through two of the rows
(with three rows, the outer two). So every pair is tried: the line takes the
pair's slope, and is put midway between the row furthest above it and the row
furthest below it. The pair with the smallest worst error wins.

The times a maker says need no correction are not fitted, so a fit may start
correcting sooner than the maker does. The last column says by how much, at
the longest time the maker says needs none.
"""
import re
from math import exp, floor, log, log2, log10
from pathlib import Path


def plus(metered, stops):
    """A row the maker gives in stops, as a time: each stop doubles the time."""
    return (metered, metered * 2 ** stops)


# The name on the screen: (the longest time the maker says needs no correction,
# [(metered s, maker's corrected s), ...]), using the maker's time where given
# and its stops otherwise. A corrected time of (low, high) is a range.
TRI_X = (1 / 10, [(1, 2), (10, 50), (100, 1200)])
FOMAPAN_400 = (1 / 2, [(1, 1.5), (10, 60), (100, 800)])
RETRO_80S = (1 / 2, [(1, (1, 2)), (2, (3, 4)), (4, 8), (8, 24), (15, 60), (30, 180)])
FILMS = {
    # Fuji: a step of +1/2 stop from 120 s to 1000 s, so it is fitted to run
    # from +1/4 stop to +3/4 stop across that range. "Less than 120 seconds"
    # needs no correction.
    "Acros II": (120, [plus(120, 1 / 4), plus(1000, 3 / 4)]),
    "CHS 100 II": (1, [(2, 3), (4, 8), (8, 20), (15, 45)]),
    "Fomapan 100": (1 / 2, [(1, 2), (10, 80), (100, 1600)]),
    "Fomapan 200": (1 / 2, [(1, 3), (10, 90), (100, 1800)]),
    "Fomapan 400": FOMAPAN_400,
    # Bergger: in stops, and "shorter than one second" needs no correction.
    "Pancro 400": (1, [plus(1, 1 / 2), plus(10, 1), plus(60, 2)]),
    # Fuji: one row, +1/3 stop at 4 minutes, and no correction to 128 s. Those
    # are the two points, so the threshold is the 128 s.
    "Provia 100F": (128, [(128, 128), plus(240, 1 / 3)]),
    "Retro 80S": RETRO_80S,
    "Retropan320": FOMAPAN_400,  # Foma prints Fomapan 400's table for it
    "RPX 25": (1, [(2, 3), (10, 20), (20, 50), (50, 180)]),
    "RPX 100": (1, [(2, 3), (5, 8), (10, 25), (20, 75), (30, 150)]),
    "RPX 400": (1 / 2, [(1, 2), (5, 10), (10, 30), (15, 55), (20, 80)]),
    "Superpan200": RETRO_80S,  # Rollei prints Retro 80S's table for it
    "T-Max 100": (1 / 10, [plus(1, 1 / 3), (10, 15), (100, 200)]),
    "T-Max 400": (1, [plus(10, 1 / 3), (100, 300)]),
    "Tri-X 320": TRI_X,  # Kodak prints one table for both
    "Tri-X 400": TRI_X,
    # Fuji: in stops, with a colour filter fitted (see the research file).
    "Velvia 50": (1, [plus(4, 1 / 3), plus(8, 1 / 2), plus(16, 2 / 3), plus(32, 1)]),
    "Velvia 100": (60, [plus(120, 1 / 3), plus(240, 1 / 2), plus(480, 2 / 3)]),
}


def span(corrected):
    """A maker's corrected time as (low, high); one time is a range of no width."""
    return corrected if isinstance(corrected, tuple) else (corrected, corrected)


def fit(rows):
    points = [(log(metered), log(span(c)[0]), log(span(c)[1])) for metered, c in rows]
    best = None
    for end in (1, 2):  # slopes through two low ends, then through two high ends
        for i, a in enumerate(points):
            for b in points[i + 1:]:
                slope = (b[end] - a[end]) / (b[0] - a[0])
                # Where a line of this slope would have to cross, to touch each row.
                above = max(low - slope * x for x, low, _ in points)
                below = min(high - slope * x for x, _, high in points)
                worst = max(0.0, (above - below) / 2)
                if best is None or worst < best[0] - 1e-12:
                    best = (worst, slope, (above + below) / 2)
    _, exponent, intercept = best
    return exp(intercept / (1 - exponent)), exponent


def as_typed(threshold):
    """Three figures, and no finer than a thousandth of a second."""
    return round(threshold, min(3, 2 - floor(log10(threshold))))


def corrected(metered, threshold, exponent):
    return metered if metered <= threshold else threshold * (metered / threshold) ** exponent


def error(time, maker):
    """How far a time is from the maker's, in stops; nothing inside a range."""
    low, high = span(maker)
    return log2(time / low) if time < low else log2(time / high) if time > high else 0.0


if __name__ == "__main__":
    table = (Path(__file__).parent.parent / "lib/films/films.cpp").read_text()
    untyped = []
    print(f"{'film':12} {'threshold s':>11} {'exponent':>9} {'worst error, stops':>19} {'at the last uncorrected time':>29}")
    for name, (last_uncorrected, rows) in FILMS.items():
        threshold, exponent = fit(rows)
        threshold, exponent = as_typed(threshold), round(exponent, 3)
        worst = max(abs(error(corrected(m, threshold, exponent), maker)) for m, maker in rows)
        too_soon = log2(corrected(last_uncorrected, threshold, exponent) / last_uncorrected)
        assert exponent > 1 and threshold > 0, name
        assert worst < 0.41, name  # Fomapan 400 is the loosest fit
        print(f"{name:12} {threshold:11g} {exponent:9.3f} {worst:19.2f} {too_soon:+29.2f}")

        typed = re.search(r'\{"%s", +[\d.]+f, \{ *([\d.]+)f, +([\d.]+)f\}\}' % re.escape(name), table)
        if not typed or (float(typed[1]), float(typed[2])) != (threshold, exponent):
            untyped.append(name)
    # After the whole table, so that a new film's numbers are printed to type in.
    assert not untyped, f"lib/films/films.cpp does not have these numbers for: {', '.join(untyped)}"
