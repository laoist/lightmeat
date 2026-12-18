# SPDX-License-Identifier: GPL-3.0-or-later

"""Checks the films' tables in lib/films/films.cpp against their makers' figures,
and the guide's list of the built-in films against lib/films/films.cpp.

Run: python3 tools/films.py       both checks
     python3 tools/films.py test  the self-test of the second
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
one it cannot stand behind, with the doubt mark, "R?".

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

The guide's list (docs/using.md, "What each film's maker gives") has every
built-in film once, in the films' order: whether its maker gives a formula, a
table or no figures, the metered time its figures reach, the time the meter
gives there, and which of the doubt mark, "R?", and the shortfall mark, "+?",
it shows past that. This makes each row from lib/films/films.cpp and
fails unless the guide has those rows and no others, so a film that is added,
or held another way, cannot be left out of the guide or under the wrong kind.
"""
import re
import sys
from itertools import takewhile
from math import log, log2
from pathlib import Path

TABLE = Path(__file__).parent.parent / "lib/films/films.cpp"
GUIDE = Path(__file__).parent.parent / "docs/using.md"

# The line that heads the guide's list of the built-in films.
HEADING = "| Built-in film | Its maker gives | Its figures reach a metered time of | The time the meter gives there | Past that it shows |"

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


def held(source):
    """Each built-in film in lib/films/films.cpp, in its order: its name, which of
    formula, table and noFigures it is given, and what is in that one's brackets."""
    films = re.search(r"constexpr Film kBuiltInFilms\[\] = \{(.*?)\n\};", source, re.S).group(1)
    found = re.findall(r'\{"([^"]+)", +[\d.]+f, (\w+)\(([^)]*)\)', films)
    if len(found) != films.count('{"'):
        sys.exit("tools/films.py cannot read every film's row in lib/films/films.cpp: it read %d of %d"
                 % (len(found), films.count('{"')))
    return found


def typed_tables(source):
    """The table each film has in lib/films/films.cpp, by the film's name."""
    number = r" *([\d.]+)f"
    arrays = {
        name: [(float(m), float(c)) for m, c in re.findall(r"\{%s,%s\}" % (number, number), rows)]
        for name, rows in re.findall(r"constexpr ReciprocityPoint (\w+)\[\] = \{(.*?)\n\};", source, re.S)
    }
    return {film: arrays.get(array) for film, kind, array in held(source) if kind == "table"}


def same(typed, made):
    """Whether a typed table is the one made from the maker's rows, to its rounding."""
    return typed is not None and len(typed) == len(made) and all(
        abs(log2(a / b)) < ROUNDING for one, other in zip(typed, made) for a, b in zip(one, other))


def spoken(seconds):
    """A time in the guide's words, to the nearest second."""
    # shortcut: seconds and minutes only, so no time under a second; give it more words when a film needs them.
    assert round(seconds) >= 1, seconds
    parts = zip(divmod(round(seconds), 60), ("minute", "second"))
    return " ".join("%d %s%s" % (count, unit, "" if count == 1 else "s") for count, unit in parts if count)


def guide_rows(source):
    """The guide's row for each built-in film in lib/films/films.cpp, in the films' order."""
    tables = typed_tables(source)
    rows = []
    # What each way of holding a film means for the two marks is lib/exposure's and lib/meter/screen's,
    # said here once more in words: test/test_films holds every film's end, and whether a time past it
    # is lengthened, to its maker's sheet through the meter's sums.
    for name, kind, inside in held(source):
        if kind == "formula":      # no end to it, so never in doubt
            cells = ["a formula", "no end", "", ""]
        elif kind == "table":      # in doubt past its last point, and lengthened there
            cells = ["a table"] + [spoken(seconds) for seconds in tables[name][-1]] + ['"R?"']
        elif kind == "noFigures":  # never lengthened, so the meter gives the metered time
            cells = ["no figures"] + [spoken(float(inside.rstrip("f")))] * 2 + ['"+?"']
        else:
            sys.exit("tools/films.py does not know what the guide says of %s(...), which %s has" % (kind, name))
        rows.append(" ".join(("| %s |" % " | ".join([name] + cells)).split()))
    return rows


def guide_faults(source, guide):
    """What is wrong with the guide's list of the built-in films, or None if it has guide_rows()."""
    lines = guide.splitlines()
    if lines.count(HEADING) != 1:
        return "docs/using.md has no list of the built-in films, or more than one, headed:\n%s" % HEADING
    # The rows are under the heading and the rule below it, as far as the table goes.
    listed = [" ".join(line.split())
              for line in takewhile(lambda line: line.startswith("|"), lines[lines.index(HEADING) + 2:])]
    rows = guide_rows(source)
    if listed == rows:
        return None
    faults = (["lacks: " + row for row in rows if row not in listed] +
              ["should not have: " + row for row in listed if row not in rows])
    return ("docs/using.md's list of the built-in films is not what lib/films/films.cpp makes of them. It\n%s"
            % "\n".join(faults or ["has a film twice, or out of the films' order"]))


def test():
    """The guide's list, on three made-up films: one of each kind, with each row worked by hand."""
    source = """
constexpr ReciprocityPoint kStep[] = {
    { 84.853f,  120.0f},
    {707.107f, 1000.0f},
};
constexpr Film kBuiltInFilms[] = {
    {"Formula 1",  100.0f, formula(1.0f, 1.26f)},  // its maker
    {"None 2",     100.0f, noFigures(10.0f)    },
    {"Table 3",    100.0f, table(kStep)        },
};
"""
    # 707.107 s is 11 minutes and 47.1 s, and 1000 s is 16 minutes and 40 s.
    rows = ['| Formula 1 | a formula | no end | | |',
            '| None 2 | no figures | 10 seconds | 10 seconds | "+?" |',
            '| Table 3 | a table | 11 minutes 47 seconds | 16 minutes 40 seconds | "R?" |']

    def guide(rows):
        return "\n".join(["Words before.", "", HEADING, "|---|---|---|---|---|"] + rows + ["", "| Another | table |"])

    assert guide_faults(source, guide(rows)) is None, guide_faults(source, guide(rows))
    refused = [
        (rows[:1] + rows[2:],                                             "lacks: | None 2 | no figures"),
        (rows + ["| Added 4 | a formula | no end | | |"],                 "should not have: | Added 4"),
        ([rows[0], rows[1].replace("no figures", "a table"), rows[2]],    "lacks: | None 2 | no figures"),
        ([rows[0].replace("no end", "50 seconds"), rows[1], rows[2]],     "should not have: | Formula 1"),
        (rows[:2] + [rows[2].replace("47 seconds", "48 seconds")],        "lacks: | Table 3 | a table | 11 minutes 47"),
        ([rows[0], rows[1].replace('"+?"', '"R?"'), rows[2]],             'lacks: | None 2 | no figures | 10 seconds | 10 seconds | "+?"'),
        (rows[:2] + [rows[2].replace('"R?"', '"+?"')],                    'lacks: | Table 3 | a table | 11 minutes 47 seconds | 16 minutes 40 seconds | "R?"'),
        (rows[:2] + [rows[2].replace("16 minutes 40", "16 minutes 41")],  "lacks: | Table 3"),
        (rows + rows[:1],                                                 "twice, or out of the films' order"),
        ([rows[1], rows[0], rows[2]],                                     "twice, or out of the films' order"),
    ]
    for listed, why in refused:
        assert why in (guide_faults(source, guide(listed)) or ""), (why, guide_faults(source, guide(listed)))
    # No list, and a second list that could say otherwise, are faults too.
    for text in ("Words, and no list.", guide(rows) + "\n\n" + guide(rows[:1])):
        assert "has no list" in guide_faults(source, text), text
    # A film held in a way this has no words for, and a row this cannot read, stop it.
    for odd, why in (("noFigures(10.0f)", "graph(10.0f)    "), ('{"None 2",     100.0f,', '{"None 2",     100,')):
        try:
            guide_rows(source.replace(odd, why))
        except SystemExit as stopped:
            assert "graph" in str(stopped) or "read 2 of 3" in str(stopped), stopped
        else:
            assert False, "%s was read" % why
    # A minute and a second are one of each, and a time is to the nearest second.
    assert [spoken(s) for s in (1, 59.6, 61, 120)] == ["1 second", "1 minute", "1 minute 1 second", "2 minutes"]
    print("films: the self-test passed")


if __name__ == "__main__":
    if sys.argv[1:] == ["test"]:
        sys.exit(test())
    if sys.argv[1:]:  # refused, so that a misspelling is not taken for the plain check
        sys.exit("films: %s is not test" % " ".join(sys.argv[1:]))
    source = TABLE.read_text()
    typed = typed_tables(source)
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
    sys.exit(guide_faults(source, GUIDE.read_text()))
