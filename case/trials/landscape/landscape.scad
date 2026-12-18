// SPDX-License-Identifier: CERN-OHL-S-2.0

// TRIAL MODEL, AND ONLY A MOCK-UP. This is not the meter's case, nothing here
// has been printed, and nothing here could be: it is drawn to judge its face,
// its size and what lies where, and no further.
//
// The concept is "the landscape": the pocket's stack laid on its side, for a
// meter that is wider than it is tall on a camera's shoe, with the screen
// reading upright. The shoe foot is under the long bottom edge, and nothing
// else is on that edge.
//
// The back face is the screen at the left and, at the right, the knob's cap let
// into the face, with the settings button over it. The reading button is on the
// top edge over the knob, pressed like a shutter's, and the power switch is on
// the top edge over the screen. The USB socket is in the left side.
//
// Behind the screen the parts are stacked four deep, as the pocket's are: the
// screen, the board, the sensor's board, and the cell with the tube beside it.
// The cell lies along the width with the tube over it; `cell_stands` turns the
// cell upright with the tube at its side. Behind the cap there is only the
// knob, let in as far as the case is deep.
//
// Not drawn, and so not settled: screws or inserts, the cover's lip, how the
// shoe foot is held, what holds each layer off the next, how the sensor's board
// is held against the tube, the cell's lead, and a cap for the power switch's
// lever, which is level with the top edge as it is.

part = "assembly";    // assembly | closed | inside
show_bought = true;   // draw the bought parts in the pictures
cell_stands = false;  // the cell's length up the case, not along it
$fn = 64;

include <../../parts/parts.scad>
include <../mock.scad>

cap_d = 13;                                   // the knob's cap
hollow_d = cap_d + 2;                         // the hollow in the back face that the cap stands in
hollow_wall = 1.2;                            // the hollow's own wall, and its floor, which the knob is fixed to
cap_top = 1.2;                                // the cap's thickness over the end of the knob's shaft
knob_behind = gap;                            // the room left between the knob's terminals and the front face
edge_box = button_body.x + 2.4;               // the room a button in an edge takes, along the edge and in depth
switch_reach = switch_body.z + switch_pins;   // how far the power switch reaches in from its wall
tube_room = tube_d + 0.2;                     // the tube, just off a wall
knob_reach = hollow_d / 2 + knob_body.x / 2;  // from the right wall to the knob's far side: the hollow is against the wall

// Plan. The stack is at the left and the knob's column at the right. The cell
// is beside the knob, and the screen beside the knob's hollow.
widths = [["the screen beside the knob's hollow", screen_pcb.x + 2 * gap + hollow_wall + hollow_d],
          [cell_stands ? "the tube and the cell beside the knob" : "the cell's length beside the knob",
           (cell_stands ? tube_room + cell.y : cell.x) + 2 * gap + knob_reach]];
Win = max([for (w = widths) w[1]]);
sets_width = [for (w = widths) if (w[1] == Win) w[0]][0];
heights = [["the screen", screen_pcb.y + 2 * gap],
           [cell_stands ? "the cell's length" : "the tube over the cell", (cell_stands ? cell.x : tube_room + cell.y) + 2 * gap],
           ["the settings button over the knob's hollow", hollow_d + hollow_wall + set_box]];
Hin = max([for (h = heights) h[1]]);
sets_height = [for (h = heights) if (h[1] == Hin) h[0]][0];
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
knob_d0 = D - knob_stack - knob_behind;           // the knob is let in as far as the case is deep
shaft_out = knob_shaft.y - back_t - knob_d0;      // what is left of its shaft outside the back face
cap_out = shaft_out + cap_top;

knob_at = [Win - hollow_d / 2, hollow_d / 2];                     // the hollow is against the right wall and the bottom wall
set_at = [knob_at.x, (hollow_d + hollow_wall + Hin) / 2];         // the settings button, in the back face over the hollow
glass_at = [(Win - hollow_d - hollow_wall) / 2, Hin / 2 + screen_glass_up];
tube_at = cell_stands ? [tube_room - tube_d / 2, Hin - sensor_pcb.x / 2]    // against the left wall, as high as the sensor's board lets it be
                      : [gap + cell.x / 2, Hin - tube_room + tube_d / 2];   // against the top wall, over the middle of the cell
read_u = knob_at.x;                               // the reading button, in the top edge over the knob,
read_d = button_stack + gap + edge_box / 2;       // behind the settings button
sw_u = glass_at.x;                                // the power switch, in the top edge over the screen,
sw_d = d_scr + foam;                              // behind the screen
usb_v = gap + board_pcb.y / 2;                    // the USB socket, in the left side
usb_d0 = d_brd0 + board_pcb.z;

behind_face = [
  box("the screen", glass_at.x - screen_pcb.x / 2, Hin / 2 - screen_pcb.y / 2, 0, glass_at.x + screen_pcb.x / 2, Hin / 2 + screen_pcb.y / 2, d_scr),
  box("the reading button", read_u - edge_box / 2, Hin - button_stack, read_d - edge_box / 2, read_u + edge_box / 2, Hin, read_d + edge_box / 2),
  round_box("the settings button", set_at.x, set_at.y, set_box, 0, button_stack),
  box("the power switch", sw_u - switch_body.x / 2, Hin - switch_reach, sw_d, sw_u + switch_body.x / 2, Hin, sw_d + switch_body.y),
  round_box("the knob", knob_at.x, knob_at.y, knob_body.x, knob_d0, knob_d0 + knob_stack)
];
the_board = box("the board", 0, gap, d_brd0, board_pcb.x, gap + board_pcb.y, d_brd1);
the_sensor = cell_stands
  ? box("the sensor's board", tube_at.x - sensor_chip_in, tube_at.y - sensor_pcb.x / 2, d_sen0,
        tube_at.x - sensor_chip_in + sensor_pcb.y, tube_at.y + sensor_pcb.x / 2, d_sen1)
  : box("the sensor's board", tube_at.x - sensor_pcb.x / 2, tube_at.y + sensor_chip_in - sensor_pcb.y, d_sen0,
        tube_at.x + sensor_pcb.x / 2, tube_at.y + sensor_chip_in, d_sen1);
cell_u0 = cell_stands ? tube_room + gap : gap;
the_cell = box("the cell", cell_u0, gap, d_cell0, cell_u0 + (cell_stands ? cell.y : cell.x), gap + (cell_stands ? cell.x : cell.y), d_cell0 + cell.z);
the_hollow = round_box("the knob's hollow", knob_at.x, knob_at.y, hollow_d, 0, knob_d0);
the_tube = round_box("the tube", tube_at.x, tube_at.y, tube_d, d_sen1, D);
checks(concat(behind_face, [the_board, the_sensor, the_cell, the_hollow, the_tube]));
assert(barrel_proud >= 0, "CASE CHECK: the tube is too short to reach the front face from where the sensor lies.");
assert(shaft_out >= 0, "CASE CHECK: the knob's shaft is too short to reach the back face from where the knob lies.");
assert(shoe_w <= W - 2 * corner_r && shoe_len <= T, "CASE CHECK: the shoe foot does not fit under the bottom edge.");

echo(str("SIZE: ", r1(W), " x ", r1(H), " x ", r1(T), " mm. The knob's cap stands ", r1(cap_out), " mm out of the back face, and the barrel ", r1(barrel_proud), " mm out of the front face."));
echo(str("THICKNESS is set by the stack behind the screen: the screen, the board, the sensor's board and the cell, ", r1(D), " mm in all."));
echo(str("WIDTH is set by ", sets_width, "."));
echo(str("HEIGHT is set by ", sets_height, "."));
for (w = widths) echo(str("FOLLOWS: across, ", w[0], " needs ", r1(w[1]), " mm inside."));
for (h = heights) echo(str("FOLLOWS: upwards, ", h[0], " needs ", r1(h[1]), " mm inside."));
echo(str("FOLLOWS: the knob lies ", r1(knob_d0), " mm behind the back face with ", r1(knob_behind), " mm left behind it, and ", r1(shaft_out), " mm of its shaft is outside."));

function z_of(d) = T - back_t - d;                // a depth, as a height in the drawing
module tub() {
  difference() {
    union() {
      tub_blank();
      between(0, knob_d0) disc(knob_at.x, knob_at.y, hollow_d + 2 * hollow_wall);   // the hollow's own wall and floor
    }
    between(-back_t - 1, knob_d0 - hollow_wall) disc(knob_at.x, knob_at.y, hollow_d);
    between(0, knob_d0 + 1) disc(knob_at.x, knob_at.y, knob_bush.x + 0.3);
    screen_window(glass_at);
    // The settings button's hole in the back face, in a shallow dish.
    between(-back_t - 1, 1) disc(set_at.x, set_at.y, set_cap_d + 0.4);
    between(-back_t - 1, -back_t + dish) disc(set_at.x, set_at.y, set_cap_d + 3);
    // The reading button's hole and the power switch's slot, in the top edge.
    translate([wall + read_u, H - wall - 1, z_of(read_d)]) rotate([-90, 0, 0]) cylinder(d = 7.4, h = wall + 2);
    translate([wall + sw_u - 2.6, H - wall - 1, z_of(sw_d + switch_body.y / 2 + 1.3)]) cube([5.2, wall + 2, 2.6]);
    // The USB socket's opening, in the left side.
    translate([-1, wall + usb_v - usb_shell.x / 2 - gap, z_of(usb_d0 + usb_shell.y + 0.3)])
      cube([wall + 2, usb_shell.x + 2 * gap, usb_shell.y + 0.6]);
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
  color(bone) translate([wall + knob_at.x, wall + knob_at.y, z_of(knob_d0 - hollow_wall - 0.8)])
    dial(cap_d, knob_d0 - hollow_wall - 0.8 + back_t + cap_out);
  color(tube_colour) cap(set_at, set_cap_d, 0);
  screen_glass_block(glass_at);
}
module edge_parts() {
  color(pink) translate([wall + read_u, H - 0.5, z_of(read_d)]) rotate([-90, 0, 0]) dial(7, 1.7);
  // The power switch's lever, at one end of its slot.
  color(bone) translate([wall + sw_u - switch_travel / 2 - switch_lever.x / 2, H - wall, z_of(sw_d + switch_body.y / 2 + switch_lever.y / 2)])
    cube([switch_lever.x, switch_lever.z, switch_lever.y]);
}
// The USB socket's shell, past the board's end and in its opening.
module usb_block() {
  color(bought_colour) translate([wall - usb_past_edge, wall + usb_v - usb_shell.x / 2, z_of(usb_d0 + usb_shell.y)])
    cube([usb_past_edge, usb_shell.x, usb_shell.y]);
}
// The shoe foot's place, under the middle of the bottom edge: its plate and its neck, and nothing of how it is held.
module foot_place() {
  color(deck_colour) translate([W / 2, 0, (T - shoe_len) / 2]) {
    translate([-shoe_neck_w / 2, -shoe_neck_h, 0]) cube([shoe_neck_w, shoe_neck_h, shoe_len]);
    translate([-shoe_w / 2, -shoe_neck_h - shoe_t, 0]) cube([shoe_w, shoe_t, shoe_len]);
  }
}
module layer(solids) { for (s = solids) solid(s); }
module knob_shaft_block() { between(-back_t - shaft_out, knob_d0) disc(knob_at.x, knob_at.y, knob_shaft.x); }
module sensor_block() {
  chip = cell_stands ? [sensor_chip.y, sensor_chip.x] : [sensor_chip.x, sensor_chip.y];
  solid(the_sensor);
  between(d_sen1, tube_d0) rect(tube_at.x - chip.x / 2, tube_at.y - chip.y / 2, tube_at.x + chip.x / 2, tube_at.y + chip.y / 2);
}

if (part == "closed") {
  color(tub_colour) tub();
  color(cover_colour) cover();
  front_parts();
  back_parts();
  edge_parts();
  usb_block();
  foot_place();
}
else if (part == "inside") {
  // The tub from the front with the cover off: the cell and the tube, over the sensor's board and the board.
  color(tub_colour) tub();
  if (show_bought) color(bought_colour) { layer(behind_face); solid(the_board); sensor_block(); solid(the_cell); }
  usb_block();
  foot_place();
}
else {
  // Pulled apart along the depth, to show the order it goes together in.
  translate([0, 0, 12]) back_parts();
  translate([0, 12, 0]) edge_parts();
  translate([0, -10, 0]) foot_place();
  color(tub_colour) tub();
  if (show_bought) color(bought_colour) {
    translate([0, 0, -22]) { layer(behind_face); knob_shaft_block(); }
    translate([0, 0, -34]) { solid(the_board); usb_block(); }
    translate([0, 0, -44]) sensor_block();
    translate([0, 0, -54]) solid(the_cell);
  }
  color(cover_colour) translate([0, 0, -68]) cover();
  translate([0, 0, -80]) front_parts();
}
