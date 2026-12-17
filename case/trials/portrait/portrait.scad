// SPDX-License-Identifier: CERN-OHL-S-2.0

// TRIAL MODEL, AND ONLY A MOCK-UP. This is not the meter's case, nothing here
// has been printed, and nothing here could be: it is drawn to judge its face,
// its size and what lies where, and no further.
//
// The concept is "the portrait": a tall, narrow meter for the hand. Its back
// face was laid out first, on one centre line: the screen at the top, the two
// buttons under it, and at the bottom, under the thumb, a wide dial let into
// the face. The parts were then packed behind that. The cell lies flat under
// the front face, over the screen, the board and the buttons, and stops short
// of the dial, which has the whole depth to sink into. The tube is a short
// barrel at the top of the front face.
//
// ../bar/bar.scad is this model with `landscape` true: the same packing along
// the same line, laid on its side.
//
// Not drawn, and so not settled: screws or inserts, the cover's lip, the shoe
// foot, how the sensor's board is held against the tube, and the cell's lead.

part = "assembly";  // assembly | closed | inside
show_bought = true; // draw the bought parts in the pictures
landscape = false;
$fn = 64;

include <../../parts/parts.scad>
include <../mock.scad>

// This layout was drawn round the 1100 mAh cell that was ordered first, and
// leans on its size for the room it gives the power switch, so it keeps that
// cell whatever ../../parts/parts.scad has now.
cell = [48.0, 30.0, 7.0];

dial_d = 15;
well_d = dial_d + 2;   // the hollow in the back face that the dial stands in
space = 3;             // the face left between one control and the next

// Depth. The cell lies on a plate over the deepest thing behind the back face.
under = [["the board", board_stack], ["a button", button_stack], ["the screen", screen_stack], ["the power switch", switch_stack]];
under_d = max([for (l = under) l[1]]);
sets_under = [for (l = under) if (l[1] == under_d) l[0]][0];
front_d = under_d + deck_t;
D = front_d + cell.z + foam;
T = back_t + D + cover_t;

knob_sink = D - knob_stack - gap;                 // how far the knob is let into the back face
knob_proud = knob_shaft.y - back_t - knob_sink;   // what is left of its shaft outside
sensor_d0 = under_d - sensor_pcb.z - 0.3;         // the sensor's board lies just under the plate
tube_in = D - sensor_d0 - sensor_pcb.z - sensor_chip.z;
barrel_proud = tube_len - cover_t - tube_in;      // so this much of the tube stands out of the front face

// Plan, along one line. `a` runs along the case from the screen's end, and `c`
// across it. Upright, a runs down the back face; on its side, to the right.
scr = landscape ? [screen_pcb.x, screen_pcb.y] : [screen_pcb.y, screen_pcb.x];   // along, across
strip = tube_d + 2 * gap;                         // the end the tube stands in, clear of the cell
a_scr0 = gap;
a_scr1 = a_scr0 + scr[0];
a_brd0 = a_scr1 + gap;
a_brd1 = a_brd0 + board_pcb.y;
a_btn0 = a_brd1 + gap;
a_btn1 = a_btn0 + read_box;
lengths = [["the screen, the board and the buttons in a line", a_btn1 + space], ["the cell beside the tube", strip + cell.x + 2 * gap]];
a_dial0 = max([for (l = lengths) l[1]]);
sets_length = [for (l = lengths) if (l[1] == a_dial0) l[0]][0];
L = a_dial0 + well_d + 2 * gap;
widths = [["the cell", cell.y + 2 * gap], ["the screen", scr[1] + 2 * gap], ["the board", board_pcb.x + gap], ["the dial", well_d + 2 * gap]];
C = max([for (w = widths) w[1]]);
sets_width = [for (w = widths) if (w[1] == C) w[0]][0];

Win = landscape ? L : C;
Hin = landscape ? C : L;
W = Win + 2 * wall;
H = Hin + 2 * wall;
corner_r = 5;
module outline() { offset(corner_r) offset(-corner_r) square([W, H]); }

function at(a0, c0, a1, c1) = landscape ? [a0, c0, a1, c1] : [c0, L - a1, c1, L - a0];
function pt(a, c) = landscape ? [a, c] : [c, L - a];
function abox(name, a0, c0, d0, a1, c1, d1) = let (r = at(a0, c0, a1, c1)) box(name, r[0], r[1], d0, r[2], r[3], d1);
function around(name, a, c, dia, d0, d1) = let (p = pt(a, c)) round_box(name, p.x, p.y, dia, d0, d1);

pair = read_box + space + set_box;                // the two buttons, side by side across the case
read_at = pt((a_btn0 + a_btn1) / 2, (C - pair) / 2 + read_box / 2);
set_at = pt((a_btn0 + a_btn1) / 2, (C + pair) / 2 - set_box / 2);
dial_at = pt(a_dial0 + gap + well_d / 2, C / 2);
tube_at = pt(gap + tube_d / 2, C / 2);
glass_at = pt((a_scr0 + a_scr1) / 2, C / 2);
a_tube = gap + tube_d / 2;
a_sw = (a_brd0 + a_brd1) / 2;                     // the power switch, in the wall across from the USB socket

behind = [
  abox("the screen", a_scr0, (C - scr[1]) / 2, 0, a_scr1, (C + scr[1]) / 2, screen_pcb.z + screen_back),
  round_box("the reading button", read_at.x, read_at.y, read_box, 0, button_stack),
  round_box("the settings button", set_at.x, set_at.y, set_box, 0, button_stack),
  abox("the power switch", a_sw - switch_body.x / 2, 0, 0, a_sw + switch_body.x / 2, switch_body.z + switch_pins, switch_body.y),
  abox("the board", a_brd0, C - board_pcb.x, board_lift, a_brd1, C, board_lift + board_h),
  abox("the sensor's board", a_tube - sensor_chip_in, (C - sensor_pcb.x) / 2, sensor_d0,
       a_tube - sensor_chip_in + sensor_pcb.y, (C + sensor_pcb.x) / 2, sensor_d0 + sensor_pcb.z),
  round_box("the knob", dial_at.x, dial_at.y, knob_body.x, knob_sink, knob_sink + knob_stack)
];
the_well = round_box("the dial's hollow", dial_at.x, dial_at.y, well_d, 0, knob_sink);
the_cell = abox("the cell", a_dial0 - gap - cell.x, (C - cell.y) / 2, front_d, a_dial0 - gap, (C + cell.y) / 2, front_d + cell.z);
the_deck = abox("the plate", strip, 0, under_d, a_dial0, C, front_d);
the_tube = round_box("the tube", tube_at.x, tube_at.y, tube_d, sensor_d0 + sensor_pcb.z, D);
checks(concat(behind, [the_well, the_cell, the_deck, the_tube]));
assert(knob_proud >= 4, str("CASE CHECK: only ", r1(knob_proud), " mm of the knob's shaft stands out of the back face, too little for a dial to grip."));
assert(barrel_proud >= 0, "CASE CHECK: the tube is too short to reach the front face from where the sensor lies.");

echo(str("SIZE: ", r1(W), " x ", r1(H), " x ", r1(T), " mm. The dial stands ", r1(knob_proud + 1.2), " mm out of the back face, and the barrel ", r1(barrel_proud), " mm out of the front face."));
echo(str("THICKNESS is set by the cell on its plate, which lies ", r1(under_d), " mm behind the back face, on ", sets_under, "."));
echo(str("LENGTH is set by ", sets_length, ", and then the dial."));
echo(str("WIDTH is set by ", sets_width, "."));

module tub() {
  usb_d0 = board_lift + board_pcb.z;
  usb = at((a_brd0 + a_brd1) / 2 - usb_shell.x / 2 - gap, C - 1, (a_brd0 + a_brd1) / 2 + usb_shell.x / 2 + gap, C + wall + 1);
  sw = at(a_sw - 2.6, -wall - 1, a_sw + 2.6, 1);
  difference() {
    union() {
      tub_blank();
      between(0, knob_sink + 1.2) disc(dial_at.x, dial_at.y, well_d + 2.4);   // the hollow's own wall and floor
    }
    between(-back_t - 1, knob_sink) disc(dial_at.x, dial_at.y, well_d);
    between(0, knob_sink + 2) disc(dial_at.x, dial_at.y, knob_bush.x + 0.3);
    screen_window(glass_at);
    button_holes(read_at, set_at);
    between(usb_d0 - 0.3, usb_d0 + usb_shell.y + 0.3) rect(usb[0], usb[1], usb[2], usb[3]);
    between(switch_body.y / 2 - 1.3, switch_body.y / 2 + 1.3) rect(sw[0], sw[1], sw[2], sw[3]);
  }
}
module deck() {
  solid(the_deck);
  for (p = [read_at, set_at]) between(button_stack, under_d) disc(p.x, p.y, 4);   // a rest behind each button
}
module cover() {
  difference() {
    cover_blank();
    between(D - 1, D + cover_t + 1) disc(tube_at.x, tube_at.y, tube_d);
  }
}
module front_parts() { barrel(tube_at.x, tube_at.y, the_tube[1].z + sensor_chip.z, barrel_proud); }
module back_parts() {
  button_caps(read_at, set_at);
  color(bone) translate([wall + dial_at.x, wall + dial_at.y, T - back_t - knob_sink + 0.8])
    dial(dial_d, knob_sink - 0.8 + back_t + knob_proud + 1.2);
  screen_glass_block(glass_at);
}
module bought_behind() {
  for (s = behind) solid(s);
  between(-back_t - knob_proud, knob_sink) disc(dial_at.x, dial_at.y, knob_shaft.x);
}

if (part == "closed") {
  color(tub_colour) tub();
  color(cover_colour) cover();
  front_parts();
  back_parts();
}
else if (part == "inside") {
  // The tub from the front with the cover off: the cell on its plate, the tube's end, and the knob.
  color(tub_colour) tub();
  color(deck_colour) deck();
  if (show_bought) color(bought_colour) { solid(the_cell); bought_behind(); }
}
else {
  // Pulled apart along the depth, to show the order it goes together in.
  translate([0, 0, 12]) back_parts();
  color(tub_colour) tub();
  if (show_bought) color(bought_colour) translate([0, 0, -20]) bought_behind();
  color(deck_colour) translate([0, 0, -36]) deck();
  if (show_bought) color(bought_colour) translate([0, 0, -48]) solid(the_cell);
  color(cover_colour) translate([0, 0, -62]) cover();
  translate([0, 0, -74]) front_parts();
}
