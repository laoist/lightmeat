"""Draws docs/wiring.svg: how the parts are wired to the board.

Run it from the repo root:  python3 tools/draw_wiring.py

The pins are the ones in the "Wiring" table of docs/spec-v1.md. Three small
pictures are clearer than one: with pins on both sides of the board, sixteen
wires in a single picture cross each other a dozen times.
"""

BG = "#ffffff"
PANEL = "#f6f8fa"
EDGE = "#d0d7de"
INK = "#1f2328"
SOFT = "#59636e"
PCB = "#2d333b"
SANS = "-apple-system, 'Segoe UI', Helvetica, Arial, sans-serif"
MONO = "ui-monospace, SFMono-Regular, Menlo, Consolas, monospace"

# One colour per wire, the same in every picture.
RED = "#d1242f"     # power
BLACK = "#1f2328"   # ground
BLUE = "#0969da"    # SDA
AMBER = "#bf8700"   # SCL
GREEN = "#1a7f37"   # reading button
PURPLE = "#8250df"  # knob A
ORANGE = "#bc4c00"  # knob B
PINK = "#bf3989"    # knob push switch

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
    rect(bx, by, BOARD_W, BOARD_H, PCB, "#0d1117", rx=8)
    rect(bx + 38, by - 9, 44, 26, "#c9d1d9", "#8c959f", rx=4)
    text(bx + 60, by + 8, "USB-C", 8, "#24292f", "middle", 600, MONO)
    text(bx + 60, by + 271, "XIAO ESP32-S3", 9, "#9198a1", "middle", 600)
    for names, pad_x, label_x, anchor in ((LEFT_PINS, bx + 14, bx + 26, "start"),
                                         (RIGHT_PINS, bx + 106, bx + 94, "end")):
        for row, name in enumerate(names):
            y = row_y(by, row)
            colour = used.get(name)
            circle(pad_x, y, 6, colour or "#57606a", "#ffffff" if colour else "#6e7781", 1.5)
            text(label_x, y + 4, name, 11, "#ffffff" if colour else "#9198a1", anchor,
                 700 if colour else 400, MONO)
    if battery:
        text(bx + 60, by + 34, "BAT−", 8.5, "#ffffff", "end", 600, MONO)
        text(bx + 60, by + 54, "BAT+", 8.5, "#ffffff", "end", 600, MONO)


def panel(px, py, title, note):
    rect(px, py, 420, 480, PANEL, EDGE, rx=10)
    text(px + 20, py + 32, title, 16, INK, weight=600)
    text(px + 20, py + 52, note, 12, SOFT)


def screen(px, py):
    """A 0.96 inch I2C OLED, upright, with its four pins along the top."""
    x, y = px + 290, py + 150
    rect(x, y, 112, 100, "#1f4e8c", "#143a6b", rx=5)
    rect(x + 10, y + 30, 92, 58, "#0d1117", "#30363d", rx=2)
    text(x + 56, y + 63, "screen", 11, "#9198a1", "middle")
    pins = {}
    for i, name in enumerate(["GND", "VCC", "SCL", "SDA"]):
        pin_x = x + 14 + 28 * i
        circle(pin_x, y, 5, "#d4a72c", "#9a6700")
        text(pin_x, y + 20, name, 9.5, "#ffffff", "middle", 600, MONO)
        pins[name] = (pin_x, y)
    return pins


def sensor(px, by):
    """A VEML7700 breakout, turned so its four pins face the board."""
    x, y = px + 300, row_y(by, 1) - 84
    rect(x, y, 96, 140, "#6639ba", "#512a97", rx=5)
    rect(x + 58, y + 58, 20, 20, "#0d1117", "#30363d", rx=2)
    text(x + 68, y + 98, "sensor", 11, "#e2d6f8", "middle")
    pins = {}
    for i, name in enumerate(["SDA", "SCL", "GND", "VIN"]):
        pin_y = row_y(by, 1) - 60 + 30 * i
        circle(x, pin_y, 5, "#d4a72c", "#9a6700")
        text(x + 12, pin_y + 4, name, 9.5, "#ffffff", "start", 600, MONO)
        pins[name] = (x, pin_y)
    return pins


def knob(px, by):
    """A rotary encoder: A, C and B on one side, the push switch on the other."""
    x, top = px + 70, row_y(by, 1) - 12
    rect(x, top, 80, 84, "#afb8c1", "#6e7781", rx=6)
    circle(x + 40, top + 42, 20, "#d0d7de", "#6e7781", 1.5)
    circle(x + 40, top + 42, 8, "#8c959f", "#57606a")
    pins = {}
    for row, name in ((1, "A"), (2, "C"), (3, "B")):
        y = row_y(by, row)
        circle(x + 80, y, 5, "#d4a72c", "#9a6700")
        text(x + 71, y + 4, name, 10, INK, "end", 700, MONO)
        pins[name] = (x + 80, y)
    for name, y in (("SW1", row_y(by, 1) + 10), ("SW2", row_y(by, 3) - 10)):
        circle(x, y, 5, "#d4a72c", "#9a6700")
        text(x + 9, y + 3.5, "sw", 9, INK, "start", 700, MONO)
        pins[name] = (x, y)
    text(x + 40, top - 8, "knob", 12, SOFT, "middle")
    return pins


def button(px, by):
    x, y = px + 96, by - 30
    rect(x, y, 54, 50, "#32383f", "#0d1117", rx=5)
    circle(x + 27, y + 25, 14, "#57606a", "#8c959f", 1.5)
    text(x + 27, y - 8, "reading button", 12, SOFT, "middle")
    pins = {"a": (x, y + 20), "b": (x + 54, y + 34)}
    for pin in pins.values():
        circle(pin[0], pin[1], 5, "#d4a72c", "#9a6700")
    return pins


def battery(px, by):
    x, y = px + 330, by + 12
    rect(x, y, 74, 60, "#8c959f", "#57606a", rx=6)
    text(x + 37, y + 27, "battery", 11, "#ffffff", "middle", 600)
    text(x + 37, y + 42, "3.7 V", 10, "#ffffff", "middle")
    return {"-": (x, by + 30), "+": (x, by + 50)}


W, H = 890, 1176
add('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 %d %d" width="%d" height="%d" '
    'role="img" aria-labelledby="wiring-title wiring-desc">' % (W, H, W, H))
add('<title id="wiring-title">Wiring the lightmeat meter</title>')
add('<desc id="wiring-desc">Three pictures of the XIAO ESP32-S3 board from above. The screen and '
    'the light sensor each join GND, 3V3, D5 (SCL) and D4 (SDA). The reading button joins D0 and '
    'GND. The knob joins D1, D3, D8 and GND. The battery joins the two pads under the board.</desc>')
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

# ---- 3. the reading button, the knob and the battery
px, py = 20, 516
panel(px, py, "3 · Button, knob and battery", "Every black wire is ground.")
bx, by = px + 200, py + 140
k, b, cell = knob(px, by), button(px, by), battery(px, by)
gnd, d8, d0 = right_pad(bx, by, "GND"), right_pad(bx, by, "D8"), left_pad(bx, by, "D0")
rail = px + 40                  # the ground wire down the left and round under the board
under = by + BOARD_H            # the board's bottom edge
c_y = row_y(by, 3) + 44         # where the knob's C wire turns back to the ground wire
wire([b["a"], (rail, b["a"][1]), (rail, under + 36), (px + 346, under + 36), (px + 346, gnd[1]), gnd],
     BLACK)
wire([d8, (px + 330, d8[1]), (px + 330, under + 20), (px + 56, under + 20), (px + 56, k["SW2"][1]),
      k["SW2"]], PINK)
wire([k["SW1"], (rail, k["SW1"][1])], BLACK)
wire([k["A"], left_pad(bx, by, "D1")], PURPLE)
wire([k["B"], left_pad(bx, by, "D3")], ORANGE)
wire([k["C"], (px + 172, k["C"][1]), (px + 172, c_y), (rail, c_y)], BLACK)
wire([b["b"], (px + 182, b["b"][1]), (px + 182, d0[1]), d0], GREEN)
joint(rail, k["SW1"][1], BLACK)
joint(rail, c_y, BLACK)
board(bx, by, {"GND": BLACK, "D0": GREEN, "D1": PURPLE, "D3": ORANGE, "D8": PINK}, battery=True)
# The battery's two wires go to the pads on the underside, drawn on top here.
wire([cell["-"], (bx + 70, cell["-"][1])], BLACK, on="#c9d1d9")
wire([cell["+"], (bx + 70, cell["+"][1])], RED, on=PCB)
for y, colour in ((by + 30, BLACK), (by + 50, RED)):
    circle(bx + 70, y, 5.5, colour, "#ffffff", 1.5, ' stroke-dasharray="2.5,2"')
knob(px, by)
button(px, by)
battery(px, by)

# ---- what joins what, in words, beside the third picture
x, y = 470, 548
text(x, y, "What joins what", 16, INK, weight=600)
y += 12
for heading, lines in (
    ("Screen", ["GND → GND", "3V3 → VCC", "D5  → SCL", "D4  → SDA"]),
    ("Light sensor", ["GND → GND", "3V3 → VIN", "D5  → SCL", "D4  → SDA"]),
    ("Reading button", ["D0  → one leg", "GND → the other leg"]),
    ("Knob", ["D1  → A", "D3  → B", "GND → C", "D8  → one leg of its switch", "GND → the other leg"]),
    ("Battery", ["BAT− pad → black wire", "BAT+ pad → red wire"]),
):
    y += 26
    text(x, y, heading, 13, INK, weight=600)
    for line in lines:
        y += 19
        add('<text x="%g" y="%g" font-family="%s" font-size="12.5" fill="%s" xml:space="preserve">%s</text>'
            % (x + 12, y, MONO, INK, line))

y = 1052
for i, line in enumerate([
    "Wire by the names printed on your parts, not by where the pins sit: sellers order the pins differently,",
    "and some screens swap VCC and GND.",
    "The screen and the sensor go to the same four board pins. Join them at the board or at one of the parts.",
    "The battery pads are under the board; the − pad is the one nearer the USB port.",
    "On a KY-040 knob module, CLK is A, DT is B, SW is the switch and GND is C.",
    "Dimmed pins are not used. Wires that cross are not joined, unless there is a dot where they meet.",
]):
    text(20, y + 19 * i, line, 12.5, SOFT)

add("</svg>")
open("docs/wiring.svg", "w").write("\n".join(out) + "\n")
print("wrote docs/wiring.svg")
