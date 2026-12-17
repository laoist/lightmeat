# SPDX-License-Identifier: GPL-3.0-or-later

"""Draws docs/wiring.svg: how the parts are wired to the board.

Run it from the repo root:

  python3 tools/draw_wiring.py           writes the picture
  python3 tools/draw_wiring.py --check   writes nothing, and fails if the picture
                                         is not the one it would write, or if a
                                         control's pin here is not its pin in
                                         src/main.cpp

The pins are the ones in the "Wiring" table of docs/spec-v1.md. Four small
pictures are clearer than one: with pins on both sides of the board, twenty-two
wires in a single picture cross each other a dozen times.
"""

import re
import sys

from brand import MONO, SANS, blend, palette, ratio
from licences import notice

# The pin each control is on, by the name src/main.cpp gives it. The picture is
# laid out by hand for these pins: the corners of its wires are worked out for
# them. So when a pin moves in the firmware it is moved here, the wires are
# laid again, and --check fails until then. The screen and the sensor are on
# the board's own I2C pins, D4 and D5, which the firmware does not name. The
# last is no control's: it is the pin the battery's voltage is read on.
PINS = {"kReadingButton": "D0", "kKnobA": "D1", "kKnobB": "D3", "kKnobPush": "D8",
        "kSettingsButton": "D7", "kPowerSwitch": "D9", "kBattery": "D10"}
READING, KNOB_A, KNOB_B, KNOB_PUSH, SETTINGS, POWER, BATTERY = PINS.values()

# The project's colours (docs/brand.md). Every part is drawn in the case's
# black on the page's ground, so that the wires are the only colour.
COLOURS = palette()
BG = PANEL = COLOURS["bone"]
EDGE = COLOURS["edge"]
INK = PCB = COLOURS["case"]
SOFT = COLOURS["soft"]
GLASS = COLOURS["glass"]
ON_PART = COLOURS["bone"]            # a used pin's name, and other words on a part
DIM = blend(PCB, EDGE, 0.68)         # a pin that is not used, and its name
DIM_PAD = blend(PCB, EDGE, 0.4)
DETAIL = blend(PCB, EDGE, 0.25)      # an edge drawn on a part
PAD = COLOURS["bone"]                # a part's own solder pads

# One colour per wire, the same in every picture. Red for power and black for
# ground are how wiring is always drawn. The reading button's wire is the pink
# the reading button has everywhere else. The rest are only told apart.
RED = "#d1242f"            # power
BLACK = INK                # ground
BLUE = "#0969da"           # SDA
AMBER = "#9a6700"          # SCL
PINK = COLOURS["pink"]     # reading button
PURPLE = "#8250df"         # knob A
ORANGE = "#bc4c00"         # knob B
GREEN = "#1a7f37"          # knob push switch
TEAL = "#0b7285"           # settings button
GREY = "#6e7781"           # power switch
OLIVE = "#636c00"          # the pin the battery is read on

# A wire is a line, which has to stand out 3 to 1 from the ground it runs
# over; words have to stand out 4.5 to 1.
for wire_colour in (RED, BLACK, BLUE, AMBER, PINK, PURPLE, ORANGE, GREEN, TEAL, GREY, OLIVE):
    assert ratio(wire_colour, PANEL) >= 3, "a wire in %s is too faint on the panel" % wire_colour
for words, ground in ((INK, PANEL), (SOFT, PANEL), (ON_PART, PCB), (DIM, PCB), (DIM, GLASS), (ON_PART, SOFT), (INK, EDGE)):
    assert ratio(words, ground) >= 4.5, "%s on %s is too faint to read" % (words, ground)
assert ratio(EDGE, PCB) >= 3, "the settings button is too faint on its part"

LEFT_PINS = ["D0", "D1", "D2", "D3", "D4", "D5", "D6"]
RIGHT_PINS = ["5V", "GND", "3V3", "D10", "D9", "D8", "D7"]
BOARD_W, BOARD_H = 120, 280

out = []
add = out.append


def text(x, y, s, size=12, fill=INK, anchor="start", weight=400, family=SANS):
    add('<text x="%g" y="%g" font-family="%s" font-size="%g" font-weight="%d" fill="%s" '
        'text-anchor="%s">%s</text>' % (x, y, family, size, weight, fill, anchor, s))


def rect(x, y, w, h, fill, stroke="none", rx=4, width=1):
    add('<rect x="%g" y="%g" width="%g" height="%g" rx="%g" fill="%s" stroke="%s" '
        'stroke-width="%g"/>' % (x, y, w, h, rx, fill, stroke, width))


def circle(x, y, r, fill, stroke="none", width=1, extra=""):
    add('<circle cx="%g" cy="%g" r="%g" fill="%s" stroke="%s" stroke-width="%g"%s/>'
        % (x, y, r, fill, stroke, width, extra))


def row_y(by, row):
    return by + 70 + 30 * row


def left_pad(bx, by, name):
    return bx + 14, row_y(by, LEFT_PINS.index(name))


def right_pad(bx, by, name):
    return bx + 106, row_y(by, RIGHT_PINS.index(name))


def wire(points, colour, on=PANEL):
    """A wire along right-angled points, with rounded corners. It is drawn over
    a wider line in the background colour, so that where two wires cross, the
    later one visibly passes over the earlier one."""
    d = "M %g,%g" % points[0]
    for i in range(1, len(points) - 1):
        (x0, y0), (x1, y1), (x2, y2) = points[i - 1], points[i], points[i + 1]
        r = min(8, abs(x1 - x0 + y1 - y0) / 2, abs(x2 - x1 + y2 - y1) / 2)
        ax = x1 - r * (x1 > x0) + r * (x1 < x0)
        ay = y1 - r * (y1 > y0) + r * (y1 < y0)
        bx = x1 + r * (x2 > x1) - r * (x2 < x1)
        by = y1 + r * (y2 > y1) - r * (y2 < y1)
        d += " L %g,%g Q %g,%g %g,%g" % (ax, ay, x1, y1, bx, by)
    d += " L %g,%g" % points[-1]
    add('<path d="%s" fill="none" stroke="%s" stroke-width="8" stroke-linecap="round"/>' % (d, on))
    add('<path d="%s" fill="none" stroke="%s" stroke-width="3" stroke-linecap="round"/>' % (d, colour))


def joint(x, y, colour):
    circle(x, y, 4.5, colour)


def board(bx, by, used, battery=False):
    """The XIAO ESP32-S3 from above, USB port at the top. `used` maps a pin
    name to the colour of the wire on it; the other pins are dimmed."""
    rect(bx, by, BOARD_W, BOARD_H, PCB, rx=8)
    rect(bx + 38, by - 9, 44, 26, EDGE, SOFT, rx=4)
    text(bx + 60, by + 8, "USB-C", 8, INK, "middle", 600, MONO)
    text(bx + 60, by + 271, "XIAO ESP32-S3", 9, DIM, "middle", 600)
    for names, pad_x, label_x, anchor in ((LEFT_PINS, bx + 14, bx + 26, "start"),
                                         (RIGHT_PINS, bx + 106, bx + 94, "end")):
        for row, name in enumerate(names):
            y = row_y(by, row)
            colour = used.get(name)
            circle(pad_x, y, 6, colour or DIM_PAD, ON_PART if colour else DIM, 1.5)
            text(label_x, y + 4, name, 11, ON_PART if colour else DIM, anchor,
                 700 if colour else 400, MONO)
    if battery:
        text(bx + 60, by + 34, "BAT−", 8.5, ON_PART, "end", 600, MONO)
        text(bx + 60, by + 54, "BAT+", 8.5, ON_PART, "end", 600, MONO)


def panel(px, py, title, note):
    rect(px, py, 420, 480, PANEL, EDGE, rx=10)
    text(px + 20, py + 32, title, 16, INK, weight=600)
    text(px + 20, py + 52, note, 12, SOFT)


def screen(px, py):
    """A 0.96 inch I2C OLED, upright, with its four pins along the top."""
    x, y = px + 290, py + 150
    rect(x, y, 112, 100, PCB, rx=5)
    rect(x + 10, y + 30, 92, 58, GLASS, DETAIL, rx=2)
    text(x + 56, y + 63, "screen", 11, DIM, "middle")
    pins = {}
    for i, name in enumerate(["GND", "VCC", "SCL", "SDA"]):
        pin_x = x + 14 + 28 * i
        circle(pin_x, y, 5, PAD, SOFT)
        text(pin_x, y + 20, name, 9.5, ON_PART, "middle", 600, MONO)
        pins[name] = (pin_x, y)
    return pins


def sensor(px, by):
    """A VEML7700 breakout, turned so its four pins face the board."""
    x, y = px + 300, row_y(by, 1) - 84
    rect(x, y, 96, 140, PCB, rx=5)
    rect(x + 58, y + 58, 20, 20, GLASS, DETAIL, rx=2)
    text(x + 68, y + 98, "sensor", 11, DIM, "middle")
    pins = {}
    for i, name in enumerate(["SDA", "SCL", "GND", "VIN"]):
        pin_y = row_y(by, 1) - 60 + 30 * i
        circle(x, pin_y, 5, PAD, SOFT)
        text(x + 12, pin_y + 4, name, 9.5, ON_PART, "start", 600, MONO)
        pins[name] = (x, pin_y)
    return pins


def knob(px, by):
    """A rotary encoder: A, C and B on one side, the push switch on the other."""
    x, top = px + 70, row_y(by, 1) - 12
    rect(x, top, 80, 84, EDGE, SOFT, rx=6)
    circle(x + 40, top + 42, 20, PAD, SOFT, 1.5)
    circle(x + 40, top + 42, 8, EDGE, SOFT)
    pins = {}
    for row, name in ((1, "A"), (2, "C"), (3, "B")):
        y = row_y(by, row)
        circle(x + 80, y, 5, PAD, SOFT)
        text(x + 71, y + 4, name, 10, INK, "end", 700, MONO)
        pins[name] = (x + 80, y)
    for name, y in (("SW1", row_y(by, 1) + 10), ("SW2", row_y(by, 3) - 10)):
        circle(x, y, 5, PAD, SOFT)
        text(x + 9, y + 3.5, "sw", 9, INK, "start", 700, MONO)
        pins[name] = (x, y)
    text(x + 40, top - 8, "knob", 12, SOFT, "middle")
    return pins


def button(px, by):
    x, y = px + 96, by - 30
    rect(x, y, 54, 50, PCB, rx=5)
    circle(x + 27, y + 25, 14, PINK)
    text(x + 27, y - 8, "reading button", 12, SOFT, "middle")
    pins = {"a": (x, y + 20), "b": (x + 54, y + 34)}
    for pin in pins.values():
        circle(pin[0], pin[1], 5, PAD, SOFT)
    return pins


def settings_button(px, by):
    """Smaller than the reading button and in the hairline colour, as on the
    simulator's page. Both its legs face the board."""
    x, y = px + 362, by + 214
    rect(x, y, 50, 50, PCB, rx=5)
    circle(x + 25, y + 25, 11, EDGE)
    text(x + 25, y - 22, "settings", 12, SOFT, "middle")
    text(x + 25, y - 8, "button", 12, SOFT, "middle")
    pins = {"gnd": (x, y + 14), "d7": (x, y + 36)}
    for pin in pins.values():
        circle(pin[0], pin[1], 5, PAD, SOFT)
    return pins


def power_switch(px, by):
    """A slide switch with three legs in a row, all facing the board: the
    middle one and an end on either side. Its lever is drawn at the 3V3 end,
    which is on."""
    x, y = px + 362, by + 106
    rect(x, y, 50, 68, PCB, rx=5)
    rect(x + 20, y + 8, 18, 52, PCB, EDGE, rx=3, width=1.5)
    rect(x + 23, y + 11, 12, 20, PAD, rx=2)
    text(x + 25, y - 22, "power", 12, SOFT, "middle")
    text(x + 25, y - 8, "switch", 12, SOFT, "middle")
    pins = {"3v3": (x, y + 10), "d9": (x, y + 34), "gnd": (x, y + 58)}
    for pin in pins.values():
        circle(pin[0], pin[1], 5, PAD, SOFT)
    return pins


def battery(px, by):
    x, y = px + 330, by + 12
    rect(x, y, 74, 60, SOFT, rx=6)
    text(x + 37, y + 27, "battery", 11, ON_PART, "middle", 600)
    text(x + 37, y + 42, "3.7 V", 10, ON_PART, "middle")
    return {"-": (x, by + 30), "+": (x, by + 50)}


def resistor(x, top, bottom, value):
    """A resistor standing in a wire that runs down from `top` to `bottom`,
    with its value under the wire's lower end."""
    middle = (top + bottom) / 2
    rect(x - 7, middle - 15, 14, 30, PANEL, INK, rx=3, width=2)
    text(x, bottom + 22, value, 11, INK, "middle", 600, MONO)


def capacitor(x, top, bottom, value):
    """A capacitor in the same place: two plates across the wire, with a gap
    between them."""
    middle = (top + bottom) / 2
    rect(x - 6, middle - 3.5, 12, 7, PANEL, rx=0)
    for y in (middle - 3.5, middle + 3.5):
        add('<path d="M %g,%g L %g,%g" fill="none" stroke="%s" stroke-width="3" stroke-linecap="round"/>'
            % (x - 11, y, x + 11, y, INK))
    text(x, bottom + 22, value, 11, INK, "middle", 600, MONO)


W, H = 890, 1620
add("<!-- %s -->" % notice("docs/wiring.svg"))
add('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 %d %d" width="%d" height="%d" '
    'role="img" aria-labelledby="wiring-title wiring-desc">' % (W, H, W, H))
add('<title id="wiring-title">Wiring the lightmeat meter</title>')
add('<desc id="wiring-desc">Four pictures of the XIAO ESP32-S3 board from above. The screen and '
    'the light sensor each join GND, 3V3, D5 (SCL) and D4 (SDA). The reading button joins %s and '
    'GND. The knob joins %s, %s, %s and GND. The settings button joins %s and GND. The power '
    'switch joins %s by its middle leg, and 3V3 and GND by its two ends. The battery joins the '
    'two pads under the board. So that the meter can read the battery, a 1 MΩ resistor joins the '
    'BAT+ pad to %s, and a second 1 MΩ resistor and a 100 nF capacitor each join %s to GND.</desc>'
    % (READING, KNOB_A, KNOB_B, KNOB_PUSH, SETTINGS, POWER, BATTERY, BATTERY))
rect(0, 0, W, H, BG, rx=0)
I2C = {"GND": BLACK, "3V3": RED, "D4": BLUE, "D5": AMBER}

# ---- 1. the screen
px, py = 20, 20
panel(px, py, "1 · Screen", "Four wires.")
bx, by = px + 130, py + 160
pins = screen(px, py)
gnd, v33 = right_pad(bx, by, "GND"), right_pad(bx, by, "3V3")
sda, scl = left_pad(bx, by, "D4"), left_pad(bx, by, "D5")
wire([v33, (px + 276, v33[1]), (px + 276, py + 124), (pins["VCC"][0], py + 124), pins["VCC"]], RED)
wire([gnd, (px + 262, gnd[1]), (px + 262, py + 108), (pins["GND"][0], py + 108), pins["GND"]], BLACK)
wire([sda, (px + 100, sda[1]), (px + 100, py + 92), (pins["SDA"][0], py + 92), pins["SDA"]], BLUE)
wire([scl, (px + 84, scl[1]), (px + 84, py + 76), (pins["SCL"][0], py + 76), pins["SCL"]], AMBER)
board(bx, by, I2C)
screen(px, py)

# ---- 2. the light sensor
px = 450
panel(px, py, "2 · Light sensor", "The same four board pins as the screen.")
bx, by = px + 130, py + 160
pins = sensor(px, by)
gnd, v33 = right_pad(bx, by, "GND"), right_pad(bx, by, "3V3")
sda, scl = left_pad(bx, by, "D4"), left_pad(bx, by, "D5")
wire([gnd, pins["GND"]], BLACK)
wire([v33, pins["VIN"]], RED)
wire([scl, (px + 84, scl[1]), (px + 84, py + 100), (px + 266, py + 100), (px + 266, pins["SCL"][1]),
      pins["SCL"]], AMBER)
wire([sda, (px + 100, sda[1]), (px + 100, py + 116), (px + 282, py + 116), (px + 282, pins["SDA"][1]),
      pins["SDA"]], BLUE)
board(bx, by, I2C)
sensor(px, by)

# ---- 3. the two buttons, the knob, the power switch and the battery
px, py = 20, 516
panel(px, py, "3 · Buttons, knob, switch and battery", "Every black wire is ground.")
bx, by = px + 200, py + 140
k, b, s, cell = knob(px, by), button(px, by), settings_button(px, by), battery(px, by)
p = power_switch(px, by)
gnd, d8, d0 = right_pad(bx, by, "GND"), right_pad(bx, by, KNOB_PUSH), left_pad(bx, by, READING)
d7, d9, v33 = right_pad(bx, by, SETTINGS), right_pad(bx, by, POWER), right_pad(bx, by, "3V3")
rail = px + 40                  # the ground wire down the left and round under the board
under = by + BOARD_H            # the board's bottom edge
c_y = row_y(by, 3) + 44         # where the knob's C wire turns back to the ground wire
wire([b["a"], (rail, b["a"][1]), (rail, under + 36), (px + 346, under + 36), (px + 346, gnd[1]), gnd],
     BLACK)
wire([d8, (px + 330, d8[1]), (px + 330, under + 20), (px + 56, under + 20), (px + 56, k["SW2"][1]),
      k["SW2"]], GREEN)
wire([k["SW1"], (rail, k["SW1"][1])], BLACK)
wire([k["A"], left_pad(bx, by, KNOB_A)], PURPLE)
wire([k["B"], left_pad(bx, by, KNOB_B)], ORANGE)
wire([k["C"], (px + 172, k["C"][1]), (px + 172, c_y), (rail, c_y)], BLACK)
wire([b["b"], (px + 182, b["b"][1]), (px + 182, d0[1]), d0], PINK)
# The settings button sits beyond the ground wire: one leg joins it, and the
# wire from D7 crosses it and the knob's.
wire([s["gnd"], (px + 346, s["gnd"][1])], BLACK)
wire([d7, s["d7"]], TEAL)
# The power switch sits beyond the ground wire too: one end joins it, and the
# wires from 3V3 and D9 cross it.
wire([p["gnd"], (px + 346, p["gnd"][1])], BLACK)
wire([v33, (px + 330, v33[1]), (px + 330, p["3v3"][1]), p["3v3"]], RED)
wire([d9, (px + 334, d9[1]), (px + 334, p["d9"][1]), p["d9"]], GREY)
joint(rail, k["SW1"][1], BLACK)
joint(rail, c_y, BLACK)
joint(px + 346, s["gnd"][1], BLACK)
joint(px + 346, p["gnd"][1], BLACK)
board(bx, by, {"GND": BLACK, "3V3": RED, READING: PINK, KNOB_A: PURPLE, KNOB_B: ORANGE,
               KNOB_PUSH: GREEN, SETTINGS: TEAL, POWER: GREY}, battery=True)
# The battery's two wires go to the pads on the underside, drawn on top here.
wire([cell["-"], (bx + 70, cell["-"][1])], BLACK, on=EDGE)
wire([cell["+"], (bx + 70, cell["+"][1])], RED, on=PCB)
for y, colour in ((by + 30, BLACK), (by + 50, RED)):
    circle(bx + 70, y, 5.5, colour, ON_PART, 1.5, ' stroke-dasharray="2.5,2"')
knob(px, by)
button(px, by)
settings_button(px, by)
power_switch(px, by)
battery(px, by)

# ---- 4. the three parts the battery is read through
px, py = 450, 516
panel(px, py, "4 · Reading the battery", "Two resistors and a capacitor, in the wires.")
bx, by = px + 130, py + 160
gnd, d10 = right_pad(bx, by, "GND"), right_pad(bx, by, BATTERY)
plus = (bx + 70, by + 50)
# The capacitor and the resistor from the pin to GND stand between the pin's
# wire and the ground wire, and the resistor from the BAT+ pad comes down to
# the pin's wire beyond them, so that no two wires cross.
c_x, low_x, high_x = px + 285, px + 335, px + 385
wire([gnd, (low_x, gnd[1])], BLACK)
wire([d10, (high_x, d10[1])], OLIVE)
wire([(c_x, gnd[1]), (c_x, d10[1])], INK)
wire([(low_x, gnd[1]), (low_x, d10[1])], INK)
wire([(bx + BOARD_W, plus[1]), (high_x, plus[1]), (high_x, d10[1])], RED)
for x, y, colour in ((c_x, gnd[1], BLACK), (low_x, gnd[1], BLACK),
                     (c_x, d10[1], OLIVE), (low_x, d10[1], OLIVE), (high_x, d10[1], OLIVE)):
    joint(x, y, colour)
capacitor(c_x, gnd[1], d10[1], "100 nF")
resistor(low_x, gnd[1], d10[1], "1 MΩ")
resistor(high_x, plus[1], d10[1], "1 MΩ")
board(bx, by, {"GND": BLACK, BATTERY: OLIVE}, battery=True)
# The BAT+ pad is on the underside, drawn on top here as in the third picture:
# the battery's own red wire is on it already. The wire is drawn over the
# board as far as its edge, and then once more across the edge with no
# ground under it, so that it is whole where the two pieces meet.
edge = bx + BOARD_W
wire([plus, (edge - 4, plus[1])], RED, on=PCB)
add('<path d="M %g,%g L %g,%g" fill="none" stroke="%s" stroke-width="3"/>'
    % (edge - 8, plus[1], edge + 4, plus[1], RED))
circle(plus[0], plus[1], 5.5, RED, ON_PART, 1.5, ' stroke-dasharray="2.5,2"')

# ---- what joins what, in words, under the pictures, in two columns
text(20, 1030, "What joins what", 16, INK, weight=600)
for x, column in ((20, (
    ("Screen", ["GND → GND", "3V3 → VCC", "D5  → SCL", "D4  → SDA"]),
    ("Light sensor", ["GND → GND", "3V3 → VIN", "D5  → SCL", "D4  → SDA"]),
    ("Reading button", ["%-3s → one leg" % READING, "GND → the other leg"]),
    ("Knob", ["%-3s → A" % KNOB_A, "%-3s → B" % KNOB_B, "GND → C",
              "%-3s → one leg of its switch" % KNOB_PUSH, "GND → the other leg"]),
)), (450, (
    ("Settings button", ["%-3s → one leg" % SETTINGS, "GND → the other leg"]),
    ("Power switch", ["%-3s → the middle leg" % POWER, "3V3 → the end that is on", "GND → the end that is off"]),
    ("Battery", ["BAT− pad → black wire", "BAT+ pad → red wire"]),
    ("Reading the battery", ["BAT+ pad → 1 MΩ resistor → %s" % BATTERY,
                             "%s → 1 MΩ resistor → GND" % BATTERY,
                             "%s → 100 nF capacitor → GND" % BATTERY]),
))):
    y = 1042
    for heading, lines in column:
        y += 22
        text(x, y, heading, 13, INK, weight=600)
        for line in lines:
            y += 17
            add('<text x="%g" y="%g" font-family="%s" font-size="12.5" fill="%s" xml:space="preserve">%s</text>'
                % (x + 12, y, MONO, INK, line))

y = 1440
for i, line in enumerate([
    "Wire by the names printed on your parts, not by where the pins sit: sellers order the pins differently,",
    "and some screens swap VCC and GND.",
    "The screen and the sensor go to the same four board pins. Join them at the board or at one of the parts.",
    "The battery pads are under the board; the − pad is the one nearer the USB port.",
    "On a KY-040 knob module, CLK is A, DT is B, SW is the switch and GND is C.",
    "The power switch is read by the meter and does not cut the battery off. Slid towards its 3V3 leg, the meter is on.",
    "The two resistors and the capacitor are soldered into the wires. The meter reads half the battery's voltage on %s." % BATTERY,
    "Dimmed pins are not used. Wires that cross are not joined, unless there is a dot where they meet.",
]):
    text(20, y + 19 * i, line, 12.5, SOFT)

add("</svg>")
drawn = "\n".join(out) + "\n"
if sys.argv[1:] == ["--check"]:
    faults = []
    firmware = dict(re.findall(r"^const uint8_t (k\w+) = (D\d+);", open("src/main.cpp").read(), re.M))
    if firmware != PINS:
        faults.append("the pins here are %s and those in src/main.cpp are %s" % (PINS, firmware))
    if open("docs/wiring.svg").read() != drawn:
        faults.append("docs/wiring.svg is not the picture this draws: run python3 tools/draw_wiring.py")
    if faults:
        sys.exit("draw_wiring: " + "; ".join(faults))
else:
    open("docs/wiring.svg", "w").write(drawn)
    print("wrote docs/wiring.svg")
