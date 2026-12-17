// SPDX-License-Identifier: CERN-OHL-S-2.0

// What the face-first mock-ups share: the case's own numbers, the checks, and
// the few shapes they are drawn with. Not a trial, and not a part of the deck
// or the slab, which are older and each have their own copy.
//
// A trial includes ../../parts/parts.scad and then this, and says for itself:
// Win, Hin and D, the inside of its case; W, H and T, the outside; and a
// module outline(), the shape of its back face. Positions inside are (u, v, d)
// as in the deck: u to the right looking at the back face, v upwards, d the
// depth from the inside of the back face.

gap = 0.5;        // room left round a bought part
fit = 0.15;       // room between two printed parts that slide together
foam = 0.5;       // room for a foam pad that stops a part rattling
wall = 2.0;
back_t = 2.4;     // the back face
cover_t = 2.0;    // the front face
deck_t = 1.2;     // the plate the cell lies on
edge = 0.8;       // the chamfer round the back face and the front face
board_lift = 1.0; // room under the board for the battery's two joints
tube_d = 8.4;     // the tube's outside, inside the case
barrel_d = 12;    // and where it stands out of the front face
cap_flange = 1.0;
cap_socket = 0.4;
read_cap_d = 9;   // the two caps are one size and tell apart by colour and by touch:
set_cap_d = 9;    // the reading button stands out of its dish, the settings button is level with the face
dish = 0.6;       // how deep the dish round a button is

tub_colour = "#3a3735";
deck_colour = "#6b6762";
cover_colour = "#4a4744";
tube_colour = "#1c1a1b";
glass_colour = "#101214";
bone = "#f3efe7";
pink = "#c2335c";
bought_colour = "#8fa3ad";

set_box = set_cap_d + 2 * cap_flange + 0.4;    // the room a button takes behind the face
read_box = read_cap_d + 2 * cap_flange + 0.4;
button_stack = cap_flange - cap_socket + button_h;
screen_stack = screen_pcb.z + screen_back + foam;
switch_stack = switch_body.y + 0.2;
board_stack = board_lift + board_h + gap;
knob_stack = knob_body.z + knob_pins;
tube_len = (tube_bore_d / 2) / tan(tube_angle / 2);   // from the tube's mouth to the sensor

// Every solid thing inside is a named box [name, [u, v, d] low, [u, v, d] high].
function box(name, u0, v0, d0, u1, v1, d1) = [name, [u0, v0, d0], [u1, v1, d1]];
function round_box(name, u, v, dia, d0, d1) = box(name, u - dia / 2, v - dia / 2, d0, u + dia / 2, v + dia / 2, d1);
function r1(x) = round(x * 10) / 10;
function span(a0, a1, b0, b1) = min(a1, b1) - max(a0, b0);
function clash(a, b) = min(span(a[1].x, a[2].x, b[1].x, b[2].x), span(a[1].y, a[2].y, b[1].y, b[2].y), span(a[1].z, a[2].z, b[1].z, b[2].z));

// The checks. Each stops the build with a sentence that says what is wrong.
module checks(solids) {
  for (i = [0 : len(solids) - 2], j = [i + 1 : len(solids) - 1])
    assert(clash(solids[i], solids[j]) < 0.01,
      str("CASE CHECK: ", solids[i][0], " and ", solids[j][0], " are in the same place, by ", r1(clash(solids[i], solids[j])), " mm."));
  for (s = solids)
    assert(s[1].x > -0.01 && s[1].y > -0.01 && s[1].z > -0.01 && s[2].x < Win + 0.01 && s[2].y < Hin + 0.01 && s[2].z < D + 0.01,
      str("CASE CHECK: ", s[0], " does not fit inside the case, which is ", r1(Win), " x ", r1(Hin), " x ", r1(D), " mm inside."));
}

// The drawing. z = 0 is the outside of the front face and z = T the outside of
// the back face, as in the deck.
module between(d0, d1) {
  translate([0, 0, T - back_t - d1]) linear_extrude(d1 - d0) children();
}
module inside() { translate([wall, wall]) children(); }   // from (u, v) to (x, y)
module rect(u0, v0, u1, v1) { inside() translate([u0, v0]) square([u1 - u0, v1 - v0]); }
module disc(u, v, dia) { inside() translate([u, v]) circle(d = dia); }
module solid(s) { between(s[1].z, s[2].z) rect(s[1].x, s[1].y, s[2].x, s[2].y); }

// A slab of the case's outline with the edge of the face that shows chamfered,
// in four small steps, so that an outline with a step cut out of it keeps it.
module face_slab(d_in, d_out) {
  s = d_out > d_in ? 1 : -1;
  between(min(d_in, d_out - s * edge), max(d_in, d_out - s * edge)) outline();
  for (i = [0 : 3]) {
    d0 = d_out - s * edge * (1 - i / 4);
    d1 = d_out - s * edge * (1 - (i + 1) / 4);
    between(min(d0, d1), max(d0, d1)) offset(delta = -edge * (i + 0.5) / 4) outline();
  }
}
module tub_blank() {
  difference() {
    union() {
      face_slab(0, -back_t);
      between(0, D) outline();
    }
    between(0, D + 1) offset(delta = -wall) outline();
  }
}
module cover_blank() { face_slab(D, D + cover_t); }

// The screen's window, cut in the back face over a pocket the glass drops into.
// `g` is the middle of the glass, as [u, v].
module screen_window(g) {
  between(-back_t - 1, 1) rect(g.x - screen_view.x / 2, g.y + screen_view_up - screen_view.y / 2,
                               g.x + screen_view.x / 2, g.y + screen_view_up + screen_view.y / 2);
  between(-(screen_glass.z + 0.1), 1) rect(g.x - screen_glass.x / 2 - fit, g.y - screen_glass.y / 2 - fit,
                                           g.x + screen_glass.x / 2 + fit, g.y + screen_glass.y / 2 + fit);
}
module screen_glass_block(g) {
  color(glass_colour) between(-screen_glass.z, 0)
    rect(g.x - screen_glass.x / 2, g.y - screen_glass.y / 2, g.x + screen_glass.x / 2, g.y + screen_glass.y / 2);
}
// The two buttons' holes, each in a shallow dish, and their caps with the top edge eased.
module button_holes(read, set) {
  for (b = [[read, read_cap_d], [set, set_cap_d]]) {
    between(-back_t - 1, 1) disc(b[0].x, b[0].y, b[1] + 0.4);
    between(-back_t - 1, -back_t + dish) disc(b[0].x, b[0].y, b[1] + 3);
  }
}
module cap(at, dia, proud) {
  hull() {
    between(-back_t - proud + 0.5, 0) disc(at.x, at.y, dia);
    between(-back_t - proud, 0) disc(at.x, at.y, dia - 1);
  }
}
module button_caps(read, set) {
  color(pink) cap(read, read_cap_d, 0.8);
  color(tube_colour) cap(set, set_cap_d, 0);
}
// A dial, standing on z = 0, its top edge eased.
module dial(dia, tall) {
  hull() {
    cylinder(d = dia, h = tall - 1);
    cylinder(d = dia - 2, h = tall);
  }
}
// The tube: inside the case from the sensor to the front face, and a barrel from there to its mouth.
module barrel(u, v, d_sensor, proud) {
  color(tube_colour) difference() {
    union() {
      between(d_sensor, D + cover_t) disc(u, v, tube_d);
      between(D + cover_t, D + cover_t + proud) disc(u, v, barrel_d);
    }
    between(0, D + cover_t + proud + 1) disc(u, v, tube_bore_d);
  }
}
