# SPDX-License-Identifier: GPL-3.0-or-later

"""Draws the pictures in docs/screens/: the meter's screen with its pieces
labelled, for the guide in docs/using.md.

  python3 tools/draw_screens.py           writes the pictures
  python3 tools/draw_screens.py --check   writes nothing, and fails if a picture in
                                          docs/screens/ is not the one it would write

Run it from anywhere, after tools/check.sh has run once: it needs a C++ compiler
(c++, or the one named in CXX) and the screen library as the tests fetch and
build it, in .pio/. It needs nothing else.

The dots are the meter's own. tools/draw_screens.cpp is built against lib/ and
runs the real meter: each picture below says what is done to it (switched on,
turned, clicked, a reading taken), and the screen it then shows is drawn by
lib/display. Only the labels are drawn here.

What is done to the meter is written as tools/draw_screens.cpp lists it. A row
of the settings, a film or a custom film is gone to by its name ("to Fastest",
"load HP5+"), as the tests go to one (test/driver.h), and not by counting the
clicks to it: a row can then be added or moved without these steps changing.

A label names the piece of the screen it points at, as lib/meter/screen names
its pieces. Where the piece is comes from the drawing code: the piece is drawn
alone and the box of dots it lights is taken. A label fails the run if its
piece says nothing on that screen, or if no dot is lit in its box.

Each picture's alt text is made from its labels, so it says all they say, and
the run fails if docs/using.md does not show the picture with that alt text.
"""
import glob
import html
import os
import pathlib
import subprocess
import sys
import tempfile
import textwrap

from brand import KEPT_BACK, ROOT, SANS, palette, ratio
from licences import notice

GUIDE = ROOT / "docs/using.md"
FOLDER = ROOT / "docs/screens"
# The commit the pictures show. A real one would change them with every commit.
COMMIT = "1234abc"

COLOURS = palette()
BG = COLOURS["bone"]
INK = COLOURS["case"]    # a label's name, and the bracket round its piece
SOFT = COLOURS["soft"]   # a label's note, and the line to it
GLASS = COLOURS["glass"]
LIT = COLOURS["lit"]
for words, ground in ((INK, BG), (SOFT, BG), (LIT, GLASS)):
    assert ratio(words, ground) >= 4.5, "%s on %s is too faint to read" % (words, ground)

# Every picture starts with a new meter being switched on. This leaves it alone
# until its switch-on picture has given way to the main screen.
MAIN_SCREEN = ["main"]

# The settings, with the knob on the custom films' row. And then the list of
# custom films, which opens on Custom 1, with the knob turned on to Custom 2.
CUSTOM_FILMS_ROW = MAIN_SCREEN + ["settings", "to Custom films"]
CUSTOM_FILM_LIST = CUSTOM_FILMS_ROW + ["click", "to Custom 2"]

# A camera whose shutter stops at 1/500, in light that asks for 1/8000: Tri-X
# 400 at f/5.6 in EV 16, a stop over sunny 16. Its fastest speed's row of the
# settings is open here, and turned on from 1/8000.
FASTEST_SPEED_OPEN = MAIN_SCREEN + [
    "load Tri-X 400",
    "turn -3",                          # f/8 to f/5.6
    "sensor 1724", "read",              # EV 16
    "settings", "to Fastest", "click",  # its row, open
    "turn 4",                           # 1/4000, 1/2000, 1/1000, 1/500
]

# The sensor's page of the diagnostics screen, in daylight: the screen, which a
# click on its row opens and which takes its own readings, and a second click,
# which turns to that page and reads the light afresh for it.
SENSOR_PAGE = MAIN_SCREEN + ["sensor 530", "settings", "to Diagnostics", "click", "click"]

# The battery's page, which is the next: a third click. The battery's voltage
# is given in millivolts first, and the meter then left for a little over the
# second in which it next reads it.
def battery_page(millivolts):
    return MAIN_SCREEN + ["battery %d" % millivolts] + SENSOR_PAGE[1:] + ["click", "wait 1200"]


# The main screen of a meter whose battery is low, after a reading in bright
# sun: the battery's voltage first, in millivolts, and the meter left for a
# little over the second in which it next reads it. The reading is taken
# after that, and the screen it ends in shows the rated ISO for its first
# three seconds.
LOW_BATTERY = MAIN_SCREEN + ["battery 3420", "wait 1200", "sensor 862", "read"]


# The main screen of a meter whose memory stores nothing, after a turn and a
# reading in bright sun. The store is tried 3 seconds after the reading's
# press, and the screen shows the camera and film for three seconds after that.
STORE_FAILED = MAIN_SCREEN + ["memory fails", "sensor 862", "turn 1", "read", "wait 3500"]


# The light is given in lux at the sensor, behind the meter's 30 degree tube,
# where a scene's 2^EV is its lux x 38.01 (lib/exposure): 1724 lux is EV 16.0,
# 530 is EV 14.3, 112.5 is EV 12.1, 7.8 is EV 8.2, 0.5388 is EV 4.4, 0.2104 is
# EV 3.0 and 0.1 is EV 1.9. Under 0.063 lux, which is EV 1.3, the meter says
# "too dark". Over 100 000 lux, which is EV 21.9, it says "too bright": 1e9
# lux is far over, and more than the sensor counts at any sensitivity. "sensor
# unsteady" is a light that never steadies.
#
# Each picture: its file's name, what it is in a sentence, how many times
# larger than life its dots are drawn, and its scenes, one for each screen in
# it. Each scene: what is done to the meter to reach the screen, and the
# screen's labels. Each label: the piece it points at, its name and its note.
PICTURES = [
    ("main", "The main screen after a reading, with the knob on the set value.", 3, [
        (MAIN_SCREEN + [
            "load Tri-X 400",
            "turn 6",              # f/8 to f/16
            "click", "turn 3",     # on to compensation: +1.0
            "sensor 7.8", "read",  # a dim room; the knob goes back to the set value
        ], [
            ("topLeft", "Camera and film", "Camera 1, with Tri-X 400 loaded in it."),
            ("middleLeft", "Set value", "The aperture you chose. It is highlighted, so turning the knob changes it."),
            ("large", "Result", "The time the meter gives for that aperture."),
            ("topRight", "Rated ISO", "The ISO this roll is being shot at."),
            ("middleRight", "Compensation", "One stop more exposure, as for a filter."),
            ("leftover", "Leftover", "A third of a stop is still owed at 1/2."),
            ("resultMark", "Reciprocity mark", "Reciprocity correction has lengthened the time."),
        ]),
    ]),
    ("low-battery", "The main screen while the battery is low: with the rated ISO at its top right, and with a small battery in the ISO's place.", 2, [
        (LOW_BATTERY, [
            ("topRight", "Rated ISO", "In its place for three seconds in every four, and whenever the knob is on it."),
        ]),
        (LOW_BATTERY + ["battery mark"], [  # left until the battery mark's turn comes
            ("batteryMark", "Low battery", "A battery with one bar left, in the rated ISO's place for a second. Charge the meter."),
        ]),
    ]),
    ("store-failed", "The main screen of a meter whose last store failed: with the camera and film at its top left, and with \"Store failed\" in their place.", 2, [
        (STORE_FAILED, [
            ("topLeft", "Camera and film", "In their place for three seconds in every four, and whenever the knob is on the camera."),
        ]),
        (STORE_FAILED + ["store failed"], [  # left until its turn comes
            ("storeFailed", "Store failed", "In their place for a second. The meter could not keep its settings, and may lose them when it sleeps."),
        ]),
    ]),
    ("locked", "The main screen of a locked camera after a reading: a pinhole camera at f/300.", 3, [
        (MAIN_SCREEN + [
            "click", "click", "turn 1",                     # on to the camera: camera 2
            "load HP5+",
            "click", "click", "turn 31",                    # on to the set value: f/8 to f/287, the nearest on the scale
            "settings", "to Aperture", "click", "turn 13",  # its aperture, made exact: f/300
            "settings", "to Lock", "click", "settings",     # close the row, and lock the camera
            "turn 9",                                       # the knob is on compensation now: +3.0
            "sensor 112.5", "read",                         # the knob stays on compensation
        ], [
            ("middleLeft", "Set value", "The pinhole's exact aperture. The knob never rests on it while the camera is locked."),
            ("large", "Result", "A time over a second is exact, and has no leftover."),
            ("middleRight", "Compensation", "Highlighted: on a locked camera the knob rests here."),
            ("resultMark", "Reciprocity mark", "Reciprocity correction has lengthened the time."),
        ]),
    ]),
    ("fastest", "A camera whose fastest speed is 1/500, in light that asks for 1/8000: its row of the settings, and the result.", 2, [
        (FASTEST_SPEED_OPEN, [
            ("row2Value", "Fastest speed, open", "As fast as this camera's shutter goes. Turning the knob changes it."),
        ]),
        (FASTEST_SPEED_OPEN + ["settings", "settings"], [  # the row is closed, and the main screen is back
            ("large", "Result", "The camera's fastest speed. The light asks for 1/8000."),
            ("leftover", "Leftover", "At 1/500 the film gets four stops too much."),
        ]),
    ]),
    ("messages", "The seven things the main screen can say in place of a result.", 2, [
        (MAIN_SCREEN,
         [("large", "No reading yet", "Press the reading button.")]),
        (MAIN_SCREEN + ["hold read"],
         [("large", "A reading is being taken", "Wait. In the dark it takes up to 2 seconds.")]),
        (MAIN_SCREEN + ["sensor none", "read"],  # it says so until the next reading
         [("large", "No sensor was found", "Check the sensor's wiring.")]),
        (MAIN_SCREEN + ["sensor 0.01", "read"],
         [("large", "Too dark to read", "The scene is darker than the sensor can read.")]),
        (MAIN_SCREEN + ["sensor 1e9", "read"],
         [("large", "Too bright to read", "More light than the meter can read.")]),
        (MAIN_SCREEN + ["sensor unsteady", "read"],
         [("large", "The light kept changing", "Hold the meter still and press again.")]),
        # f/512 by night: 19 hours as metered, which Acros II's half a stop makes
        # 27. f/256 does not get there: behind the 30 degree tube the darkest scene
        # the meter reads is about EV 1.3, which at f/256 is 7.6 hours as metered and
        # 10.7 with the half stop.
        (MAIN_SCREEN + ["turn 36", "sensor 0.1", "read"],
         [("large", "Over 24 hours", "The time is longer than the meter gives.")]),
    ]),
    ("doubt", "The doubt mark and the shortfall mark, each in the reciprocity mark's place, on two films.", 2, [
        # Fomapan 100 at f/64 meters 200 s here. Foma's figures end at 100 s.
        (MAIN_SCREEN + ["load Fomapan 100", "turn 18", "sensor 0.5388", "read"], [
            ("large", "Result", "Lengthened as the film's last figures go, which is a guess."),
            ("resultMark", "Doubt mark", "The film's figures end before this time."),
        ]),
        # Portra 400 at f/16 meters 8 s here. Kodak gives no figures past 1 s.
        (MAIN_SCREEN + ["load Portra 400", "turn 6", "sensor 0.2104", "read"], [
            ("large", "Result", "Not lengthened, and too short by an amount nobody publishes."),
            ("resultMark", "Shortfall mark", "The film's maker gives no figures for a time this long."),
        ]),
    ]),
    ("set-time", "The main screen with a time of four minutes set, after a reading.", 3, [
        # Acros II at 4 minutes through a ten-stop filter, under an overcast sky.
        (MAIN_SCREEN + [
            "settings", "to Set", "click", "settings",  # which value is set: the time
            "turn 15",                                  # 1/125 to 60s, then 2m and 4m
            "click", "turn 30",                         # on to compensation: +10.0
            "sensor 112.5", "read",                     # the knob goes back to the set value
        ], [
            ("middleLeft", "Set value", "The time you chose: four minutes. It is highlighted, so turning the knob changes it."),
            ("large", "Result", "The aperture the meter gives for that time."),
            ("middleRight", "Compensation", "Ten stops more exposure, for the filter."),
            ("resultMark", "Reciprocity mark", "Reciprocity correction has opened the aperture, as it lengthens a time."),
        ]),
    ]),
    ("settings", "The settings, as they open.", 3, [
        (MAIN_SCREEN + ["settings"], [
            ("topLeft", "The list's name", "Three rows show under it."),
            ("row1", "The row the knob is on", "Highlighted from edge to edge. A click opens it."),
            ("row3", "A row", "Its name at the left and its value at the right."),
        ]),
    ]),
    ("films", "The list of films, with the highlight turned to HP5+.", 3, [
        (MAIN_SCREEN + ["settings", "to Film", "click", "to HP5+"], [
            ("topLeft", "The list's name", "Three films show under it."),
            ("row2", "The film the knob is on", "A click loads it."),
            ("topRight", "Place in the list", "Which film the knob is on, counted from the first, and how many there are."),
            ("row3Value", "Box speed", "Each film is listed with its box speed."),
        ]),
    ]),
    ("custom-film", "The way to a custom film's numbers: the settings, the list of custom films, and one film's numbers.", 2, [
        (CUSTOM_FILMS_ROW, [
            ("row2", "The custom films' row", "A click opens the list of the four custom films."),
        ]),
        (CUSTOM_FILM_LIST, [
            ("row2", "The film the knob is on", "A click opens its three numbers. Nothing is loaded."),
            ("row3Value", "Box speed", "Each custom film is listed with its box speed."),
        ]),
        (CUSTOM_FILM_LIST + [
            "click", "click",  # its numbers, and the knob on from the box speed to the threshold
        ], [
            ("topLeft", "The custom film", "Its three numbers show under its name."),
            ("row3", "Exponent", "How much they are lengthened. 1.00 is not at all."),
            ("row1Value", "Box speed", "The ISO its maker gives the film."),
            ("row2Value", "Threshold", "Times longer than this are lengthened. It is highlighted, so turning the knob changes it."),
        ]),
    ]),
    ("calibration", "Calibration's row of the settings: on a meter with no calibration stored, locked on a meter that has one, and open, after a reading.", 2, [
        (MAIN_SCREEN + ["settings", "to Calibrate"], [
            ("row1", "Nothing to lock", "Cal lock has no value until a calibration is set."),
            ("row2", "No calibration stored", "The meter says so, and adds nothing to an EV."),
        ]),
        (MAIN_SCREEN + [
            "settings", "to Calibrate", "click",  # calibration, open
            "turn 3", "click",                    # set to three tenths of a stop, and closed
            "settings",                           # the settings are left, so the calibration is locked
            "settings", "to Calibrate",
        ], [
            ("row1", "Cal lock, on", "Calibrate will not open. A click here turns this off."),
            ("row2", "The calibration", "Three tenths of a stop are added to every EV."),
        ]),
        (MAIN_SCREEN + [
            "sensor 530", "read",                 # daylight
            "settings", "to Calibrate", "click",  # calibration, open
            "turn 3",                             # three tenths of a stop
        ], [
            ("row1", "Cal lock, off", "It goes back on when you leave the settings."),
            ("row3", "Firmware", "The firmware's version, or the commit it was built from."),
            ("topRight", "EV of the held reading", "It follows as the knob is turned."),
            ("row2Value", "Calibration, open", "Only the value is highlighted. Turning the knob changes it."),
        ]),
    ]),
    ("diagnostics", "The diagnostics screen, in daylight, with the reading button pressed.", 3, [
        (MAIN_SCREEN + [
            "sensor 530",                            # daylight
            "settings", "to Diagnostics", "click",   # the screen, which takes its own readings
            "turn 3",                                # counted, and nothing else
            "hold read",                             # shown, and nothing else
        ], [
            ("topLeft", "The light on the sensor", "In lux, read again about once a second."),
            ("row1", "The two buttons", "A star is a closed control and a dash an open one. The reading button is pressed."),
            ("row2", "The knob", "Its push and its two turning contacts, A and B, all open."),
            ("row3", "What woke the meter", "Here the power switch: it was switched on."),
            ("topRight", "The EV it makes", "With the calibration, and before any film or camera."),
            ("row2Value", "Clicks turned", "Three on, since the screen opened. Back takes away."),
        ]),
    ]),
    ("diagnostics-sensor", "The sensor's page of the diagnostics screen: read by the meter's own rule in daylight, and held at one sensitivity in a dim room.", 2, [
        (SENSOR_PAGE, [
            ("topLeft", "The light on the sensor", "As on the first page, with its EV at the right."),
            ("row1", "Counts", "The number the sensor gave for that light."),
            ("row2", "White channel", "The counts of the sensor's second channel."),
            ("row3", "How the sensor is read", "By the meter's own rule, as for every reading."),
            ("row3Value", "Gain and integration time", "What the counts were taken at. It is highlighted, so turning the knob changes it."),
        ]),
        (SENSOR_PAGE + [
            "sensor 0.5388",  # a dim room
            "turn -1",        # one click back from the rule: held at the most sensitive
            "wait 1200",      # long enough for its counts, which take a little over a second
        ], [
            ("row3", "Held at one sensitivity", "One click back from the rule: the sensor stays at gain 2 and 800 ms."),
            ("row1Value", "Counts", "Its counts there, whatever the light, for checking a built meter."),
            ("topRight", "The EV they make", "Still shown, from those counts."),
        ]),
    ]),
    ("diagnostics-battery", "The battery's page of the diagnostics screen: a battery with most of its charge, one that is low, and a meter built without the parts that read it.", 2, [
        (battery_page(3870), [
            ("topLeft", "The light on the sensor", "As on the other pages, with its EV at the right."),
            ("row1", "The battery", "A battery that is not low."),
            ("row1Value", "Its voltage", "As the meter last read it, which it does about once a second."),
            ("row2", "The calibration", "As its row of the settings says it. This meter has none."),
        ]),
        (battery_page(3420), [
            ("row1", "A low battery", "It read under 3.50 V. It stays low until it reads 3.60 V, or the meter sleeps."),
        ]),
        (battery_page(20), [
            ("row1", "No battery to read", "Under 2.00 V is no battery: the three parts that read it are not fitted. The meter then never says low."),
        ]),
    ]),
    ("diagnostics-store", "The diagnostics screen of a meter whose last store failed.", 3, [
        (MAIN_SCREEN + [
            "sensor 530",                           # daylight
            "memory fails",                         # the board's memory stores nothing from here on
            "settings", "to Diagnostics", "click",  # the screen; the click is the last touch
            "wait 3500",                            # the store 3 seconds after it, which fails
        ], [
            ("row3", "The last store failed", "In place of what woke the meter. The meter tries again by itself, and the line goes when a store works."),
        ]),
    ]),
    ("switch-on", "The switch-on picture, which shows for a second when the meter is switched on.", 3, [
        ([], [
            ("mark", "The mark", "The project's own picture: a cut of meat."),
            ("large", "The meter's name", "Large, where a result goes."),
            ("topRight", "Firmware", "The firmware's version, or the commit it was built from."),
        ]),
    ]),
]

MARGIN = 16
BEZEL = 8                # the dark glass round the dots
GUTTER = 212             # room for labels at one side of the screen
# shortcut: a label is fitted to its gutter by counting characters, since there
# is no font here to measure with. Look at the pictures after changing one.
NOTE_WIDTH = 30          # characters to a line of a label's note
NAME_WIDTH = 26          # and the most in its name
LINE = 15                # from one line of a note to the next


def build(folder):
    """Builds tools/draw_screens.cpp against lib/ and the screen library."""
    u8g2 = ROOT / ".pio/libdeps/native/U8g2/src"
    archives = sorted(glob.glob(str(ROOT / ".pio/build/native/lib*/libU8g2.a")), key=os.path.getmtime)
    if not u8g2.is_dir() or not archives:
        sys.exit("draw_screens: the screen library is not in .pio/: run tools/check.sh once, which "
                 "fetches and builds it")
    program = pathlib.Path(folder) / "draw_screens"
    # test/ has the driver and the fake parts, which the tests share with this.
    includes = ["-I%s" % each for each in sorted(glob.glob(str(ROOT / "lib/*/"))) + [str(ROOT / "test")]]
    # The library's headers are not ours to fix, so they are not held to our warnings.
    subprocess.run([os.environ.get("CXX", "c++"), "-std=gnu++17", "-Wall", "-Wextra", "-Werror",
                    '-DLIGHTMEAT_COMMIT="%s"' % COMMIT, *includes, "-isystem", str(u8g2),
                    str(ROOT / "tools/draw_screens.cpp"), *sorted(glob.glob(str(ROOT / "lib/*/*.cpp"))),
                    archives[-1], "-o", str(program)], check=True)
    return program


def shots():
    """What the meter shows at the end of every scene of every picture, in
    order. Each is a screen's rows of dots, and its pieces as
    {name: (left, top, right, bottom, words)}."""
    steps = "".join("\n".join(["on"] + did + ["shot"]) + "\n" for _, _, _, scenes in PICTURES for did, _ in scenes)
    with tempfile.TemporaryDirectory() as folder:
        printed = subprocess.run([str(build(folder))], input=steps, capture_output=True, text=True)
    if printed.returncode:
        sys.exit(printed.stderr.strip())
    shown = []
    lines = iter(printed.stdout.splitlines())
    for line in lines:
        screen, _, height = line.split(" ")
        assert screen == "screen", line
        dots = [next(lines) for _ in range(int(height))]
        pieces = {}
        for line in lines:
            if line == "end":
                break
            _, name, left, top, right, bottom, *words = line.split(" ")
            pieces[name] = (int(left), int(top), int(right), int(bottom), " ".join(words))
        shown.append((dots, pieces))
    return shown


def place(picture, shot, label):
    """The box of dots a label's piece is in on a screen, and what the piece
    says there. A label that points at nothing fails."""
    dots, pieces = shot
    piece, name, _ = label
    if piece not in pieces:
        sys.exit('draw_screens: in "%s" the label "%s" points at %s, which says nothing on that screen'
                 % (picture, name, piece))
    left, top, right, bottom, words = pieces[piece]
    if not any("#" in row[left:right + 1] for row in dots[top:bottom + 1]):
        sys.exit('draw_screens: in "%s" the label "%s" points at %s, and no dot is lit there'
                 % (picture, name, piece))
    return (left, top, right, bottom), words


def alt_text(picture, shown):
    """A picture in words: what it is, and then each label with what its piece
    says on the screen."""
    name, what, _, scenes = picture
    said = [what]
    for (_, labels), shot in zip(scenes, shown):
        for label in labels:
            _, title, note = label
            _, words = place(name, shot, label)
            said.append("%s%s: %s" % (title, ', "%s"' % words if words else "", note))
    return " ".join(said)


def text(x, y, words, size, fill, anchor, weight=400):
    return ('<text x="%g" y="%g" font-family="%s" font-size="%g" font-weight="%d" fill="%s" '
            'text-anchor="%s">%s</text>' % (x, y, SANS, size, weight, fill, anchor, html.escape(words)))


def draw(picture, shown):
    """One picture as an SVG: each of its screens dot for dot, with its labels
    in the gutters at either side and a line from each to a bracket round its
    piece."""
    name, what, scale, scenes = picture
    dots_wide, dots_tall = len(shown[0][0][0]), len(shown[0][0])
    # Each screen's labels, with the box each points at. A label goes at the
    # side of the screen its piece is nearer to, and the labels at one side go
    # down it in the order of their pieces.
    sides = []
    for (_, labels), shot in zip(scenes, shown):
        at_left, at_right = [], []
        for label in labels:
            (left, top, right, bottom), _ = place(name, shot, label)
            (at_left if left + right < dots_wide else at_right).append((top, bottom, label))
        sides.append((sorted(at_left, key=lambda each: each[0] + each[1]),
                      sorted(at_right, key=lambda each: each[0] + each[1])))
    left_gutter = GUTTER if any(at_left for at_left, _ in sides) else 0
    right_gutter = GUTTER if any(at_right for _, at_right in sides) else 0
    glass_x = MARGIN + left_gutter
    glass_w, glass_h = dots_wide * scale + 2 * BEZEL, dots_tall * scale + 2 * BEZEL

    out = []
    y = MARGIN
    for (dots, _), (at_left, at_right) in zip(shown, sides):
        out.append('<rect x="%g" y="%g" width="%g" height="%g" rx="4" fill="%s"/>' % (glass_x, y, glass_w, glass_h, GLASS))
        # Each run of lit dots in a row is one box, a dot tall.
        runs = []
        for row, line in enumerate(dots):
            column = 0
            while column < dots_wide:
                end = column
                while end < dots_wide and line[end] == "#":
                    end += 1
                if end > column:
                    runs.append("M%d %dh%dv1h-%dz" % (column, row, end - column, end - column))
                column = end + 1
        out.append('<path transform="translate(%g %g) scale(%g)" fill="%s" shape-rendering="crispEdges" d="%s"/>'
                   % (glass_x + BEZEL, y + BEZEL, scale, LIT, "".join(runs)))

        lowest = y + glass_h
        # The bracket stands just off the glass, open towards the piece.
        for labels, bracket_x, towards, anchor in ((at_left, glass_x - 6, 1, "end"),
                                                   (at_right, glass_x + glass_w + 6, -1, "start")):
            free = y
            for top, bottom, (_, title, note) in labels:
                assert len(title) <= NAME_WIDTH, '"%s" is too long for a label\'s name' % title
                lines = textwrap.wrap(note, NOTE_WIDTH)
                top_y = y + BEZEL + top * scale
                bottom_y = y + BEZEL + (bottom + 1) * scale
                middle = (top_y + bottom_y) / 2
                text_x = bracket_x - towards * 22
                baseline = max(middle + 4, free + 12)
                free = baseline + 5 + LINE * len(lines) + 8
                lowest = max(lowest, free - 8)
                out.append('<path d="M%g %gh%gV%gh%g" fill="none" stroke="%s" stroke-width="1.5"/>'
                           % (bracket_x + towards * 4, top_y, -towards * 4, bottom_y, towards * 4, INK))
                out.append('<path d="M%g %gL%g %g" stroke="%s" stroke-width="1.5"/>'
                           % (bracket_x, middle, text_x + towards * 5, baseline - 4, SOFT))
                out.append(text(text_x, baseline, title, 13, INK, anchor, 600))
                for i, line in enumerate(lines):
                    out.append(text(text_x, baseline + LINE * (i + 1), line, 12, SOFT, anchor))
        y = lowest + MARGIN

    width = glass_x + glass_w + right_gutter + MARGIN
    # The picture's licence. A picture that labels the mark holds it, and says of it what the mark's own files do.
    said = notice("docs/screens/%s.svg" % name)
    if any(piece == "mark" for _, labels in scenes for piece, _, _ in labels):
        said += "\n\n" + KEPT_BACK
    head = ["<!-- %s -->" % said,
            '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 %g %g" width="%g" height="%g" role="img" '
            'aria-labelledby="%s-title %s-desc">' % (width, y, width, y, name, name),
            '<title id="%s-title">%s</title>' % (name, html.escape(what)),
            '<desc id="%s-desc">%s</desc>' % (name, html.escape(alt_text(picture, shown))),
            '<rect width="%g" height="%g" fill="%s"/>' % (width, y, BG)]
    return "\n".join(head + out + ["</svg>"]) + "\n"


if __name__ == "__main__":
    check = sys.argv[1:] == ["--check"]
    rest = shots()
    # The check on the labels is itself checked: the switch-on picture, which is
    # the last, has no leftover, so a label pointing at one has to fail.
    try:
        place("the check on the labels", rest[-1], ("leftover", "Leftover", ""))
    except SystemExit:
        pass
    else:
        sys.exit("draw_screens: a label that points at nothing was let through")
    faults = []
    guide = GUIDE.read_text()
    made = set()
    for picture in PICTURES:
        name, _, _, scenes = picture
        shown, rest = rest[:len(scenes)], rest[len(scenes):]
        file = FOLDER / (name + ".svg")
        made.add(file)
        drawn = draw(picture, shown)
        if not check:
            FOLDER.mkdir(exist_ok=True)
            file.write_text(drawn)
            print("wrote %s" % file.relative_to(ROOT))
        elif not file.exists() or file.read_text() != drawn:
            faults.append("%s is not the picture the meter's code draws now. To draw it again: "
                          "python3 tools/draw_screens.py" % file.relative_to(ROOT))
        line = "![%s](screens/%s.svg)" % (alt_text(picture, shown), name)
        if line not in guide:
            faults.append("docs/using.md does not show this picture with its labels as alt text. It needs "
                          "the line:\n%s" % line)
    for file in sorted(set(FOLDER.glob("*")) - made):
        faults.append("%s is not a picture this makes" % file.relative_to(ROOT))
    for fault in faults:
        print("draw_screens: " + fault)
    sys.exit(1 if faults else 0)
