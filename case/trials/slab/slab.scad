// SPDX-License-Identifier: CERN-OHL-S-2.0

// TRIAL MODEL, AND ONLY A MOCK-UP. This is not the meter's case, nothing here
// has been printed, and unlike ../deck/deck.scad nothing here could be: it is
// drawn far enough to judge its size and what lies where, and no further.
//
// The concept is "the slab": the cell lies flat in a layer of its own, under
// the front face, over everything but the tube. In the deck the cell shares
// its layer with the board and the sensor, and with a large cell that layer
// sets the case's width and height. Here everything else lies behind the back
// face, under a plate (the deck), in a layer as deep as the knob: the screen,
// the board beside it, the knob and the buttons at the right. The sensor's
// board lies over the screen, and the tube stands on it in a strip at the left
// that the cell and the deck leave clear.
//
// The steps are the deck's: the bought parts, the case's own numbers, where
// things go and the checks on it, and then the drawing. Positions inside the
// case are (u, v, d), as there: u to the right looking at the back face, v
// upwards, d the depth from the inside of the back face.
//
// Not drawn, and so not settled: screws or inserts, the cover's lip, the shoe
// foot, how the sensor's board is held against the tube, the screen's pocket,
// and the lead and plug of the cell.

part = "assembly";  // assembly | closed | inside
show_bought = true; // draw the bought parts in the pictures
$fn = 48;

// ---------------------------------------------------------------------------
// 1. THE BOUGHT PARTS are in ../../parts/parts.scad, which every trial shares.
// ---------------------------------------------------------------------------
include <../../parts/parts.scad>

// ---------------------------------------------------------------------------
// 2. THE CASE'S OWN NUMBERS, which are the deck's
// ---------------------------------------------------------------------------
gap = 0.5;        // room left round a bought part
fit = 0.15;       // room between two printed parts that slide together
foam = 0.5;       // room for a foam pad that stops a part rattling
rail = 1.2;       // a rib that locates a part
wall = 2.0;
back_t = 2.4;     // the back face
cover_t = 2.0;    // the front face
deck_t = 1.2;
corner_r = 4;
board_lift = 1.0; // room under the board for the battery's two joints
tube_d = 8.4;     // the plug's outside
flange_d = 12;
flange_t = 1.0;
cap_flange = 1.0;
cap_socket = 0.4;
read_cap_d = 11;
set_cap_d = 6;
knob_cap_d = 15;
button_v = 10;    // the two buttons' height above the bottom wall

tub_colour = "#3a3735";
deck_colour = "#6b6762";
cover_colour = "#4a4744";
tube_colour = "#1c1a1b";
bone = "#f3efe7";
pink = "#c2335c";
bought_colour = "#8fa3ad";

// ---------------------------------------------------------------------------
// 3. WHERE THINGS GO
// ---------------------------------------------------------------------------

// 3a. Depth. The deck lies on the deepest thing behind the back face, and the
// cell lies on the deck. The tube has the whole depth, less the screen and the
// sensor's board under it.
under = [
  ["the knob's body and terminals", knob_body.z + knob_pins],
  ["the board", board_lift + board_h + gap],
  ["a button", cap_flange - cap_socket + button_h],
  ["the screen", screen_pcb.z + screen_back + foam],
  ["the power switch", switch_body.y + 0.2]
];
deck_d = max([for (l = under) l[1]]);
sets_deck = [for (l = under) if (l[1] == deck_d) l[0]][0];
front_d = deck_d + deck_t;

tube_len = (tube_bore_d / 2) / tan(tube_angle / 2);
tube_in = tube_len - flange_t - cover_t;   // how much of the tube is inside the case
sensor_stack = sensor_pcb.z + sensor_chip.z + tube_in;

columns = [
  ["the cell on the deck", front_d + cell.z + foam],
  ["the tube and the sensor's board over the screen", under[3][1] + sensor_stack]
];
D = max([for (c = columns) c[1]]);
sets_depth = [for (c = columns) if (c[1] == D) c[0]][0];
T = back_t + D + cover_t;

sensor_d0 = D - sensor_stack;              // the sensor's board hangs under the tube's end
knob_proud = knob_shaft.y - back_t;        // the knob sits on the back face itself

// 3b. Plan. From the left: the screen with the tube's strip over its edge, the
// board on end with its USB socket at the top wall, the knob's column.
strip = tube_d + 2 * gap;
scr_u0 = gap;
scr_v0 = gap;
scr_u1 = scr_u0 + screen_pcb.x;
scr_v1 = scr_v0 + screen_pcb.y;
glass_u = scr_u0 + screen_pcb.x / 2;
glass_v = scr_v0 + screen_pcb.y / 2 + screen_glass_up;

tube_u = gap + tube_d / 2;
tube_v = (scr_v0 + scr_v1) / 2;
// The sensor's board stands on end, the edge the sensor is at along the left wall.
sens_u0 = tube_u - sensor_chip_in;
sens_u1 = sens_u0 + sensor_pcb.y;
sens_v0 = tube_v - sensor_pcb.x / 2;
sens_v1 = sens_v0 + sensor_pcb.x;

brd_u0 = scr_u1 + gap;
brd_u1 = brd_u0 + board_pcb.y;
set_box = set_cap_d + 2 * cap_flange + 0.4;
read_box = read_cap_d + 2 * cap_flange + 0.4;
knob_col_w = knob_body.x + fit + rail + gap;

widths = [
  ["the screen, the board and the knob side by side", brd_u1 + gap + knob_col_w],
  ["the cell beside the tube", strip + cell.x + gap]
];
Win = max([for (w = widths) w[1]]);
sets_width = [for (w = widths) if (w[1] == Win) w[0]][0];

set_u = (brd_u0 + brd_u1) / 2;             // the settings button, under the board
knob_u = Win - fit - knob_body.x / 2;
read_u = knob_u;                           // the reading button, under the knob
knob_v0 = button_v + read_box / 2 + gap;
knob_v1 = knob_v0 + knob_body.y;
knob_v = (knob_v0 + knob_v1) / 2;

heights = [
  ["the power switch above the screen", scr_v1 + gap + switch_pins + switch_body.z],
  ["the board above the settings button", button_v + set_box / 2 + gap + board_pcb.x],
  ["the knob above the reading button", knob_v1 + gap],
  ["the cell", cell.y + 2 * gap]
];
Hin = max([for (h = heights) h[1]]);
sets_height = [for (h = heights) if (h[1] == Hin) h[0]][0];

W = Win + 2 * wall;
H = Hin + 2 * wall;

brd_v0 = Hin - board_pcb.x;                // the board's USB end is at the top wall
cell_u0 = Win - gap - cell.x;              // the cell is against the right wall, clear of the tube
cell_v0 = (Hin - cell.y) / 2;
sw_u0 = scr_u0 + (screen_pcb.x - switch_body.x) / 2;   // the power switch, in the top wall over the screen
sw_u1 = sw_u0 + switch_body.x;

// 3c. Every solid thing inside, as a named box [name, [u, v, d] low, [u, v, d] high].
function box(name, u0, v0, d0, u1, v1, d1) = [name, [u0, v0, d0], [u1, v1, d1]];
function round_box(name, u, v, dia, d0, d1) = box(name, u - dia / 2, v - dia / 2, d0, u + dia / 2, v + dia / 2, d1);

under_deck = [
  box("the screen", scr_u0, scr_v0, 0, scr_u1, scr_v1, screen_pcb.z + screen_back),
  round_box("the reading button", read_u, button_v, read_box, 0, under[2][1]),
  round_box("the settings button", set_u, button_v, set_box, 0, under[2][1]),
  box("the power switch", sw_u0, Hin - switch_body.z - switch_pins, 0, sw_u1, Hin, switch_body.y),
  box("the knob", knob_u - knob_body.x / 2, knob_v0, 0, knob_u + knob_body.x / 2, knob_v1, knob_body.z + knob_pins),
  box("the board", brd_u0, brd_v0, board_lift, brd_u1, Hin, board_lift + board_h),
  box("the sensor's board", sens_u0, sens_v0, sensor_d0, sens_u1, sens_v1, sensor_d0 + sensor_pcb.z)
];
the_cell = box("the cell", cell_u0, cell_v0, front_d, cell_u0 + cell.x, cell_v0 + cell.y, front_d + cell.z);
the_deck = box("the deck", strip, 0, deck_d, Win, Hin, front_d);
the_tube = round_box("the tube", tube_u, tube_v, tube_d, sensor_d0 + sensor_pcb.z, D);
solids = concat(under_deck, [the_cell, the_deck, the_tube]);

// 3d. The checks. Each stops the build with a sentence that says what is wrong.
function r1(x) = round(x * 10) / 10;
function span(a0, a1, b0, b1) = min(a1, b1) - max(a0, b0);
function clash(a, b) = min(span(a[1].x, a[2].x, b[1].x, b[2].x), span(a[1].y, a[2].y, b[1].y, b[2].y), span(a[1].z, a[2].z, b[1].z, b[2].z));

for (i = [0 : len(solids) - 2], j = [i + 1 : len(solids) - 1])
  assert(clash(solids[i], solids[j]) < 0.01,
    str("CASE CHECK: ", solids[i][0], " and ", solids[j][0], " are in the same place, by ", r1(clash(solids[i], solids[j])), " mm. Move one of them in step 3b."));
for (s = solids)
  assert(s[1].x > -0.01 && s[1].y > -0.01 && s[1].z > -0.01 && s[2].x < Win + 0.01 && s[2].y < Hin + 0.01 && s[2].z < D + 0.01,
    str("CASE CHECK: ", s[0], " does not fit inside the case, which is ", r1(Win), " x ", r1(Hin), " x ", r1(D), " mm inside."));
assert(knob_proud >= 4, str("CASE CHECK: only ", r1(knob_proud), " mm of the knob's shaft stands out of the back face, too little for a cap to grip."));

echo(str("SIZE: ", r1(W), " x ", r1(H), " x ", r1(T), " mm, and the knob's shaft stands ", r1(knob_proud), " mm out of the back face."));
echo(str("THICKNESS is set by ", sets_depth, "; the deck lies ", r1(deck_d), " mm behind the back face, on ", sets_deck, "."));
echo(str("WIDTH is set by ", sets_width, "."));
echo(str("HEIGHT is set by ", sets_height, "."));
echo(str("FOLLOWS: the sensor's board lies ", r1(sensor_d0 - screen_pcb.z - screen_back), " mm over the screen's back and ", r1(deck_d - sensor_d0 - sensor_pcb.z), " mm under the deck, and ", r1(D - the_cell[2].z), " mm is left over the cell."));

// ---------------------------------------------------------------------------
// 4. THE DRAWING. The axes are those of ../deck/deck.scad: z = 0 is the outside
// of the front face and z = T the outside of the back face.
// ---------------------------------------------------------------------------
module between(d0, d1) {
  translate([0, 0, T - back_t - d1]) linear_extrude(d1 - d0) children();
}
module inside() { translate([wall, wall]) children(); }   // from (u, v) to (x, y)
module outline() { offset(corner_r) offset(-corner_r) square([W, H]); }
module cavity() { inside() offset(corner_r - wall) offset(-(corner_r - wall)) square([Win, Hin]); }
module rect(u0, v0, u1, v1) { inside() translate([u0, v0]) square([u1 - u0, v1 - v0]); }
module disc(u, v, dia) { inside() translate([u, v]) circle(d = dia); }
module solid(s) { between(s[1].z, s[2].z) rect(s[1].x, s[1].y, s[2].x, s[2].y); }

// The back face and the four walls, with their openings.
module tub() {
  usb_d0 = board_lift + board_pcb.z;
  difference() {
    between(-back_t, D) outline();
    between(0, D + 1) cavity();
    between(-back_t - 1, 1) rect(glass_u - screen_view.x / 2, glass_v + screen_view_up - screen_view.y / 2,
                                 glass_u + screen_view.x / 2, glass_v + screen_view_up + screen_view.y / 2);
    between(-back_t - 1, 1) disc(knob_u, knob_v, knob_bush.x + 0.3);
    between(-back_t - 1, 1) disc(read_u, button_v, read_cap_d + 0.4);
    between(-back_t - 1, 1) disc(set_u, button_v, set_cap_d + 0.4);
    between(usb_d0 - 0.3, usb_d0 + usb_shell.y + 0.3)
      rect(set_u - usb_shell.x / 2 - gap, Hin - 1, set_u + usb_shell.x / 2 + gap, Hin + wall + 1);
    between(switch_body.y / 2 - 1.3, switch_body.y / 2 + 1.3)
      rect((sw_u0 + sw_u1) / 2 - 2.6, Hin - 1, (sw_u0 + sw_u1) / 2 + 2.6, Hin + wall + 1);
  }
}

// The plate the cell lies on, with a rest behind each button.
module deck() {
  between(deck_d, front_d) rect(strip, fit, Win - fit, Hin - fit);
  for (u = [read_u, set_u]) between(under[2][1], deck_d) disc(u, button_v, 4);
}

module cover() {
  difference() {
    between(D, D + cover_t) outline();
    between(D - 1, D + cover_t + 1) disc(tube_u, tube_v, tube_d);
  }
}

module tube() {
  difference() {
    union() {
      between(the_tube[1].z + sensor_chip.z, D + cover_t) disc(tube_u, tube_v, tube_d);
      between(D + cover_t, D + cover_t + flange_t) disc(tube_u, tube_v, flange_d);
    }
    between(0, D + cover_t + flange_t + 1) disc(tube_u, tube_v, tube_bore_d);
  }
}

module caps() {
  color(bone) between(-back_t - knob_proud - 1.2, -back_t - 1.5) disc(knob_u, knob_v, knob_cap_d);
  color(pink) between(-back_t - 1.2, 0) disc(read_u, button_v, read_cap_d);
  color(tube_colour) between(-back_t, 0) disc(set_u, button_v, set_cap_d);
}

// The bought parts, as plain blocks, for the pictures.
module behind_the_back_face() {
  for (s = under_deck) solid(s);
  between(-back_t - knob_proud, 0) disc(knob_u, knob_v, knob_shaft.x);
  between(the_tube[1].z, the_tube[1].z + sensor_chip.z)   // the sensor itself
    rect(tube_u - sensor_chip.y / 2, tube_v - sensor_chip.x / 2, tube_u + sensor_chip.y / 2, tube_v + sensor_chip.x / 2);
}

if (part == "closed") {
  color(tub_colour) tub();
  color(cover_colour) cover();
  color(tube_colour) tube();
  caps();
  if (show_bought) color(bought_colour) solid(under_deck[0]);   // the screen, in its window
}
else if (part == "inside") {
  // The tub from the front with the cover off: the cell on the deck, and the tube's strip.
  color(tub_colour) tub();
  color(deck_colour) deck();
  if (show_bought) color(bought_colour) { solid(the_cell); behind_the_back_face(); }
}
else {
  // Pulled apart along the depth, to show the order it goes together in.
  translate([0, 0, 10]) caps();
  color(tub_colour) tub();
  if (show_bought) color(bought_colour) translate([0, 0, -18]) behind_the_back_face();
  color(deck_colour) translate([0, 0, -34]) deck();
  if (show_bought) color(bought_colour) translate([0, 0, -46]) solid(the_cell);
  color(cover_colour) translate([0, 0, -62]) cover();
  color(tube_colour) translate([0, 0, -74]) tube();
}
