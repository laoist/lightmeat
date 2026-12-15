"""Fits a threshold and exponent to each maker's published reciprocity figures.

Run: python3 tools/fit_films.py
The makers' figures and their sources are in docs/research/film-reciprocity.md.
The results are typed into lib/films/films.cpp. Ilford films are not here:
Ilford publishes the exponent itself.

Model (docs/adr/0001): above the threshold,
    corrected = threshold * (metered / threshold) ** exponent
which is a straight line on log-log axes. The line is the one with the
smallest worst-case error against the maker's points, and the threshold is
where that line meets "no correction".
"""
from math import exp, log, log2

# (metered s, maker's adjusted s), using the maker's time where given and its
# stops otherwise. Acros II is a step of +1/2 stop from 120 s to 1000 s, so it
# is fitted to run from +1/4 stop to +3/4 stop across that range.
POINTS = {
    "Tri-X 400": [(1, 2), (10, 50), (100, 1200)],
    "T-Max 100": [(1, 2 ** (1 / 3)), (10, 15), (100, 200)],
    "T-Max 400": [(10, 10 * 2 ** (1 / 3)), (100, 300)],
    "Fomapan 100": [(1, 2), (10, 80), (100, 1600)],
    "Fomapan 200": [(1, 3), (10, 90), (100, 1800)],
    "Fomapan 400": [(1, 1.5), (10, 60), (100, 800)],
    "Acros II": [(120, 120 * 2 ** 0.25), (1000, 1000 * 2 ** 0.75)],
}


def fit(points):
    xs = [log(metered) for metered, _ in points]
    ys = [log(adjusted) for _, adjusted in points]
    exponent = (ys[-1] - ys[0]) / (xs[-1] - xs[0])
    intercept = ys[0] - exponent * xs[0]
    if len(points) == 3:
        # Smallest worst-case error for three points: parallel to the line
        # through the outer two, moved halfway towards the middle one.
        intercept += (ys[1] - (intercept + exponent * xs[1])) / 2
    threshold = exp(intercept / (1 - exponent))
    return threshold, exponent


def corrected(metered, threshold, exponent):
    return metered if metered <= threshold else threshold * (metered / threshold) ** exponent


if __name__ == "__main__":
    print(f"{'film':12} {'threshold s':>11} {'exponent':>9} {'worst error, stops':>19}")
    for name, points in POINTS.items():
        threshold, exponent = fit(points)
        worst = max(abs(log2(corrected(m, threshold, exponent) / a)) for m, a in points)
        assert exponent > 1 and threshold > 0, name
        assert worst < 0.41, name  # Fomapan 400 is the loosest fit
        print(f"{name:12} {threshold:11.3f} {exponent:9.3f} {worst:19.2f}")
