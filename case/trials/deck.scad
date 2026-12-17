// SPDX-License-Identifier: CERN-OHL-S-2.0

// TRIAL MODEL. This is not the meter's case, and nothing here has been printed.
// It belongs to docs/research/case-design.md, which says what it is for. The
// case that builds is ../lightmeat.scad.
//
// The concept is "the deck": one part is the back face and the four walls
// (the tub), a flat plate lies across the middle of it (the deck), and the
// front face closes it (the cover). Everything is put in from the open front.
//
// The file is in four steps, and the order is the point of it:
//   1. the bought parts, each described once by its own sizes;
//   2. the case's own numbers: walls and named clearances;
//   3. where things go, worked out from 1 and 2, and the checks on it;
//   4. the printed parts, drawn from 3.
// To fit a different part, change its numbers in step 1 and nothing else. The
// model then grows, or stops with a message that says what no longer fits.
//
// Units are millimetres. Positions inside the case are (u, v, d):
//   u  to the right, looking at the back face, from the inside of the left wall;
//   v  upwards, from the inside of the bottom wall;
//   d  depth: 0 at the inside of the back face, growing towards the front face.

part = "assembly";  // assembly | closed | inside | tub | deck | cover | tube | foot | knob_cap | read_cap | set_cap | fit_test
show_bought = true; // draw the bought parts in the pictures
$fn = 48;

// ---------------------------------------------------------------------------
// 1. THE BOUGHT PARTS. Sources are in docs/research/case-design.md, section 2.
//    None has been measured: each is from a maker's drawing unless marked.
// ---------------------------------------------------------------------------

/* [Board: Seeed XIAO ESP32-S3] */
board_pcb = [21.0, 17.8, 1.2];   // along the USB port, across it, thickness (thickness is typical, not from the sheet)
board_h = 5.0;                   // overall height
usb_shell = [8.98, 3.2];         // the USB-C socket: across, tall (the height is the usual one for the socket, not from the sheet)
usb_past_edge = 1.8;             // how far the socket stands past the board's edge

/* [Screen: 0.96 inch OLED module] */
screen_pcb = [27.3, 27.8, 1.6];      // the module's board. Sellers differ: 26 x 26 to 33 x 33.5
screen_glass = [26.7, 19.26, 1.6];   // the glass, and how far it stands above the board
screen_glass_up = 0;                 // the glass's centre above the board's centre (not known)
screen_view = [23.74, 12.86];        // what shows through the window
screen_view_up = 2.1;                // the window's centre above the glass's centre (read off the drawing)
screen_back = 2.0;                   // parts and joints behind the board

/* [Sensor: VEML7700 on Adafruit's board 4162, the STEMMA QT one] */
sensor_pcb = [25.4, 17.8, 1.6];
sensor_chip = [6.8, 2.35, 3.0];      // the sensor itself; its top is what the tube sits on
sensor_chip_in = 1.3;                // the sensor's centre in from the board's long edge (read off the drawing)

/* [Knob: Bourns PEC11R with push switch, 15 mm shaft] */
knob_body = [14.0, 13.4, 6.5];       // across its side lugs, across the other way, deep
knob_pins = 2.0;                     // its terminals behind the body, once bent over (3.5 straight)
knob_bush = [7.0, 5.0];              // the threaded collar: diameter, length
knob_shaft = [6.0, 15.0];            // diameter, and length from the front of the body

/* [Reading button and settings button: 6 mm push switch] */
button_body = [6.0, 6.0, 3.5];
button_h = 4.3;                      // top of the stem above the base: 4.3, 5, 7 and more are sold
button_stem_d = 3.5;

/* [Power switch: small slide switch, SS-12E17 kind] */
switch_body = [11.6, 4.1, 6.0];      // long, thick, deep
switch_pins = 1.5;                   // its legs behind the body, once bent over
switch_lever = [2.0, 2.1, 2.0];      // along the travel, across it, tall
switch_travel = 2.5;

/* [Battery: 400 mAh cell, PKCell LP801735] */
cell = [37.0, 17.5, 8.2];            // the maker's largest sizes, protection board included

/* [Tube] */
tube_angle = 45;                     // the metering angle, as a full cone
tube_bore_d = 6;

/* [Shoe foot: the standard flash shoe, as in ../lightmeat.scad, not checked] */
shoe_w = 18.4;
shoe_t = 1.9;
shoe_neck_w = 12.3;
shoe_neck_h = 2.2;
shoe_len = 18;

// ---------------------------------------------------------------------------
// 2. THE CASE'S OWN NUMBERS
// ---------------------------------------------------------------------------

/* [Clearances] */
gap = 0.5;        // room left round a bought part
fit = 0.15;       // room between two printed parts that slide together
foam = 0.5;       // room for a foam pad that stops a part rattling
min_wall = 1.2;   // the thinnest wall worth printing: three lines of a 0.4 mm nozzle
min_skin = 0.6;   // the thinnest flat skin: three 0.2 mm layers
max_bridge = 12;  // the longest flat span printed over nothing

/* [Walls] */
wall = 2.0;
back_t = 2.4;     // the back face
cover_t = 2.0;    // the front face
deck_t = 1.2;
corner_r = 4;
edge = 0.8;       // the chamfer round the back face and the front face
rail = 1.2;       // a rib that locates a part
post_d = 4.6;     // a post that takes a screw
board_lift = 1.0; // room under the board for the battery's two joints
knob_pad = 1.0;   // the pad on the cover that backs the knob

/* [Screws: M2 self-tapping, 6 mm long] */
pilot_d = 1.6;
clear_d = 2.4;
head_d = 4.2;

/* [Tube] */
tube_d = 8.4;     // the plug's outside
flange_d = 12;
flange_t = 1.0;
tube_groove = 0.4;

/* [Caps] */
cap_flange = 1.0; // the rim that keeps a cap from falling out, and its thickness
cap_socket = 0.4; // how far the switch's stem goes into the cap; the rest is room to press
read_cap_d = 11;
read_cap_proud = 1.2;
set_cap_d = 6;
set_cap_proud = 0;   // flush, so the two buttons differ by touch
knob_cap_d = 15;
button_v = 10;       // the two buttons' height above the bottom wall

/* [Colours, for the pictures only] */
tub_colour = "#3a3735";
deck_colour = "#6b6762";
cover_colour = "#4a4744";
tube_colour = "#1c1a1b";
foot_colour = "#57534f";
bone = "#f3efe7";
pink = "#c2335c";
bought_colour = "#8fa3ad";

// ---------------------------------------------------------------------------
// 3. WHERE THINGS GO
// ---------------------------------------------------------------------------

// 3a. Depth. Behind the back face lie the screen, the buttons and the power
// switch; the deck lies on the deepest of them. On the deck lie the cell, the
// board and the sensor. The knob stands in a column of its own, with no deck.
screen_stack = screen_pcb.z + screen_back + foam;
button_stack = cap_flange - cap_socket + button_h;
switch_stack = switch_body.y + 0.2;
deck_d = max(screen_stack, button_stack, switch_stack);
front_d = deck_d + deck_t;   // the deck's top

// The tube's length follows from its bore and the angle, as in ../lightmeat.scad.
tube_len = (tube_bore_d / 2) / tan(tube_angle / 2);

columns = [
  ["the cell on the deck", front_d + cell.z + foam],
  ["the tube over the sensor on the deck", front_d + sensor_pcb.z + sensor_chip.z + tube_len - flange_t - cover_t],
  ["the board on the deck", front_d + board_lift + board_h + gap],
  ["the knob's body and terminals", knob_body.z + knob_pins + knob_pad]
];
D = max([for (c = columns) c[1]]);            // the inside, back face to front face
sets_depth = [for (c = columns) if (c[1] == D) c[0]][0];
T = back_t + D + cover_t;                     // the case's thickness

sensor_lift = D - columns[1][1];              // a pad under the sensor, so the tube still meets it
knob_boss = D - columns[3][1];                // the block the knob's body sits on
knob_proud = knob_shaft.y - knob_boss - back_t;  // the shaft's end above the back face

// 3b. Plan. Screen at the left and controls at the right, as the spec has it.
scr_u0 = gap;
scr_v0 = gap;
scr_u1 = scr_u0 + screen_pcb.x;
scr_v1 = scr_v0 + screen_pcb.y;
glass_u = scr_u0 + screen_pcb.x / 2;
glass_v = scr_v0 + screen_pcb.y / 2 + screen_glass_up;

// The sensor sits at the edge of its board, so the tube overhangs that edge.
sens_u0 = gap;
sens_v0 = max(gap, gap + tube_d / 2 - sensor_chip_in);
sens_u1 = sens_u0 + sensor_pcb.x;
sens_v1 = sens_v0 + sensor_pcb.y;
tube_u = sens_u0 + sensor_pcb.x / 2;
tube_v = sens_v0 + sensor_chip_in;

// A screw post stands between the screen and sensor on one side and the board on the other.
p1_u = max(scr_u1, sens_u1) + gap + post_d / 2;
p1_v = gap + post_d / 2;

set_box = set_cap_d + 2 * cap_flange + 0.4;    // the room a button takes behind the face
read_box = read_cap_d + 2 * cap_flange + 0.4;
knob_col_w = knob_body.x + fit + rail + gap;   // the knob's column, against the right wall

widths = [
  ["the board beside the screw post", p1_u + post_d / 2 + gap + board_pcb.x],
  ["the cell beside the knob", gap + cell.x + fit + rail + gap + knob_col_w],
  ["the screen, the settings button and the knob", scr_u1 + gap + set_box + gap + knob_col_w]
];
Win = max([for (w = widths) w[1]]);
sets_width = [for (w = widths) if (w[1] == Win) w[0]][0];

board_u0 = Win - board_pcb.x;                  // the board's USB end is at the right wall
board_v0 = rail + 2 * fit;
board_v1 = board_v0 + board_pcb.y;

cell_u0 = gap;
cell_v0 = sens_v1 + rail + 2 * fit;            // a rib parts the cell from the sensor
cell_u1 = cell_u0 + cell.x;

knob_u = Win - fit - knob_body.x / 2;
knob_v0 = board_v1 + fit + rail + gap;         // the knob clears the board's row
knob_v1 = knob_v0 + knob_body.y;
knob_v = (knob_v0 + knob_v1) / 2;

heights = [
  ["the cell above the sensor board and its tube", cell_v0 + cell.y + gap],
  ["the knob above the board, under a screw post", knob_v1 + gap + post_d + gap],
  ["the power switch above the screen", scr_v1 + gap + switch_pins + switch_body.z]
];
Hin = max([for (h = heights) h[1]]);
sets_height = [for (h = heights) if (h[1] == Hin) h[0]][0];

W = Win + 2 * wall;
H = Hin + 2 * wall;

p2_u = Win - gap - post_d / 2;
p2_v = Hin - gap - post_d / 2;
posts = [[p1_u, p1_v], [p2_u, p2_v]];

read_u = knob_u;                               // the reading button, under the knob
set_u = scr_u1 + gap + set_box / 2;            // the settings button, beside the screen
sw_u0 = scr_u0 + (screen_pcb.x - switch_body.x) / 2;   // the power switch, in the top wall over the screen
sw_u1 = sw_u0 + switch_body.x;
switch_skin = 1.0;                             // the wall left where the lever comes through

// Short posts the deck rests on, where nothing else stands.
rests = [[3, scr_v1 + 2.5], [scr_u1 - 3, scr_v1 + 2.5], [set_u + set_box / 2 + 2.2, 2.6], [knob_u - knob_body.x / 2 - rail - 3, knob_v]];
leg = [p1_u, sens_v1 - 2.6];             // a leg on the cover that holds the deck down

lip_h = 2.5;   // the cover's lip, in pieces, only where nothing is in its way
lips = [
  ["left", fit, sens_v0 + 1, fit + rail, sens_v1 - 1],
  ["bottom, left of the tube", gap, fit, tube_u - tube_d / 2 - gap, fit + rail],
  ["bottom, right of the tube", tube_u + tube_d / 2 + gap, fit, sens_u1, fit + rail],
  ["right", Win - fit - rail, board_v0 + 1, Win - fit, board_v1 - 1],
  ["top", Win - knob_col_w + 1, Hin - fit - rail, p2_u - post_d / 2 - gap, Hin - fit]
];

// 3c. Every solid thing inside, as a named box [name, [u, v, d] low, [u, v, d] high].
function box(name, u0, v0, d0, u1, v1, d1) = [name, [u0, v0, d0], [u1, v1, d1]];
function round_box(name, u, v, dia, d0, d1) = box(name, u - dia / 2, v - dia / 2, d0, u + dia / 2, v + dia / 2, d1);

sensor_d0 = front_d + sensor_lift;
sensor_top = sensor_d0 + sensor_pcb.z + sensor_chip.z;
board_d0 = front_d + board_lift;

bought = [
  box("the screen", scr_u0, scr_v0, 0, scr_u1, scr_v1, screen_pcb.z + screen_back),
  round_box("the reading button", read_u, button_v, read_box, 0, button_stack),
  round_box("the settings button", set_u, button_v, set_box, 0, button_stack),
  box("the power switch", sw_u0, Hin - switch_body.z - switch_pins, 0, sw_u1, Hin, switch_body.y),
  box("the knob", knob_u - knob_body.x / 2, knob_v0, knob_boss, knob_u + knob_body.x / 2, knob_v1, knob_boss + knob_body.z + knob_pins),
  box("the cell", cell_u0, cell_v0, front_d, cell_u1, cell_v0 + cell.y, front_d + cell.z),
  box("the sensor board", sens_u0, sens_v0, sensor_d0, sens_u1, sens_v1, sensor_top),
  box("the board", board_u0, board_v0, board_d0, Win, board_v1, board_d0 + board_h)
];
printed = concat(
  [round_box("the tube", tube_u, tube_v, tube_d, sensor_top, D),
   box("the knob's block", knob_u - knob_body.x / 2 - fit - rail, knob_v0, 0, Win, knob_v1, knob_boss),
   round_box("the cover's leg", leg.x, leg.y, 3, front_d, D)],
  [for (i = [0 : len(posts) - 1]) round_box(str("screw post ", i + 1), posts[i].x, posts[i].y, post_d, 0, D)],
  [for (i = [0 : len(rests) - 1]) round_box(str("deck rest ", i + 1), rests[i].x, rests[i].y, 3, 0, deck_d)],
  [for (l = lips) box(str("the cover's lip (", l[0], ")"), l[1], l[2], D - lip_h, l[3], l[4], D)]
);
solids = concat(bought, printed);

// 3d. The checks. Each stops the build with a sentence that says what is wrong.
function r1(x) = round(x * 10) / 10;
function span(a0, a1, b0, b1) = min(a1, b1) - max(a0, b0);
function clash(a, b) = min(span(a[1].x, a[2].x, b[1].x, b[2].x), span(a[1].y, a[2].y, b[1].y, b[2].y), span(a[1].z, a[2].z, b[1].z, b[2].z));
// The knob stands on its own block, so those two may touch.
function may_touch(a, b) = (a[0] == "the knob" && b[0] == "the knob's block") || (b[0] == "the knob" && a[0] == "the knob's block");

for (i = [0 : len(solids) - 2], j = [i + 1 : len(solids) - 1])
  assert(clash(solids[i], solids[j]) < 0.01 || may_touch(solids[i], solids[j]),
    str("CASE CHECK: ", solids[i][0], " and ", solids[j][0], " are in the same place, by ", r1(clash(solids[i], solids[j])), " mm. Move one of them in step 3b."));

for (s = solids)
  assert(s[1].x > -0.01 && s[1].y > -0.01 && s[1].z > -0.01 && s[2].x < Win + 0.01 && s[2].y < Hin + 0.01 && s[2].z < D + 0.01,
    str("CASE CHECK: ", s[0], " does not fit inside the case, which is ", r1(Win), " x ", r1(Hin), " x ", r1(D), " mm inside."));

// What lies behind the back face has to be under the deck, except the knob.
for (s = [bought[0], bought[1], bought[2], bought[3]])
  assert(s[2].z <= deck_d + 0.01, str("CASE CHECK: ", s[0], " is ", r1(s[2].z), " mm deep, and the deck is only ", r1(deck_d), " mm from the back face."));

assert(knob_boss >= 0, str("CASE CHECK: the knob's body and terminals are ", r1(-knob_boss), " mm deeper than the case. A thicker cell, a shorter knob or a deeper case is needed."));
assert(knob_bush.y <= knob_boss + back_t, "CASE CHECK: the knob's threaded collar is longer than the back face and block are thick, so it would stand out of the back face.");
assert(knob_proud >= 4, str("CASE CHECK: only ", r1(knob_proud), " mm of the knob's shaft stands out of the back face, too little for a cap to grip."));
assert(sensor_lift >= 0, "CASE CHECK: the tube is too long to meet the sensor.");

bezel = back_t - screen_glass.z - 0.1;   // the back face left over the screen's glass
assert(bezel >= min_skin, str("CASE CHECK: the screen's glass stands ", screen_glass.z, " mm above its board, which leaves ", r1(bezel), " mm of back face over it; ", min_skin, " mm is the least that prints. Make back_t at least ", r1(screen_glass.z + 0.1 + min_skin), "."));
assert(wall >= min_wall && cover_t >= min_wall && deck_t >= min_wall, str("CASE CHECK: a wall, the cover or the deck is thinner than ", min_wall, " mm, which is the least that prints well."));
assert(wall - switch_skin >= 0 && switch_skin >= min_skin && switch_lever.z > switch_skin, "CASE CHECK: the power switch's lever does not reach through the wall. Buy one with a taller lever, or thin switch_skin.");
assert(usb_shell.x + 2 * gap <= max_bridge, "CASE CHECK: the opening for the USB socket is wider than a printer bridges cleanly.");

// Holes in the back face must leave a printable wall between them.
view_u0 = glass_u - screen_view.x / 2;
view_v0 = glass_v + screen_view_up - screen_view.y / 2;
holes = [
  box("the screen's glass", glass_u - screen_glass.x / 2 - fit, glass_v - screen_glass.y / 2 - fit, 0, glass_u + screen_glass.x / 2 + fit, glass_v + screen_glass.y / 2 + fit, 1),
  round_box("the reading button's hole", read_u, button_v, read_cap_d + 0.4, 0, 1),
  round_box("the settings button's hole", set_u, button_v, set_cap_d + 0.4, 0, 1),
  round_box("the knob's hole", knob_u, knob_v, knob_bush.x + 0.3, 0, 1)
];
for (i = [0 : len(holes) - 2], j = [i + 1 : len(holes) - 1])
  assert(-min(span(holes[i][1].x, holes[i][2].x, holes[j][1].x, holes[j][2].x), span(holes[i][1].y, holes[i][2].y, holes[j][1].y, holes[j][2].y)) >= min_wall
      || span(holes[i][1].x, holes[i][2].x, holes[j][1].x, holes[j][2].x) < 0 && span(holes[i][1].y, holes[i][2].y, holes[j][1].y, holes[j][2].y) < 0,
    str("CASE CHECK: less than ", min_wall, " mm of back face is left between ", holes[i][0], " and ", holes[j][0], "."));
for (h = holes)
  assert(h[1].x >= 0 && h[1].y >= 0 && h[2].x <= Win && h[2].y <= Hin, str("CASE CHECK: ", h[0], " runs into a wall."));

echo(str("SIZE: ", r1(W), " x ", r1(H), " x ", r1(T), " mm, and the knob's shaft stands ", r1(knob_proud), " mm out of the back face."));
echo(str("THICKNESS is set by ", sets_depth, "; the deck lies ", r1(deck_d), " mm behind the back face."));
echo(str("WIDTH is set by ", sets_width, "."));
echo(str("HEIGHT is set by ", sets_height, "."));
echo(str("FOLLOWS: the knob's block is ", r1(knob_boss), " mm tall, the pad under the sensor ", r1(sensor_lift), " mm, the settings button is at u = ", r1(set_u), ", the board's USB socket at v = ", r1((board_v0 + board_v1) / 2), "."));

// ---------------------------------------------------------------------------
// 4. THE PRINTED PARTS
// ---------------------------------------------------------------------------
// The model's own axes are those of ../lightmeat.scad: z = 0 is the outside of
// the front face and z = T the outside of the back face; looking at the back
// face, x runs to the right and y up.

// A flat shape, given in x and y, made solid between two depths.
module between(d0, d1) {
  translate([0, 0, T - back_t - d1]) linear_extrude(d1 - d0) children();
}
module inside() { translate([wall, wall]) children(); }   // from (u, v) to (x, y)
module outline() { offset(corner_r) offset(-corner_r) square([W, H]); }
module cavity() { inside() offset(corner_r - wall) offset(-(corner_r - wall)) square([Win, Hin]); }
module rect(u0, v0, u1, v1) { inside() translate([u0, v0]) square([u1 - u0, v1 - v0]); }
module disc(u, v, dia) { inside() translate([u, v]) circle(d = dia); }

// A slab of the case's outline with its outer edge chamfered. `outer` is the
// depth of the face that shows.
module face_slab(d_in, d_out) {
  s = d_out > d_in ? 1 : -1;
  hull() {
    between(min(d_in, d_out - s * edge), max(d_in, d_out - s * edge)) outline();
    between(min(d_out - s * 0.01, d_out), max(d_out - s * 0.01, d_out)) offset(delta = -edge) outline();
  }
}

module lip_pieces(grow = 0) {
  for (l = lips) rect(l[1] - grow, l[2] - grow, l[3] + grow, l[4] + grow);
}

// The back face and the four walls, and everything that stands on the back face.
module tub() {
  difference() {
    union() {
      difference() {
        union() {
          face_slab(0, -back_t);
          between(0, D) outline();
        }
        between(0, D + 1) cavity();
      }
      // The knob's body sits on a block, between two cheeks that stop it turning.
      between(0, knob_boss) rect(knob_u - knob_body.x / 2 - fit - rail, knob_v0, Win + 0.5, knob_v1);
      between(knob_boss, knob_boss + 2) rect(knob_u - knob_body.x / 2 - fit - rail, knob_v0, knob_u - knob_body.x / 2 - fit, knob_v1);
      for (p = posts) between(0, D) disc(p.x, p.y, post_d);
      for (r = rests) between(0, deck_d) disc(r.x, r.y, 3);
      // Stops at each end of the power switch.
      for (u = [sw_u0 - fit - rail, sw_u1 + fit])
        between(0, switch_body.y) rect(u, Hin - switch_body.z, u + rail, Hin + 0.5);
      foot_rail();
    }
    // The screen: a window, and behind it a pocket that locates the glass.
    between(-back_t - 1, 1) rect(view_u0, view_v0, view_u0 + screen_view.x, view_v0 + screen_view.y);
    between(-(screen_glass.z + 0.1), 1)
      rect(holes[0][1].x, holes[0][1].y, holes[0][2].x, holes[0][2].y);
    between(-back_t - 1, knob_boss + 0.01) disc(knob_u, knob_v, knob_bush.x + 0.3);
    between(-back_t - 1, 0.01) disc(read_u, button_v, read_cap_d + 0.4);
    between(-back_t - 1, 0.01) disc(set_u, button_v, set_cap_d + 0.4);
    for (p = posts) between(D - 7, D + 1) disc(p.x, p.y, pilot_d);
    // A groove the cover's lip snaps into.
    between(D - lip_h - 0.1, D - lip_h + 0.9) lip_pieces(0.35);
    switch_opening();
    usb_opening();
  }
}

// The power switch's lever comes through the top wall, in a recess so that it
// ends level with the edge and cannot be knocked.
module switch_opening() {
  slot = [switch_lever.x + switch_travel + 0.6, switch_lever.y + 0.5];
  mid_u = (sw_u0 + sw_u1) / 2;
  mid_z = T - back_t - switch_body.y / 2;
  translate([wall + mid_u, 0, mid_z]) {
    translate([-slot.x / 2, wall + Hin - 1, -slot.y / 2]) cube([slot.x, wall + 2, slot.y]);
    translate([-slot.x / 2 - 2, wall + Hin + switch_skin, -slot.y / 2 - 1.5]) cube([slot.x + 4, wall, slot.y + 3]);
  }
}

// The USB socket, through the right wall. Rounded ends, flat top and bottom.
module usb_opening() {
  open = [usb_shell.x + 2 * 0.4, usb_shell.y + 2 * 0.4];
  mid_v = (board_v0 + board_v1) / 2;
  mid_z = T - back_t - (board_d0 + board_pcb.z + usb_shell.y / 2);
  translate([wall + Win - 1, wall + mid_v, mid_z]) rotate([0, 90, 0]) linear_extrude(wall + 2)
    offset(open.y / 2 - 0.01) square([0.02, open.x - open.y], center = true);
}

// The shoe foot slides sideways onto this rail under the bottom wall, so that
// pushing the meter into a flash shoe, or pulling it out, cannot shift it.
rail_h = 2.4;
module dovetail(grow = 0) {
  polygon([[-2.4 - grow, 0.01], [2.4 + grow, 0.01], [2.4 + rail_h + grow, -rail_h - grow], [-2.4 - rail_h - grow, -rail_h - grow]]);
}
module foot_rail() {
  translate([W / 2 - 14, 0, T / 2]) rotate([90, 0, 90]) linear_extrude(28) rotate(-90) dovetail();
}

// The plate across the middle. It backs the two buttons, holds the screen in
// its pocket through a foam pad, and carries the cell, the board and the sensor.
module deck() {
  difference() {
    union() {
      between(deck_d, front_d) offset(delta = -fit) cavity();
      // The rib that parts the cell from the sensor, and the stop at the cell's end.
      between(front_d, front_d + 2.5) rect(cell_u0, sens_v1 + fit, cell_u1, sens_v1 + fit + rail);
      between(front_d, front_d + 2.5) rect(cell_u1 + fit, cell_v0, cell_u1 + fit + rail, cell_v0 + 8);
      // The sensor board: a stop at its free end, and a pad if it needs lifting.
      between(front_d, sensor_d0 + sensor_pcb.z) rect(sens_u1 + fit, sens_v0 + 1, sens_u1 + fit + rail, sens_v0 + 4);
      if (sensor_lift > 0.01) between(front_d, sensor_d0) rect(sens_u0, sens_v0, sens_u1, sens_v1);
      // The board: two strips it lies on, and a rail on each side and at its end.
      for (u = [board_u0 + 3, Win - 6]) between(front_d, board_d0) rect(u, board_v0, u + 2, board_v1);
      between(front_d, board_d0 + board_pcb.z) {
        rect(board_u0 + 2, board_v0 - fit - rail, Win - 3, board_v0 - fit);
        rect(board_u0 + 2, board_v1 + fit, Win - 3, board_v1 + fit + rail);
        rect(board_u0 - fit - rail, (board_v0 + board_v1) / 2 - 3, board_u0 - fit, (board_v0 + board_v1) / 2 + 3);
      }
    }
    // Cut away round the knob, which is also where the wires come up.
    between(deck_d - 1, D) rect(knob_u - knob_body.x / 2 - fit - rail - gap, knob_v0 - gap, Win + 1, Hin + 1);
    for (p = posts) between(deck_d - 1, D) disc(p.x, p.y, post_d + 2 * gap);
  }
}

// The front face. Its lip is in pieces, each where nothing is in its way.
module cover() {
  difference() {
    union() {
      face_slab(D, D + cover_t);
      between(D - lip_h, D) lip_pieces();
      // A small bead on the lip, to snap into the tub's groove.
      between(D - lip_h, D - lip_h + 0.6) difference() {
        lip_pieces(0.3);
        cavity_shrunk();
      }
      between(D - knob_pad, D) disc(knob_u, knob_v, 8);
      between(front_d, D) disc(leg.x, leg.y, 3);
    }
    between(D - 1, D + cover_t + 1) disc(tube_u, tube_v, tube_d + 2 * fit);
    for (p = posts) {
      between(D - 1, D + cover_t + 1) disc(p.x, p.y, clear_d);
      translate([wall + p.x, wall + p.y, -0.01]) cylinder(d1 = head_d, d2 = clear_d, h = 1.2);
    }
  }
}
// Everything inside the lip's inner faces, so that the bead only grows outwards.
module cavity_shrunk() { offset(delta = -fit - rail) cavity(); }

// The tube: a plug with a flange that stops it at the front face, grooved
// inside as in ../lightmeat.scad. It ends on the sensor.
module tube() {
  grooves = floor(tube_len / 1.2);
  pitch = tube_len / grooves;
  translate([wall + tube_u, wall + tube_v, -flange_t]) rotate_extrude() difference() {
    union() {
      square([flange_d / 2, flange_t]);
      square([tube_d / 2, tube_len]);
    }
    translate([0, -1]) square([tube_bore_d / 2, tube_len + 2]);
    for (i = [0 : grooves - 1])
      translate([tube_bore_d / 2, i * pitch])
        polygon([[-0.01, 0.1], [tube_groove, pitch / 2], [-0.01, pitch - 0.1]]);
  }
}

// The shoe foot: the flash shoe's profile, and a slot for the tub's rail.
foot_pad = rail_h + 2.6;
module foot() {
  translate([W / 2, 0, T / 2]) difference() {
    translate([0, 0, -shoe_len / 2]) linear_extrude(shoe_len) {
      translate([-12, -foot_pad]) square([24, foot_pad - fit]);
      translate([-shoe_neck_w / 2, -foot_pad - shoe_neck_h]) square([shoe_neck_w, shoe_neck_h + 0.01]);
      translate([-shoe_w / 2, -foot_pad - shoe_neck_h - shoe_t]) square([shoe_w, shoe_t + 0.01]);
    }
    translate([-13, 0, 0]) rotate([90, 0, 90]) linear_extrude(26) rotate(-90) dovetail(fit);
  }
}

// A button's cap: a rim that stays behind the back face, and a socket for the
// switch's stem.
module button_cap(u, dia, proud) {
  difference() {
    union() {
      between(0, cap_flange) disc(u, button_v, dia + 2 * cap_flange);
      between(-back_t - proud, 0) disc(u, button_v, dia);
    }
    between(cap_flange - cap_socket, cap_flange + 0.01) disc(u, button_v, button_stem_d + 0.2);
  }
}
module read_cap() { button_cap(read_u, read_cap_d, read_cap_proud); }
module set_cap() { button_cap(set_u, set_cap_d, set_cap_proud); }

// The knob's cap: a low disc with a skirt, pushed onto the 6 mm shaft's flat.
module knob_cap() {
  top = -back_t - knob_proud - 1.2;    // the cap's top, as a depth
  difference() {
    between(top, -back_t - 1.5) disc(knob_u, knob_v, knob_cap_d);
    between(top + 1.2, 0) intersection() {
      disc(knob_u, knob_v, knob_shaft.x + 0.2);
      rect(knob_u - 4, knob_v - 4, knob_u + 4, knob_v + knob_shaft.x / 2 - 1.5 + 0.1);
    }
  }
}

// One small print to find the fits before the case is printed: the tube's hole
// at three clearances, the knob's hole, and a button's hole.
module fit_test() {
  difference() {
    cube([46, 16, cover_t]);
    for (i = [0 : 2]) translate([7 + i * 11, 8, -1]) cylinder(d = tube_d + 2 * (0.05 + i * 0.1), h = cover_t + 2);
    translate([38.5, 4.5, -1]) cylinder(d = knob_bush.x + 0.3, h = cover_t + 2);
    translate([38.5, 12, -1]) cylinder(d = set_cap_d + 0.4, h = cover_t + 2);
  }
}

// The bought parts, as plain blocks, for the pictures.
module bought_parts(back = true, front = true) {
  for (i = [0 : len(bought) - 1])
    if ((i < 5 && back) || (i >= 5 && front))
      between(bought[i][1].z, bought[i][2].z) rect(bought[i][1].x, bought[i][1].y, bought[i][2].x, bought[i][2].y);
  if (back) between(-back_t - knob_proud, knob_boss) disc(knob_u, knob_v, knob_shaft.x);
  if (front) translate([wall + Win, wall + (board_v0 + board_v1) / 2 - usb_shell.x / 2, T - back_t - board_d0 - board_pcb.z - usb_shell.y])
    cube([usb_past_edge, usb_shell.x, usb_shell.y]);
}

// Single parts come out the way up they should be printed.
if (part == "tub") translate([0, H, T]) rotate([180, 0, 0]) tub();
else if (part == "deck") translate([0, H, T - back_t - deck_d]) rotate([180, 0, 0]) deck();
else if (part == "cover") cover();
else if (part == "tube") translate([0, 0, flange_t]) tube();
else if (part == "foot") translate([0, 0, shoe_len / 2 - T / 2]) foot();
else if (part == "knob_cap") translate([0, H, T + knob_proud + 1.2]) rotate([180, 0, 0]) knob_cap();
else if (part == "read_cap") translate([0, 0, -(T - back_t - cap_flange)]) read_cap();
else if (part == "set_cap") translate([0, 0, -(T - back_t - cap_flange)]) set_cap();
else if (part == "fit_test") fit_test();
else if (part == "closed") {
  color(tub_colour) tub();
  color(cover_colour) cover();
  color(tube_colour) tube();
  color(foot_colour) foot();
  color(bone) knob_cap();
  color(pink) read_cap();
  color(tube_colour) set_cap();
}
else if (part == "inside") {
  // The tub from the front with the cover off: the deck and what lies on it.
  color(tub_colour) tub();
  color(deck_colour) deck();
  if (show_bought) color(bought_colour) bought_parts(back = false);
}
else {
  // Pulled apart along the depth, to show the order it goes together in.
  color(bone) translate([0, 0, 14]) knob_cap();
  color(pink) translate([0, 0, 8]) read_cap();
  color(tube_colour) translate([0, 0, 8]) set_cap();
  color(tub_colour) tub();
  if (show_bought) color(bought_colour) translate([0, 0, -18]) bought_parts(front = false);
  color(deck_colour) translate([0, 0, -30]) deck();
  if (show_bought) color(bought_colour) translate([0, 0, -44]) bought_parts(back = false);
  color(cover_colour) translate([0, 0, -62]) cover();
  color(tube_colour) translate([0, 0, -74]) tube();
  color(foot_colour) translate([0, -26, 0]) foot();
}
