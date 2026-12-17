// SPDX-License-Identifier: CERN-OHL-S-2.0

// TRIAL MODEL, AND ONLY A MOCK-UP. This is not the meter's case, nothing here
// has been printed, and nothing here could be: it is drawn to judge its face,
// its size and what lies where, and no further.
//
// The concept is "the corner": the knob leaves the back face. It stands on the
// top edge as a dial, in a step cut out of the top right corner, as the dial of
// a camera does, turned by a finger and pressed downwards. The back face is
// then the screen at the top left and the two buttons along the bottom. The
// cell lies flat under the front face, over the screen, the board and the
// settings button, with the tube in a strip above it as a short barrel.
//
// Not drawn, and so not settled: screws or inserts, the cover's lip, the shoe
// foot, how the knob is held under its shelf, how the sensor's board is held
// against the tube, and the cell's lead.

part = "assembly";  // assembly | closed | inside
show_bought = true; // draw the bought parts in the pictures
$fn = 64;

include <../../parts/parts.scad>
include <../mock.scad>

// This layout was drawn round the 1100 mAh cell that was ordered first, and
// leans on its size for the room it gives the power switch, so it keeps that
// cell whatever ../../parts/parts.scad has now.
cell = [48.0, 30.0, 7.0];

dial_d = 16;
dial_above = 2.5;              // how far the dial stands above the top edge
step_w = dial_d + 3;           // the step in the corner: across, and
shaft_out = knob_shaft.y - wall;                // the knob's shaft above the shelf it hangs under
step_h = shaft_out + 1.2 - dial_above;          // down from the top edge
knob_col = knob_body.x + 2 * gap;

// Depth. The cell lies on a plate over the deepest thing behind the back face,
// and the knob lies on its side, so its body's width is a depth here.
under = [["the board", board_stack], ["a button", button_stack], ["the screen", screen_stack], ["the power switch", switch_stack]];
under_d = max([for (l = under) l[1]]);
sets_under = [for (l = under) if (l[1] == under_d) l[0]][0];
front_d = under_d + deck_t;
columns = [["the cell on its plate", front_d + cell.z + foam], ["the knob on its side", knob_body.y + 2 * gap]];
D = max([for (c = columns) c[1]]);
sets_depth = [for (c = columns) if (c[1] == D) c[0]][0];
T = back_t + D + cover_t;

sensor_d0 = under_d - sensor_pcb.z - 0.3;       // the sensor's board lies just under the plate
tube_in = D - sensor_d0 - sensor_pcb.z - sensor_chip.z;
barrel_proud = tube_len - cover_t - tube_in;

// Plan. The screen and the board side by side at the left, the knob's column at the right.
strip = tube_d + 2 * gap;      // along the top, clear of the cell, for the tube
scr_u0 = gap;
scr_u1 = scr_u0 + screen_pcb.x;
brd_u0 = scr_u1 + gap;
brd_u1 = brd_u0 + board_pcb.y;
reach = step_w - knob_col;     // how far the step reaches past the knob's column
widths = [["the cell beside the dial's corner", cell.x + 2 * gap + reach], ["the screen and the board beside the dial's corner", brd_u1 + gap + reach]];
main_w = max([for (w = widths) w[1]]);
sets_width = [for (w = widths) if (w[1] == main_w) w[0]][0];
Win = main_w + knob_col;
heights = [["the cell under the tube", cell.y + 2 * gap + strip], ["the screen", screen_pcb.y + 2 * gap]];
Hin = max([for (h = heights) h[1]]);
sets_height = [for (h = heights) if (h[1] == Hin) h[0]][0];
W = Win + 2 * wall;
H = Hin + 2 * wall;
corner_r = 3;
module outline() {
  offset(corner_r) offset(-corner_r) difference() {
    square([W, H]);
    translate([W - step_w, H - step_h]) square([step_w + 1, step_h + 1]);
  }
}

ceil_v = Hin - step_h;         // the underside of the shelf the knob hangs under
knob_u = Win - gap - knob_body.x / 2;
scr_v0 = Hin - gap - screen_pcb.y;              // the screen is at the top
glass_at = [(scr_u0 + scr_u1) / 2, scr_v0 + screen_pcb.y / 2 + screen_glass_up];
tube_at = [(scr_u0 + scr_u1) / 2, Hin - gap - tube_d / 2];
button_v = gap + read_box / 2 + 1;
read_at = [knob_u, button_v];                   // the reading button, under the dial
set_at = [knob_u - read_box - 2, button_v];
sw_v = scr_v0 / 2;                              // the power switch, in the left wall under the screen

behind = [
  box("the screen", scr_u0, scr_v0, 0, scr_u1, Hin - gap, screen_pcb.z + screen_back),
  round_box("the reading button", read_at.x, read_at.y, read_box, 0, button_stack),
  round_box("the settings button", set_at.x, set_at.y, set_box, 0, button_stack),
  box("the power switch", 0, sw_v - switch_body.x / 2, 0, switch_body.z + switch_pins, sw_v + switch_body.x / 2, switch_body.y),
  box("the board", brd_u0, Hin - board_pcb.x, board_lift, brd_u1, Hin, board_lift + board_h),
  box("the sensor's board", tube_at.x - sensor_pcb.x / 2, tube_at.y + sensor_chip_in - sensor_pcb.y, sensor_d0,
      tube_at.x + sensor_pcb.x / 2, tube_at.y + sensor_chip_in, sensor_d0 + sensor_pcb.z),
  box("the knob", knob_u - knob_body.x / 2, ceil_v - knob_stack, (D - knob_body.y) / 2, knob_u + knob_body.x / 2, ceil_v, (D + knob_body.y) / 2)
];
the_step = box("the dial's corner", Win - step_w, ceil_v, 0, Win, Hin, D);
the_cell = box("the cell", gap, gap, front_d, gap + cell.x, gap + cell.y, front_d + cell.z);
the_deck = box("the plate", 0, 0, under_d, main_w - reach, cell.y + 2 * gap, front_d);   // it stops short of the step
the_tube = round_box("the tube", tube_at.x, tube_at.y, tube_d, sensor_d0 + sensor_pcb.z, D);
checks(concat(behind, [the_step, the_cell, the_deck, the_tube]));
assert(barrel_proud >= 0, "CASE CHECK: the tube is too short to reach the front face from where the sensor lies.");
assert(dial_d <= T, "CASE CHECK: the dial is wider than the case is thick.");

echo(str("SIZE: ", r1(W), " x ", r1(H), " x ", r1(T), " mm. The dial stands ", r1(dial_above), " mm above the top edge, and the barrel ", r1(barrel_proud), " mm out of the front face."));
echo(str("THICKNESS is set by ", sets_depth, "; the plate lies ", r1(under_d), " mm behind the back face, on ", sets_under, "."));
echo(str("WIDTH is set by ", sets_width, ", and then the knob."));
echo(str("HEIGHT is set by ", sets_height, "."));

knob_xz = [wall + knob_u, T - back_t - D / 2];  // the knob's shaft, which runs up the case
module tub() {
  usb_d0 = board_lift + board_pcb.z;
  difference() {
    tub_blank();
    screen_window(glass_at);
    button_holes(read_at, set_at);
    translate([knob_xz[0], H - step_h - wall - 1, knob_xz[1]]) rotate([-90, 0, 0]) cylinder(d = knob_bush.x + 0.3, h = wall + 2);
    between(usb_d0 - 0.3, usb_d0 + usb_shell.y + 0.3)
      rect((brd_u0 + brd_u1) / 2 - usb_shell.x / 2 - gap, Hin - 1, (brd_u0 + brd_u1) / 2 + usb_shell.x / 2 + gap, Hin + wall + 1);
    between(switch_body.y / 2 - 1.3, switch_body.y / 2 + 1.3) rect(-wall - 1, sw_v - 2.6, 1, sw_v + 2.6);
  }
}
module deck() {
  solid(the_deck);
  between(button_stack, under_d) disc(set_at.x, set_at.y, 4);   // a rest behind the settings button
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
  screen_glass_block(glass_at);
}
module top_parts() {
  color(bone) translate([knob_xz[0], H - step_h + 1, knob_xz[1]]) rotate([-90, 0, 0]) dial(dial_d, shaft_out + 0.2);
}
module bought_behind() {
  for (s = behind) solid(s);
  translate([knob_xz[0], wall + ceil_v, knob_xz[1]]) rotate([-90, 0, 0]) cylinder(d = knob_shaft.x, h = knob_shaft.y);
}

if (part == "closed") {
  color(tub_colour) tub();
  color(cover_colour) cover();
  front_parts();
  back_parts();
  top_parts();
}
else if (part == "inside") {
  // The tub from the front with the cover off: the cell on its plate, the tube's end, and the knob on its side.
  color(tub_colour) tub();
  color(deck_colour) deck();
  if (show_bought) color(bought_colour) { solid(the_cell); bought_behind(); }
}
else {
  // Pulled apart along the depth, to show the order it goes together in.
  translate([0, 0, 12]) back_parts();
  translate([0, 14, 0]) top_parts();
  color(tub_colour) tub();
  if (show_bought) color(bought_colour) translate([0, 0, -22]) bought_behind();
  color(deck_colour) translate([0, 0, -38]) deck();
  if (show_bought) color(bought_colour) translate([0, 0, -50]) solid(the_cell);
  color(cover_colour) translate([0, 0, -64]) cover();
  translate([0, 0, -76]) front_parts();
}
