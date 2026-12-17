// SPDX-License-Identifier: CERN-OHL-S-2.0

// TRIAL MODEL, AND ONLY A MOCK-UP. This is not the meter's case, nothing here
// has been printed, and nothing here could be: it is drawn to judge its face,
// its size and what lies where, and no further.
//
// The concept is "the pocket": as small as the parts allow, and no wider than
// the screen, so that the screen fills the face. It is drawn round a small
// cell, where the others were drawn round a large one.
//
// The back face is the screen and, under it, the dial, let into the face. The
// two buttons leave the face for the edges: the reading button on the top edge,
// pressed like a shutter's, and the settings button on the left side. The USB
// socket and the power switch are on the right side.
//
// Behind the screen the parts are stacked four deep, where the others stack
// two: the screen, the board, the sensor's board, and the cell beside the tube.
// The sensor is then near the front face, so the tube stands out of it as a
// barrel. Behind the dial there is only the knob.
//
// Not drawn, and so not settled: screws or inserts, the cover's lip, the shoe
// foot, what holds each layer off the next, how the sensor's board is held
// against the tube, and the cell's lead.

part = "assembly";  // assembly | closed | inside
show_bought = true; // draw the bought parts in the pictures
$fn = 64;

include <../../parts/parts.scad>
include <../mock.scad>

dial_d = 13;
well_d = dial_d + 2;   // the hollow in the back face that the dial stands in
dial_out = 6;          // how much of the dial stands out of the back face
edge_box = button_body.x + 2.4;                   // the room a button in an edge takes, along the edge and in depth
switch_reach = switch_body.z + switch_pins;       // how far the power switch reaches in from its wall

// Plan. The knob's row is at the bottom, and the screen's above it.
widths = [["the screen", screen_pcb.x + 2 * gap], ["the knob between the settings button and the power switch", knob_body.x + 2 * (switch_reach + gap)],
          ["the cell beside the tube", tube_d + 0.2 + cell.y + 2 * gap]];
Win = max([for (w = widths) w[1]]);
sets_width = [for (w = widths) if (w[1] == Win) w[0]][0];
row = max(knob_body.y + 2 * gap, well_d + 1.2 + gap);   // the knob's row: the hollow is against the bottom wall, and has a wall of its own under the screen
heights = [["the screen above the knob", screen_pcb.y + 2 * gap], ["the cell above the knob", cell.x + 2 * gap]];
above = max([for (h = heights) h[1]]);           // the room above the knob's row
sets_height = [for (h = heights) if (h[1] == above) h[0]][0];
Hin = row + above;
W = Win + 2 * wall;
H = Hin + 2 * wall;
corner_r = 5;
module outline() { offset(corner_r) offset(-corner_r) square([W, H]); }

// Depth, behind the screen: each layer lies on the one before.
d_scr = screen_pcb.z + screen_back;
d_brd0 = d_scr + foam + board_lift;
d_brd1 = d_brd0 + board_h;
d_sen0 = d_brd1 + gap;
d_sen1 = d_sen0 + sensor_pcb.z;
d_cell0 = d_sen1 + gap;
D = d_cell0 + cell.z + foam;
T = back_t + D + cover_t;

tube_d0 = d_sen1 + sensor_chip.z;                 // the tube starts on the sensor
barrel_proud = tube_len - cover_t - (D - tube_d0);
knob_proud = dial_out - 1.2;                      // what is left of the knob's shaft outside
knob_sink = knob_shaft.y - back_t - knob_proud;   // so the knob is let this far into the back face

dial_at = [Win / 2, max(well_d / 2, knob_body.y / 2 + gap)];
glass_at = [Win / 2, Hin - gap - screen_pcb.y / 2 + screen_glass_up];
tube_at = [tube_d / 2 + 0.2, row + (Hin - row) / 2];          // against the left wall, half way up the screen
read_u = Win - gap - edge_box / 2;                // the reading button, at the right of the top edge
read_d = d_scr + foam + edge_box / 2;
set_v = dial_at.y;                                // the settings button, in the left side beside the knob
set_d = knob_sink + 1.2 + edge_box / 2;
sw_d = knob_sink + 1.2;                           // the power switch, in the right side, behind the dial's hollow
usb_v = row + gap + board_pcb.y / 2;              // the USB socket, in the right side

behind_face = [
  box("the screen", Win / 2 - screen_pcb.x / 2, Hin - gap - screen_pcb.y, 0, Win / 2 + screen_pcb.x / 2, Hin - gap, d_scr),
  box("the reading button", read_u - edge_box / 2, Hin - button_stack, read_d - edge_box / 2, read_u + edge_box / 2, Hin, read_d + edge_box / 2),
  box("the settings button", 0, set_v - edge_box / 2, set_d - edge_box / 2, button_stack, set_v + edge_box / 2, set_d + edge_box / 2),
  box("the power switch", Win - switch_reach, dial_at.y - switch_body.x / 2, sw_d, Win, dial_at.y + switch_body.x / 2, sw_d + switch_body.y),
  round_box("the knob", dial_at.x, dial_at.y, knob_body.x, knob_sink, knob_sink + knob_stack)
];
the_board = box("the board", Win - board_pcb.x, row + gap, d_brd0, Win, row + gap + board_pcb.y, d_brd1);
the_sensor = box("the sensor's board", tube_at.x - sensor_chip_in, tube_at.y - sensor_pcb.x / 2, d_sen0,
                 tube_at.x - sensor_chip_in + sensor_pcb.y, tube_at.y + sensor_pcb.x / 2, d_sen1);
the_cell = box("the cell", Win - gap - cell.y, row + gap, d_cell0, Win - gap, row + gap + cell.x, d_cell0 + cell.z);
the_well = round_box("the dial's hollow", dial_at.x, dial_at.y, well_d, 0, knob_sink);
the_tube = round_box("the tube", tube_at.x, tube_at.y, tube_d, d_sen1, D);
checks(concat(behind_face, [the_board, the_sensor, the_cell, the_well, the_tube]));
assert(barrel_proud >= 0, "CASE CHECK: the tube is too short to reach the front face from where the sensor lies.");
assert(knob_sink >= 0, "CASE CHECK: the dial is set to stand further out than the knob's shaft is long.");

echo(str("SIZE: ", r1(W), " x ", r1(H), " x ", r1(T), " mm. The dial stands ", r1(dial_out), " mm out of the back face, and the barrel ", r1(barrel_proud), " mm out of the front face."));
echo(str("THICKNESS is set by the stack behind the screen: the screen, the board, the sensor's board and the cell, ", r1(D), " mm in all."));
echo(str("WIDTH is set by ", sets_width, "."));
echo(str("HEIGHT is set by ", sets_height, "."));
echo(str("FOLLOWS: ", r1(D - knob_sink - knob_stack), " mm is left behind the knob."));

function z_of(d) = T - back_t - d;                // a depth, as a height in the drawing
module tub() {
  usb_d0 = d_brd0 + board_pcb.z;
  difference() {
    union() {
      tub_blank();
      between(0, knob_sink + 1.2) disc(dial_at.x, dial_at.y, well_d + 2.4);   // the hollow's own wall and floor
    }
    between(-back_t - 1, knob_sink) disc(dial_at.x, dial_at.y, well_d);
    between(0, knob_sink + 2) disc(dial_at.x, dial_at.y, knob_bush.x + 0.3);
    screen_window(glass_at);
    // The reading button's hole in the top edge, and the settings button's in the left side.
    translate([wall + read_u, H - wall - 1, z_of(read_d)]) rotate([-90, 0, 0]) cylinder(d = 7.4, h = wall + 2);
    translate([-1, wall + set_v, z_of(set_d)]) rotate([0, 90, 0]) cylinder(d = 5.4, h = wall + 2);
    // The USB socket's opening and the power switch's slot, in the right side.
    translate([W - wall - 1, wall + usb_v - usb_shell.x / 2 - gap, z_of(usb_d0 + usb_shell.y + 0.3)])
      cube([wall + 2, usb_shell.x + 2 * gap, usb_shell.y + 0.6]);
    translate([W - wall - 1, wall + dial_at.y - 2.6, z_of(sw_d + switch_body.y / 2 + 1.3)]) cube([wall + 2, 5.2, 2.6]);
  }
}
module cover() {
  difference() {
    cover_blank();
    between(D - 1, D + cover_t + 1) disc(tube_at.x, tube_at.y, tube_d);
  }
}
module front_parts() { barrel(tube_at.x, tube_at.y, tube_d0, barrel_proud); }
module back_parts() {
  color(bone) translate([wall + dial_at.x, wall + dial_at.y, z_of(knob_sink - 0.8)]) dial(dial_d, knob_sink - 0.8 + back_t + dial_out);
  screen_glass_block(glass_at);
}
module edge_parts() {
  color(pink) translate([wall + read_u, H - 0.5, z_of(read_d)]) rotate([-90, 0, 0]) dial(7, 1.7);
  color(tube_colour) translate([0.5, wall + set_v, z_of(set_d)]) rotate([0, -90, 0]) dial(5, 1.3);
}
module layer(solids) { for (s = solids) solid(s); }
module knob_shaft_block() { between(-back_t - knob_proud, knob_sink) disc(dial_at.x, dial_at.y, knob_shaft.x); }
module sensor_block() {
  solid(the_sensor);
  between(d_sen1, tube_d0) rect(tube_at.x - sensor_chip.y / 2, tube_at.y - sensor_chip.x / 2, tube_at.x + sensor_chip.y / 2, tube_at.y + sensor_chip.x / 2);
}

if (part == "closed") {
  color(tub_colour) tub();
  color(cover_colour) cover();
  front_parts();
  back_parts();
  edge_parts();
}
else if (part == "inside") {
  // The tub from the front with the cover off: the cell beside the tube, over the sensor's board and the board.
  color(tub_colour) tub();
  if (show_bought) color(bought_colour) { layer(behind_face); solid(the_board); sensor_block(); solid(the_cell); }
}
else {
  // Pulled apart along the depth, to show the order it goes together in.
  translate([0, 0, 12]) back_parts();
  translate([0, 12, 0]) edge_parts();
  color(tub_colour) tub();
  if (show_bought) color(bought_colour) {
    translate([0, 0, -22]) { layer(behind_face); knob_shaft_block(); }
    translate([0, 0, -34]) solid(the_board);
    translate([0, 0, -44]) sensor_block();
    translate([0, 0, -54]) solid(the_cell);
  }
  color(cover_colour) translate([0, 0, -68]) cover();
  translate([0, 0, -80]) front_parts();
}
