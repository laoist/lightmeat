// SPDX-License-Identifier: CERN-OHL-S-2.0
//
// This file draws the lightmeat mark, sunk in the front face. The licence above
// is for the file. The name "lightmeat" and the mark are not licensed: they may
// be used to say where this work came from, and not as the name or the mark of
// anything else.

// TRIAL MODEL. This is not the meter's case, and nothing here has been printed
// or checked against a part held in the hand. The case that builds is
// ../../lightmeat.scad. This is the layout issue 27 asks to be drawn in full.
//
// The concept is "the landscape": a meter that is wider than it is tall on a
// camera's shoe, with the screen reading upright. One part is the back face and
// the four walls (the tub), everything is put in from the open front, and the
// front face closes it (the cover).
//
// Outside. The back face has the screen at the left and, at the right, the
// knob's cap let into the face, with the settings button in a dish over it. The
// top edge has the reading button at the right, over the knob, and the power
// switch's lever over the screen, level with the edge, with a dot at its "on"
// end. The USB socket is in the left side. The shoe foot is under the middle of
// the bottom edge, on a rail, and one screw holds it. The lanyard eye is through
// the bottom right corner. The front face has the barrel, which the tube is
// pressed into, the mark, and the two screws that hold the cover.
//
// Inside, behind the screen, the parts are four deep, and this is what holds
// each off the next:
//   the screen     its glass in a pocket in the back face, a foam pad behind it;
//   the shelf      a printed plate on rests round the screen. The board lies on
//                  it between rails, over a window for the battery's two joints;
//   the board      the sensor's board stands over it on the shelf's tall rail
//                  and two posts, and two screws hold it there;
//   the table      a printed plate over the board, on a wall, two rests and a
//                  leg. The cell lies on it, with a foam pad under the cover.
// The cell lies along the width with the tube over its top edge. Beside the
// stack, behind the knob's cap, there is only the knob, let in as far as the
// case is deep and held on its seat by a pad under the cover. Over the knob a
// printed box backs the settings button and holds the five small parts.
//
// The file is in four steps, as ../deck/deck.scad is:
//   1. the bought parts, each described once, in ../../parts/parts.scad;
//   2. the case's own numbers: walls and named clearances;
//   3. where things go, worked out from 1 and 2, and the checks on it;
//   4. the printed parts, drawn from 3.
// To fit a different part, change its numbers in ../../parts/parts.scad and
// nothing else. The model then grows, or stops with a message that says what no
// longer fits. example.sh shows both.
//
// It goes together in this order, the tub lying on its back face: the two
// buttons' caps, the screen and its foam, the two push switches, the knob, the
// shelf, the power switch, the board, the sensor's board and its two screws,
// the table, the box and the knob's pad, the cell and its foam, the cover and
// its two screws, the tube, the knob's cap, the foot and its screw.
//
// The model's shortcuts, as the deck's: the bought parts are boxes, and a round
// thing is tested as the square round it. Not tested at all: the shelf and
// what stands on it but the tall rail and the two posts, the cheeks beside the
// reading button, the knob's terminals, the screws' heads and the wires.
//
// Units are millimetres. Positions inside the case are (u, v, d):
//   u  to the right, looking at the back face, from the inside of the left wall;
//   v  upwards, from the inside of the bottom wall;
//   d  depth: 0 at the inside of the back face, growing towards the front face.

part = "assembly";  // assembly | closed | inside | tub | shelf | table | box | knob_pad | cover | tube | tube_45 | foot | knob_cap | read_cap | set_cap | fit_test
show_bought = true; // draw the bought parts in the pictures
$fn = 64;

// ---------------------------------------------------------------------------
// 1. THE BOUGHT PARTS are in ../../parts/parts.scad, which every trial shares.
// ---------------------------------------------------------------------------
include <../../parts/parts.scad>

// ---------------------------------------------------------------------------
// 2. THE CASE'S OWN NUMBERS
// ---------------------------------------------------------------------------

/* [Clearances] */
gap = 0.5;          // room left round a bought part
fit = 0.15;         // room between two printed parts that slide together
foam = 0.5;         // room for a foam pad that stops a part rattling
min_wall = 1.2;     // the thinnest wall worth printing: three lines of a 0.4 mm nozzle
min_skin = 0.6;     // the thinnest flat skin: three 0.2 mm layers
max_bridge = 12;    // the longest flat span printed over nothing
knob_behind = gap;  // the room left behind the knob's terminals, under the cover: the less, the lower its cap stands
thick_limit = 25;   // the thickest body the owner will take without being asked (issue 27)

/* [Walls] */
wall = 2.0;
back_t = 2.4;       // the back face
cover_t = 2.0;      // the front face
rim = 1.2;          // the wall left round the cover, which lies in a step cut into the walls
corner_r = 5;
edge = 0.8;         // the chamfer round the back face
ease = 0.4;         // and round the front of the walls
rail = 1.2;         // a rib that locates a part
rest = 1.5;         // a ledge a printed plate lies on
post_d = 4.6;       // a post that takes a screw
shelf_t = 1.0;      // the shelf's plate, which is also the room under the board for the battery's two joints
table_t = 1.2;      // the table's plate
box_t = 1.2;        // the box's floor
hook = 0.6;         // the lip the cover's bottom edge goes under

/* [The knob's cap and its hollow] */
cap_d = 13;
hollow_d = cap_d + 2;   // the hollow in the back face that the cap stands in
hollow_wall = 1.2;      // the neck round the knob's collar, at the bottom of the hollow
cap_top = 1.2;          // the cap's thickness over the end of the knob's shaft
cap_grip = 5;           // the least of the shaft a cap needs to hold

/* [The two buttons' caps] */
cap_flange = 1.0;       // the rim that keeps a cap from falling out, and its thickness
cap_socket = 0.4;       // how far the switch's stem goes into the cap; the rest is room to press
cap_ease = 0.4;         // how much wider than its cap a cap's hole is
set_cap_d = 9;          // the settings button: level with the back face, in a dish
dish = 0.6;             // how deep the dish is, and how far it widens the hole, at 45 degrees
read_cap_d = 7;         // the reading button: through the top edge,
read_cap_proud = 0.8;   // and standing this far out of it
read_land = 0.6;        // the wall left between the reading button's hole and the cover's step

/* [The power switch] */
switch_skin = 1.0;      // the wall left where the lever comes through
dot_d = 1.2;            // the dot at the "on" end of its travel,
dot_deep = 0.4;         // sunk this far

/* [The tube and the barrel] */
tube_d = 8.4;           // the tube's outside, inside the case
tube_seat = 0.6;        // the step in the barrel that a plug stops on
tube_groove = 0.4;
second_angle = 45;      // the second plug's metering angle; it keeps the bore
barrel_wall = min_wall;

/* [The shoe foot, the lanyard eye and the mark] */
rail_h = 2.4;           // the rail under the bottom wall that the foot slides onto
rail_blind = 2;         // the foot's slot stops this far short of the foot's front end
foot_floor = 2.6;       // the foot's own thickness under that rail, which its screw's head lies against
eye_d = 2.2;
eye_skin = 1.5;         // the least plastic left outside the eye
mark_w = 10;            // the mark's width on the front face
mark_deep = 0.4;
// The mark's bone, as tools/brand.py has it for small sizes, where the line of fat is left out:
// centre, outer radius and hole's radius, in the mark's box of 96. The cut of meat itself is read from docs/mark.svg.
mark_bone = [62, 48, 15.5, 7];

/* [Colours, for the pictures only] */
tub_colour = "#3a3735";
inner_colour = "#6b6762";
cover_colour = "#4a4744";
tube_colour = "#1c1a1b";
foot_colour = "#57534f";
glass_colour = "#101214";
bone = "#f3efe7";
pink = "#c2335c";
bought_colour = "#8fa3ad";

// ---------------------------------------------------------------------------
// 3. WHERE THINGS GO
// ---------------------------------------------------------------------------

function r1(x) = round(x * 10) / 10;

// 3a. Depth, behind the screen: the screen, the shelf, the board, the sensor's
// board, the table and the cell.
d_scr = screen_pcb.z + screen_back;
d_shelf0 = d_scr + foam;
d_brd0 = d_shelf0 + shelf_t;
d_brd1 = d_brd0 + board_h;
d_sen0 = d_brd1 + gap;
d_sen1 = d_sen0 + sensor_pcb.z;
sensor_top = d_sen1 + sensor_chip.z;

// The sensor's lead is plugged where the board has sockets. A socket is taller
// than the room under the cell, so the board then lies with its sockets clear
// of the cell's top edge, and the plug costs height and no thickness. A board
// with no sockets is soldered, and its joints lift the cell.
lead_plugged = sensor_socket.z > 0;
d_cell0 = max(d_sen1 + (lead_plugged ? gap : sensor_joint), d_brd1 + gap + table_t);
d_table0 = d_cell0 - table_t;
D = d_cell0 + cell.z + foam;                  // the inside, back face to front face
T = back_t + D + cover_t;                     // the case's thickness
T_sockets_under = back_t + d_sen1 + sensor_socket.z + gap + cell.z + foam + cover_t;   // had the cell lain over the sockets

button_stack = cap_flange - cap_socket + button_h;   // a push switch under its cap
knob_stack = knob_body.z + knob_pins;
knob_d0 = D - knob_stack - knob_behind;       // the knob is let in as far as the case is deep
shaft_out = knob_shaft.y - back_t - knob_d0;  // what is left of its shaft outside the back face
cap_out = shaft_out + cap_top;
neck_d = knob_bush.x + 0.3;                   // the hole for the knob's collar
well_d1 = knob_d0 - hollow_wall - (hollow_d - neck_d) / 2;   // where the hollow starts to close, at 45 degrees
cap_d1 = well_d1 - 0.3;                       // the bottom of the cap
cap_held = cap_d1 - (knob_d0 - knob_shaft.y); // how much of the shaft is inside the cap

// The tube's length runs from its mouth to the sensor's sensitive part.
function tube_len(angle) = (tube_bore_d / 2) / tan(angle / 2);
part_d = sensor_top - sensor_part_down;       // the sensitive part
tube_d0 = sensor_top + fit;                   // the tube's inner end, just off the sensor
front_d = D + cover_t;                        // the outside of the front face
mouth_d = part_d + tube_len(tube_angle);
mouth2_d = part_d + tube_len(second_angle);
barrel_proud = mouth_d - front_d;
// The barrel's bore is wider than the tube's body, so that a plug stops on the step, and wide
// enough that the barrel's mouth is outside the cone the second, shorter plug lets in.
barrel_bore = max(tube_d + 2 * tube_seat, 2 * (mouth_d - part_d) * tan(second_angle / 2) + 2 * fit);
barrel_d = barrel_bore + 2 * barrel_wall;
rebate = wall - rim;                          // the step in the walls that the cover lies on

// 3b. Plan. The stack is at the left and the knob's column at the right, with
// a wall between the cell and the knob.
knob_col = rail + fit + knob_body.x / 2 + hollow_d / 2;   // the wall, the knob, and the hollow against the right wall
widths = [
  ["the cell, its lead and a wall, beside the knob", gap + cell.x + cell_lead + knob_col],
  ["the screen between the shelf's rests, beside the knob", rest + gap + screen_pcb.x + gap + 2 * rest + knob_col]
];
Win = max([for (w = widths) w[1]]);
sets_width = [for (w = widths) if (w[1] == Win) w[0]][0];

div_u0 = Win - knob_col;                      // the wall between the cell and the knob
div_u1 = div_u0 + rail;
knob_u = Win - hollow_d / 2;
knob_v = hollow_d / 2;                        // the hollow is against the right wall and the bottom wall
block_v1 = knob_v + hollow_d / 2 + hollow_wall;   // the top of the block the hollow is sunk in

scr_u0 = rest + gap;
scr_u1 = scr_u0 + screen_pcb.x;
glass_u = scr_u0 + screen_pcb.x / 2;
shelf_u1 = div_u0 - rest - fit;

cell_u0 = gap;
cell_u1 = cell_u0 + cell.x;
cell_v0 = gap;
cell_v1 = cell_v0 + cell.y;
board_v0 = rail + 2 * fit;                    // the board's USB end is at the left wall
board_v1 = board_v0 + board_pcb.y;
usb_v = (board_v0 + board_v1) / 2;
usb_d = d_brd0 + board_pcb.z + usb_shell.y / 2;

// The sensor's board lies with its sensor's edge upwards, so that the tube is
// over the cell's top edge. The tube is centred on the sensitive part.
tube_up = sensor_pcb.y - sensor_chip_in + sensor_part_out;       // the tube's centre above the board's lower edge
function sen_v0_of(clear_sockets) = max(cell_v1 + fit + tube_d / 2 - tube_up,
  clear_sockets ? cell_v1 + gap - (sensor_pcb.y - max(sensor_socket.x, sensor_plug.x)) / 2 : 0);
set_flange_d = set_cap_d + 2 * cap_flange;
function heights_of(sv0) = [
  ["the screen under the corner's screw post", rest + gap + screen_pcb.y + gap + post_d],
  [lead_plugged && sen_v0_of(true) > sen_v0_of(false)
     ? "the barrel over the sensor, whose sockets are clear of the cell" : "the barrel over the sensor, with the tube clear of the cell",
   sv0 + tube_up + barrel_d / 2 - rebate + fit],
  ["the two buttons over the knob's hollow", block_v1 + 2 * gap + set_flange_d + rail + button_stack],
  ["the sensor's board", sv0 + sensor_pcb.y + gap]
];
function hin_of(sv0) = max([for (h = heights_of(sv0)) h[1]]);
sen_v0 = sen_v0_of(lead_plugged);
sen_v1 = sen_v0 + sensor_pcb.y;
heights = heights_of(sen_v0);
Hin = hin_of(sen_v0);
sets_height = [for (h = heights) if (h[1] == Hin) h[0]][0];

W = Win + 2 * wall;
H = Hin + 2 * wall;

// The screen is half way up the back face, or as near to that as the corner's screw post lets it be.
scr_v0 = max(rest + gap, min(Hin / 2 - screen_pcb.y / 2, Hin - post_d - gap - screen_pcb.y));
scr_v1 = scr_v0 + screen_pcb.y;
glass_v = scr_v0 + screen_pcb.y / 2 + screen_glass_up;

// Two posts under the top wall take the cover's screws: one in the left corner,
// one between the stack and the reading button.
posts = [[post_d / 2, Hin - post_d / 2], [knob_u - (read_cap_d / 2 + cap_flange) - gap - post_d / 2, Hin - post_d / 2]];

sen_u0 = post_d + gap;                        // clear of the corner post
sen_u1 = sen_u0 + sensor_pcb.x;
sen_mid_v = (sen_v0 + sen_v1) / 2;
tube_u = sen_u0 + sensor_pcb.x / 2;
tube_v = sen_v0 + tube_up;
hole_in = [(sensor_pcb.x - sensor_holes.x) / 2, (sensor_pcb.y - sensor_holes.y) / 2];
sen_posts = [[sen_u0 + hole_in.x, sen_v1 - hole_in.y], [sen_u1 - hole_in.x, sen_v1 - hole_in.y]];   // under its two upper holes

sw_u = tube_u;                                // the power switch, on the shelf under the top wall, between those posts
sw_u0 = sw_u - switch_body.x / 2;
sw_u1 = sw_u + switch_body.x / 2;
sw_v0 = Hin - switch_body.z;
sw_d = d_brd0 + switch_body.y / 2;            // its lever's depth

rib_v1 = Hin - button_stack;                  // the rib the reading button's switch stands on
rib_v0 = rib_v1 - rail;
read_u = knob_u;                              // the reading button, in the top edge over the knob
// As near the front as its hole and its cap's rim, which is wider than the hole, can be.
read_d = D - max(read_land + (read_cap_d + cap_ease) / 2, read_cap_d / 2 + cap_flange + fit);
read_half = button_body.x / 2;
read_behind = D - (read_d + read_half);       // the room under the cover that a foam pad fills
set_v = (block_v1 + rib_v0) / 2;              // the settings button, in the back face between the hollow and that rib

box_u0 = div_u1 + fit;                        // the box, over the knob and behind the settings button
box_u1 = Win - fit;
box_v0 = block_v1 + fit;
box_v1 = rib_v0 - fit;

// The rail the board's upper edge lies against, which also carries the sensor's board.
tall_rail = [board_v1 + fit, board_v1 + fit + rail];
// On the left wall: two rests for the table's tab, and between them a stop for the cell's top edge.
// They rise from the back face, so they start above the board as well as above the cell.
stop_v0 = max(cell_v1 + fit, board_v1 + gap);
stop_v1 = stop_v0 + 2;
tab_v0 = board_v1 + gap;
tab_v1 = stop_v1 + 3;
table_v1 = sen_v0 - gap;                      // the table ends short of the sensor's board
leg = [board_pcb.x + rail + fit + 2.5, 3.5];  // the table's leg, on the shelf past the board's end
pad_u = [gap, board_pcb.x - 5];               // the table's two pads over the board, each 4 mm long,
pad_v = [board_v0 + 1.5, min(board_v0 + 5.5, table_v1)];   // and under the table whatever the sensor's board leaves of it

// The cell's plug lies over the sensor's board, above the cell's top edge.
plug_u0 = lead_plugged ? sen_u0 + sensor_socket.y + gap : tube_u + tube_d / 2 + gap;
plug_v0 = cell_v1 + gap;

// 3c. Every solid thing inside, as a named box [name, [u, v, d] low, [u, v, d] high].
function box(name, u0, v0, d0, u1, v1, d1) = [name, [u0, v0, d0], [u1, v1, d1]];
function round_box(name, u, v, dia, d0, d1) = box(name, u - dia / 2, v - dia / 2, d0, u + dia / 2, v + dia / 2, d1);

sockets = !lead_plugged ? [] : [
  box("the sensor's left socket", sen_u0, sen_mid_v - sensor_socket.x / 2, d_sen1, sen_u0 + sensor_socket.y, sen_mid_v + sensor_socket.x / 2, d_sen1 + sensor_socket.z),
  box("the sensor's right socket", sen_u1 - sensor_socket.y, sen_mid_v - sensor_socket.x / 2, d_sen1, sen_u1, sen_mid_v + sensor_socket.x / 2, d_sen1 + sensor_socket.z),
  box("the plug of the sensor's lead", sen_u1, sen_mid_v - sensor_plug.x / 2, d_sen1, sen_u1 - sensor_socket.y + sensor_plug.y, sen_mid_v + sensor_plug.x / 2, d_sen1 + sensor_socket.z)
];
bought = concat([
  box("the screen", scr_u0, scr_v0, 0, scr_u1, scr_v1, d_scr),
  box("the board", 0, board_v0, d_brd0, board_pcb.x, board_v1, d_brd1),
  box("the power switch", sw_u0, sw_v0 - switch_pins, d_brd0, sw_u1, Hin, d_brd0 + switch_body.y),
  box("the sensor's board", sen_u0, sen_v0, d_sen0, sen_u1, sen_v1, d_sen1),
  box("the sensor", tube_u - sensor_chip.x / 2, sen_v1 - sensor_chip_in - sensor_chip.y / 2, d_sen1, tube_u + sensor_chip.x / 2, sen_v1 - sensor_chip_in + sensor_chip.y / 2, sensor_top),
  box("the cell", cell_u0, cell_v0, d_cell0, cell_u1, cell_v1, d_cell0 + cell.z),
  box("the cell's plug", plug_u0, plug_v0, d_cell0, plug_u0 + cell_plug.x, plug_v0 + cell_plug.y, d_cell0 + cell_plug.z),
  round_box("the knob", knob_u, knob_v, knob_body.x, knob_d0, knob_d0 + knob_body.z),
  round_box("the settings button", knob_u, set_v, set_flange_d, 0, button_stack),
  box("the reading button", read_u - read_half, rib_v1, read_d - read_half, read_u + read_half, Hin - cap_flange, read_d + read_half),
  // In the box: the battery's two resistors and its capacitor side by side, and over them the two resistors for D2.
  box("the battery's three small parts", box_u0 + gap, box_v0 + rail + gap, button_stack + box_t,
      box_u0 + gap + max(resistor.x, capacitor.x), box_v0 + rail + gap + 2 * resistor.y + capacitor.y, button_stack + box_t + max(resistor.y, capacitor.z)),
  box("the two resistors from the 5V pin to D2", box_u0 + gap, box_v0 + rail + gap, button_stack + box_t + max(resistor.y, capacitor.z) + gap,
      box_u0 + gap + resistor.x, box_v0 + rail + gap + 2 * resistor.y, button_stack + box_t + max(resistor.y, capacitor.z) + gap + resistor.y)
], sockets);
printed = concat([
  box("the wall beside the cell", div_u0, 0, d_table0, div_u1, cell_v1 + gap, d_cell0 + cell.z),
  box("the table's rest on that wall", div_u0 - rest, 0, d_shelf0, div_u1, cell_v1 + gap, d_table0),
  box("the shelf's rest on that wall", scr_u1 + gap, 0, 0, div_u1, cell_v1 + gap, d_shelf0),
  box("the knob's block", div_u1, 0, 0, Win, block_v1, knob_d0),
  box("the knob's pad", box_u0, knob_v - 2, knob_d0 + knob_body.z, box_u1, knob_v + 2, D - fit),
  box("the box's floor", box_u0, box_v0, button_stack, box_u1, box_v1, button_stack + box_t),
  box("the box's lower wall", box_u0, box_v0, button_stack + box_t, box_u1, box_v0 + rail, D - fit),
  box("the box's upper wall", box_u0, box_v1 - rail, button_stack + box_t, box_u1, box_v1, D - fit),
  box("the rib under the reading button", read_u - read_half - fit - rail, rib_v0, 0, read_u + read_half + fit + rail, rib_v1, read_d + read_half),
  box("the block behind the reading button", read_u - read_half - fit, rib_v1, 0, read_u + read_half + fit, Hin - cap_flange - gap, read_d - read_half - fit),
  box("the table", fit, fit, d_table0, div_u0 - fit, table_v1, d_cell0),
  box("the table's tab", rest + fit, table_v1, d_table0, sen_u0 - gap, tab_v1, d_cell0),
  round_box("the table's leg", leg.x, leg.y, 3, d_brd0, d_table0),
  box("the table's pad at the board's USB end", pad_u[0], pad_v[0], d_brd1 + fit, pad_u[0] + 4, pad_v[1], d_table0),
  box("the table's pad at the board's other end", pad_u[1], pad_v[0], d_brd1 + fit, pad_u[1] + 4, pad_v[1], d_table0),
  box("the rim of the reading button's cap", read_u - read_cap_d / 2 - cap_flange, Hin - cap_flange, read_d - read_cap_d / 2 - cap_flange,
      read_u + read_cap_d / 2 + cap_flange, Hin, read_d + read_cap_d / 2 + cap_flange),
  box("the rail under the sensor's board", 2, tall_rail[0], d_brd0, board_pcb.x - 1, tall_rail[1], d_sen0),
  box("the cell's stop", 0, stop_v0, 0, rest, stop_v1, d_cell0 + cell.z - 1),
  round_box("the tube", tube_u, tube_v, tube_d, tube_d0, D)],
  [for (i = [0 : 1]) round_box(str("the cover's screw post ", i + 1), posts[i].x, posts[i].y, post_d, 0, D)],
  [for (i = [0 : 1]) round_box(str("the sensor's screw post ", i + 1), sen_posts[i].x, sen_posts[i].y, post_d, d_brd0, d_sen0)]
);
solids = concat(bought, printed);

// 3d. The checks. Each stops the build with a sentence that says what is wrong.
function span(a0, a1, b0, b1) = min(a1, b1) - max(a0, b0);
function clash(a, b) = min(span(a[1].x, a[2].x, b[1].x, b[2].x), span(a[1].y, a[2].y, b[1].y, b[2].y), span(a[1].z, a[2].z, b[1].z, b[2].z));

for (i = [0 : len(solids) - 2], j = [i + 1 : len(solids) - 1])
  assert(clash(solids[i], solids[j]) < 0.01,
    str("CASE CHECK: ", solids[i][0], " and ", solids[j][0], " are in the same place, by ", r1(clash(solids[i], solids[j])), " mm. Move one of them in step 3b."));
for (s = solids)
  assert(s[1].x > -0.01 && s[1].y > -0.01 && s[1].z > -0.01 && s[2].x < Win + 0.01 && s[2].y < Hin + 0.01 && s[2].z < D + 0.01,
    str("CASE CHECK: ", s[0], " does not fit inside the case, which is ", r1(Win), " x ", r1(Hin), " x ", r1(D), " mm inside."));

// The hollow is as deep as the knob is let in, so how much of the shaft the cap holds follows the shaft's length alone.
assert(cap_held >= cap_grip, str("CASE CHECK: the knob's shaft is ", knob_shaft.y, " mm long, and past its collar and the bottom of the hollow that leaves ", r1(cap_held),
  " mm for the cap to hold; ", cap_grip, " mm is the least."));
assert(shaft_out >= 0, str("CASE CHECK: the knob's shaft ends ", r1(-shaft_out), " mm short of the outside of the back face, so its cap would be sunk. The knob is let in ", r1(knob_d0),
  " mm, as far as a case ", r1(D), " mm deep inside allows: a thinner cell or a knob with a longer shaft is needed."));
assert(knob_bush.y <= knob_d0 - well_d1 + 0.01, "CASE CHECK: the knob's collar is longer than the bottom of the hollow is thick, and would meet the cap.");
assert(barrel_proud >= 0, "CASE CHECK: the tube is too short to reach the front face from where the sensor lies.");
assert(mouth2_d - front_d >= min_skin, str("CASE CHECK: the second plug, at ", second_angle, " degrees, ",
  mouth2_d < front_d ? str("ends ", r1(front_d - mouth2_d), " mm inside the front face, and has nothing to stop on")
                     : str("would stop on a rim ", r1(mouth2_d - front_d), " mm thick, and ", min_skin, " mm is the least that prints"),
  ". What lies in front of the sensor is too thick for it: the cell, for one."));

bezel = back_t - screen_glass.z - 0.1;   // the back face left over the screen's glass
assert(bezel >= min_skin, str("CASE CHECK: the screen's glass stands ", screen_glass.z, " mm above its board, which leaves ", r1(bezel), " mm of back face over it; ", min_skin,
  " mm is the least that prints. Make back_t at least ", r1(screen_glass.z + 0.1 + min_skin), "."));
assert(wall >= min_wall && rim >= min_wall && cover_t >= min_wall && table_t >= min_wall && shelf_t >= min_skin,
  str("CASE CHECK: a wall, the cover, the table or the shelf is thinner than prints well: ", min_wall, " mm for a wall and ", min_skin, " mm for the shelf."));
assert(switch_skin >= min_skin, str("CASE CHECK: the wall left where the power switch's lever comes through is ", switch_skin, " mm, and ", min_skin, " mm is the least that prints."));
assert(switch_lever.z > switch_skin, "CASE CHECK: the power switch's lever does not reach through the wall. Buy one with a taller lever, or thin switch_skin.");
assert(switch_lever.z <= wall, str("CASE CHECK: the power switch's lever is ", switch_lever.z, " mm tall and would stand ", r1(switch_lever.z - wall), " mm out of the top edge, where it is to end level with it."));
assert(usb_shell.x - usb_shell.y <= max_bridge, "CASE CHECK: the opening for the USB socket is wider than a printer bridges cleanly.");
assert(switch_lever.x + switch_travel + 0.6 + 4 <= max_bridge, "CASE CHECK: the recess round the power switch's lever is wider than a printer bridges cleanly.");
assert(read_behind >= 0, "CASE CHECK: the reading button's switch does not fit under the cover.");

// Holes in the back face must leave a printable wall between them.
holes = [
  box("the screen's glass", glass_u - screen_glass.x / 2 - fit, glass_v - screen_glass.y / 2 - fit, 0, glass_u + screen_glass.x / 2 + fit, glass_v + screen_glass.y / 2 + fit, 1),
  round_box("the knob's hollow", knob_u, knob_v, hollow_d, 0, 1),
  round_box("the settings button's dish", knob_u, set_v, set_cap_d + cap_ease + 2 * dish, 0, 1)
];
for (i = [0 : len(holes) - 2], j = [i + 1 : len(holes) - 1])
  assert(-min(span(holes[i][1].x, holes[i][2].x, holes[j][1].x, holes[j][2].x), span(holes[i][1].y, holes[i][2].y, holes[j][1].y, holes[j][2].y)) >= min_wall
      || span(holes[i][1].x, holes[i][2].x, holes[j][1].x, holes[j][2].x) < 0 && span(holes[i][1].y, holes[i][2].y, holes[j][1].y, holes[j][2].y) < 0,
    str("CASE CHECK: less than ", min_wall, " mm of back face is left between ", holes[i][0], " and ", holes[j][0], "."));
for (h = holes)
  assert(h[1].x >= 0 && h[1].y >= 0 && h[2].x <= Win && h[2].y <= Hin, str("CASE CHECK: ", h[0], " runs into a wall."));

// The shoe foot, against ISO 518: it goes into the smallest shoe the standard
// allows, and the body is above the space a camera has to keep clear.
foot_pad = rail_h + foot_floor;
foot_w = shoe_w;                              // the foot's block under the bottom wall: no wider than the part in the shoe
rail_w = 2 * (2.4 + rail_h);                  // the rail's widest
rail_z = [T / 2 - shoe_len / 2 + rail_blind, T / 2 + shoe_len / 2];   // where the rail runs, from the front face's outside
body_above_shoe = foot_pad + shoe_neck_h - iso518_lip_t;
assert(shoe_w < iso518_slot_w && shoe_t < iso518_slot_h && shoe_neck_w < iso518_gap_w && shoe_neck_h > iso518_lip_t,
  "CASE CHECK: the shoe foot does not go into the smallest shoe ISO 518 allows.");
assert(shoe_len <= iso518_len[1], "CASE CHECK: the shoe foot is longer than the longest shoe ISO 518 allows.");
assert(body_above_shoe > iso518_clear[1], str("CASE CHECK: the body is ", r1(body_above_shoe), " mm above the shoe's top, inside the ", iso518_clear[1],
  " mm ISO 518 lets a camera stand there."));
assert(foot_w <= iso518_slot_w, str("CASE CHECK: the foot's block is ", foot_w, " mm wide, wider than the shoe's slot, and its underside is ", r1(shoe_neck_h - iso518_lip_t),
  " mm above the shoe's top, inside the ", iso518_clear[1], " mm ISO 518 lets a camera stand beside a shoe."));
assert(rail_w + 2 * min_wall <= foot_w && shoe_len <= T, "CASE CHECK: the shoe foot does not fit under the bottom edge, or its rail does not fit in it.");
assert(screw_len - foot_floor <= rail_h + wall - min_skin, "CASE CHECK: the foot's screw would come through the bottom wall, where the cell is.");

// The lanyard eye, through the solid corner outside the knob's hollow.
eye_c = 2 * corner_r - sqrt(2) * (corner_r - eye_skin - eye_d / 2);   // where its two ends come out, from the corner
eye_at_d = knob_d0 - hollow_wall - min_skin - eye_d / 2;              // its depth: where the hollow has closed
eye_to_hollow = (2 * (wall + hollow_d / 2) - eye_c) / sqrt(2) - eye_d / 2 - (neck_d / 2 + (knob_d0 - hollow_wall - (eye_at_d - eye_d / 2)));
assert(eye_c >= corner_r && eye_to_hollow >= min_wall, "CASE CHECK: the lanyard eye does not leave a printable wall between it and the knob's hollow, or comes out on the corner's curve.");

echo(str("SIZE: ", r1(W), " x ", r1(H), " x ", r1(T), " mm. The knob's cap stands ", r1(cap_out), " mm out of the back face, and the barrel ", r1(barrel_proud), " mm out of the front face."));
echo(str("THICKNESS is set by the stack behind the screen: the screen, the shelf, the board, the sensor's board, the table and the cell, ", r1(D), " mm in all.",
  T > thick_limit ? str(" LIMIT: that is more than the ", thick_limit, " mm the owner set, and is theirs to decide (issue 27).") : ""));
echo(str("WIDTH is set by ", sets_width, "."));
echo(str("HEIGHT is set by ", sets_height, "."));
for (w = widths) echo(str("FOLLOWS: across, ", w[0], " needs ", r1(w[1]), " mm inside."));
for (h = heights) echo(str("FOLLOWS: upwards, ", h[0], " needs ", r1(h[1]), " mm inside."));
echo(str("FOLLOWS: the knob lies ", r1(knob_d0), " mm behind the back face with ", r1(knob_behind), " mm left behind it, ", r1(shaft_out), " mm of its shaft is outside, and its cap holds ", r1(cap_held), " mm of it."));
echo(lead_plugged
  ? str("LEAD: the sensor's lead is plugged. The plug adds nothing to the thickness: the board's sockets are ", sensor_socket.z, " mm tall and there is ", r1(d_cell0 - d_sen1),
        " mm under the cell, so the board lies with them clear of the cell's top edge. ",
        Hin > hin_of(sen_v0_of(false)) ? str("That makes the body ", r1(Hin - hin_of(sen_v0_of(false))), " mm taller than it would be were they not there.") : "That costs no height here.",
        " With the cell over the sockets the body would be ", r1(T_sockets_under), " mm thick.")
  : str("LEAD: the sensor's lead is soldered, since the board has no socket, and its joints lift the cell ", r1(sensor_joint), " mm off the board."));
echo(str("ISO 518: the foot's block is no wider than the shoe's slot, and the body's underside is ", r1(body_above_shoe), " mm above the shoe's top, where the standard lets a camera stand ", iso518_clear[1],
  " mm. The body reaches ", r1(max(0, W / 2 - iso518_clear[0])), " mm past the ", iso518_clear[0], " mm the standard keeps clear on each side of the shoe, where it promises nothing."));

// ---------------------------------------------------------------------------
// 4. THE PRINTED PARTS
// ---------------------------------------------------------------------------
// The model's own axes are those of ../../lightmeat.scad: z = 0 is the outside of
// the front face and z = T the outside of the back face; looking at the back
// face, x runs to the right and y up.

function z_of(d) = T - back_t - d;            // a depth, as a height in the drawing
// A flat shape, given in x and y, made solid between two depths.
module between(d0, d1) {
  translate([0, 0, T - back_t - d1]) linear_extrude(d1 - d0) children();
}
module inside() { translate([wall, wall]) children(); }   // from (u, v) to (x, y)
module outline() { offset(corner_r) offset(-corner_r) square([W, H]); }
module cavity() { inside() offset(corner_r - wall) offset(-(corner_r - wall)) square([Win, Hin]); }
module rect(u0, v0, u1, v1) { inside() translate([u0, v0]) square([u1 - u0, v1 - v0]); }
module disc(u, v, dia) { inside() translate([u, v]) circle(d = dia); }
module solid(s) { between(s[1].z, s[2].z) rect(s[1].x, s[1].y, s[2].x, s[2].y); }
module named(name) { for (s = solids) if (s[0] == name) solid(s); }

// The case's outline between two depths, the edge at the second chamfered by `c`.
module chamfered(d_in, d_out, c) {
  s = d_out > d_in ? 1 : -1;
  hull() {
    between(min(d_in, d_out - s * c), max(d_in, d_out - s * c)) outline();
    between(min(d_out - s * 0.01, d_out), max(d_out - s * 0.01, d_out)) offset(delta = -c) outline();
  }
}

// A wedge along the bottom edge of the cover's step: the lip the cover's bottom
// edge goes under, so that two screws under the top wall are enough.
hook_u = [Win / 2 - 12, Win / 2 + 12];
module hook_wedge(grow = 0) {
  hull() {
    between(front_d - hook - grow - 0.01, front_d - hook - grow) rect(hook_u[0] - grow, -rebate - 0.5, hook_u[1] + grow, -rebate);
    between(front_d - 0.01, front_d) rect(hook_u[0] - grow, -rebate - 0.5, hook_u[1] + grow, -rebate + hook + grow);
  }
}

// The back face and the four walls, and everything that stands on the back face.
module tub() {
  difference() {
    union() {
      difference() {
        union() {
          chamfered(0, -back_t, edge);
          chamfered(0, front_d, ease);
        }
        between(0, front_d + 1) cavity();
        between(D, front_d + 1) offset(delta = rebate) cavity();     // the step the cover lies in
      }
      intersection() {
        between(0, D) offset(delta = 0.5) cavity();
        tub_inside();
      }
      hook_wedge();
      foot_rail();
    }
    // The screen: a window, and behind it a pocket that locates the glass.
    between(-back_t - 1, 1) rect(glass_u - screen_view.x / 2, glass_v + screen_view_up - screen_view.y / 2, glass_u + screen_view.x / 2, glass_v + screen_view_up + screen_view.y / 2);
    between(-(screen_glass.z + 0.1), 1) rect(holes[0][1].x, holes[0][1].y, holes[0][2].x, holes[0][2].y);
    // The knob's hollow, which closes at 45 degrees to a neck round the knob's collar.
    between(-back_t - 1, well_d1 + 0.01) disc(knob_u, knob_v, hollow_d);
    translate([wall + knob_u, wall + knob_v, z_of(knob_d0 - hollow_wall)]) cylinder(d1 = neck_d, d2 = hollow_d, h = (hollow_d - neck_d) / 2);
    between(well_d1, knob_d0 + 0.01) disc(knob_u, knob_v, neck_d);
    // The settings button's hole, widening to the back face as its dish.
    between(-back_t - 1, 0.01) disc(knob_u, set_v, set_cap_d + cap_ease);
    translate([wall + knob_u, wall + set_v, T - dish]) cylinder(d1 = set_cap_d + cap_ease, d2 = set_cap_d + cap_ease + 2 * dish + 0.02, h = dish + 0.01);
    // The reading button's hole, through the top wall.
    translate([wall + read_u, wall + Hin - 1, z_of(read_d)]) rotate([-90, 0, 0]) cylinder(d = read_cap_d + cap_ease, h = wall + 2);
    for (p = posts) between(D - screw_len - 1, D + 1) disc(p.x, p.y, screw_pilot_d);
    switch_opening();
    usb_opening();
    // The foot's screw, into the rail and the bottom wall and no further.
    translate([W / 2, -rail_h - 1, T / 2]) rotate([-90, 0, 0]) cylinder(d = screw_pilot_d, h = 1 + rail_h + wall - min_skin);
    // The lanyard eye, through the bottom right corner.
    translate([W - eye_c / 2, eye_c / 2, z_of(eye_at_d)]) rotate([0, 0, 45]) rotate([0, 90, 0]) cylinder(d = eye_d, h = 2 * eye_c, center = true);
  }
}
module tub_inside() {
  // What the shelf rests on: a ledge round the screen, and the foot of the wall beside the cell.
  between(0, d_shelf0) {
    rect(-1, -1, rest, Hin + 1);
    rect(-1, -1, scr_u1, rest);
    rect(-1, Hin - rest, div_u0 - rest, Hin + 1);
  }
  named("the shelf's rest on that wall");
  named("the table's rest on that wall");
  named("the wall beside the cell");
  // On the left wall: the table's two rests, and the cell's stop between them.
  between(0, d_table0) { rect(-1, tab_v0, rest, stop_v0); rect(-1, stop_v1, rest, tab_v1); }
  between(0, d_cell0 + cell.z - 1) rect(-1, stop_v0, rest, stop_v1);
  // The block the knob's hollow is sunk in, which the knob's body sits on.
  between(0, knob_d0) rect(div_u1, -1, Win + 1, block_v1);
  // The box rests on two ledges, one each side of the settings button.
  between(0, button_stack) { rect(div_u1, block_v1, Win + 1, block_v1 + rest); rect(read_u - read_half - fit - rail, rib_v0 - rest, read_u + read_half + fit + rail, rib_v0); }
  // The reading button's switch: a rib it stands on, a block behind it and a cheek each side.
  named("the rib under the reading button");
  named("the block behind the reading button");
  for (s = [-1, 1]) between(0, read_d + read_half)
    rect(read_u + s * (read_half + fit + rail / 2) - rail / 2, rib_v0, read_u + s * (read_half + fit + rail / 2) + rail / 2, Hin - cap_flange - gap);
  // The cover's two screw posts, each joined to the top wall.
  for (p = posts) between(0, D) { disc(p.x, p.y, post_d); rect(p.x - post_d / 2, p.y, p.x + post_d / 2, Hin + 1); }
}

// The power switch's lever comes through the top wall, in a recess so that it
// ends level with the edge and cannot be knocked. A dot marks the "on" end.
slot = [switch_lever.x + switch_travel + 0.6, switch_lever.y + 0.5];
module switch_opening() {
  translate([wall + sw_u, 0, z_of(sw_d)]) {
    translate([-slot.x / 2, wall + Hin - 1, -slot.y / 2]) cube([slot.x, wall + 2, slot.y]);
    translate([-slot.x / 2 - 2, wall + Hin + switch_skin, -slot.y / 2 - 1.5]) cube([slot.x + 4, wall, slot.y + 3]);
    translate([slot.x / 2 + 2 + 1.5 * dot_d, H - dot_deep, 0]) rotate([-90, 0, 0]) cylinder(d = dot_d, h = dot_deep + 1);
  }
}

// The USB socket, through the left wall. Rounded ends, flat top and bottom.
module usb_opening() {
  open = [usb_shell.x + 2 * 0.4, usb_shell.y + 2 * 0.4];
  translate([-1, wall + usb_v, z_of(usb_d)]) rotate([0, 90, 0]) linear_extrude(wall + 2)
    offset(open.y / 2 - 0.01) square([0.02, open.x - open.y], center = true);
}

// The rail under the bottom wall that the shoe foot slides onto, and its
// profile: wider away from the wall. It runs from front to back, so that the
// rail and the foot's slot are both upright as they print; laid across, as the
// deck's is, the half of each that hangs would start in the air. The foot goes
// on from the back as far as the end of its slot, which is what takes the push
// when the meter goes into a shoe. A screw from below keeps it on.
module dovetail(grow = 0) {
  polygon([[-2.4 - grow, 0.01], [2.4 + grow, 0.01], [2.4 + rail_h + grow, -rail_h - grow], [-2.4 - rail_h - grow, -rail_h - grow]]);
}
module foot_rail() {
  difference() {
    translate([W / 2, 0, rail_z[0]]) linear_extrude(rail_z[1] - rail_z[0]) dovetail();
    // Its back end, which prints first, slopes at 45 degrees from the wall outwards.
    translate([W / 2 - rail_w, 0, rail_z[1]]) rotate([90, 0, 90]) linear_extrude(2 * rail_w)
      polygon([[0.02, 0], [-rail_h - 1, -rail_h - 1.02], [-rail_h - 1, 1], [0.02, 1]]);
  }
}

// The shelf: a plate on the rests round the screen, which holds the screen in
// its pocket through a foam pad. On it: the board between rails, over a window
// for the battery's two joints and a slot their wires leave by; the power
// switch between stops; and the tall rail and two posts that carry the sensor's
// board over the board.
module shelf() {
  difference() {
    union() {
      between(d_shelf0, d_brd0) intersection() {
        offset(delta = -fit) cavity();
        difference() {
          rect(0, 0, shelf_u1, Hin);
          rect(-1, tab_v0 - fit, rest + fit, tab_v1 + fit);                                  // the left wall's rests and stop
          rect(-1, Hin - post_d - gap, post_d + gap, Hin + 1);                                // the corner post
          rect(3, usb_v - 4.5, board_pcb.x - 2, usb_v + 4.5);                                 // the battery's joints
          rect(board_pcb.x - 3, usb_v - 1.5, shelf_u1 + 1, usb_v + 1.5);                      // and their wires
        }
      }
      // The board: a rail along each long edge, the upper one tall, and two stops at its end.
      between(d_brd0, d_brd0 + board_pcb.z) rect(2, board_v0 - fit - rail, board_pcb.x - 1, board_v0 - fit);
      named("the rail under the sensor's board");
      for (u = [5, board_pcb.x - 5]) between(d_brd0, d_sen0 - 1.5) rect(u, tall_rail[1], u + rail, tall_rail[1] + 3);   // and its two props
      for (s = [-1, 1]) between(d_brd0, d_brd0 + board_pcb.z)
        rect(board_pcb.x + fit, usb_v + s * 4.5 - 1.5, board_pcb.x + fit + rail, usb_v + s * 4.5 + 1.5);
      // The sensor's board: a post under each of its two upper holes.
      for (p = sen_posts) between(d_brd0, d_sen0) disc(p.x, p.y, post_d);
      // The power switch: a stop at each end, turned in behind its body.
      for (s = [-1, 1]) between(d_brd0, d_brd0 + switch_body.y * 0.6) {
        rect(sw_u + s * (switch_body.x / 2 + fit + rail / 2) - rail / 2, sw_v0 - fit - rail, sw_u + s * (switch_body.x / 2 + fit + rail / 2) + rail / 2, Hin - fit);
        rect(sw_u + s * (switch_body.x / 2 - 1) - 1.5, sw_v0 - fit - rail, sw_u + s * (switch_body.x / 2 - 1) + 1.5, sw_v0 - fit);
      }
    }
    for (p = sen_posts) between(d_sen0 - (screw_len - sensor_pcb.z) - 0.5, d_sen0 + 1) disc(p.x, p.y, screw_pilot_d);
  }
}

// The table: a plate over the board, on the wall beside the cell, on the left
// wall's two rests by a tab, and on a leg. The cell lies on it. Two pads under
// it keep the board from lifting off the shelf.
module table() {
  difference() {
    union() {
      between(d_table0, d_cell0) intersection() {
        offset(delta = -fit) cavity();
        union() { rect(0, 0, div_u0 - fit, table_v1); rect(0, table_v1 - 0.01, sen_u0 - gap, tab_v1); }
      }
      between(d_brd0, d_table0) disc(leg.x, leg.y, 3);
      named("the table's pad at the board's USB end");
      named("the table's pad at the board's other end");
    }
    between(d_table0 - 1, d_cell0 + 1) rect(-1, stop_v0 - fit, rest + fit, stop_v1 + fit);   // the cell's stop
  }
}

// The box: its floor backs the settings button's switch, its two walls reach
// the cover, which takes the press, and it holds the five small parts. It is
// open towards the stack, where the wires come in, and each wall has a notch.
module small_parts_box() {
  difference() {
    union() {
      named("the box's floor");
      named("the box's lower wall");
      named("the box's upper wall");
    }
    between(D - fit - 4, D) rect(knob_u - 2.5, box_v0 - 1, knob_u + 2.5, box_v1 + 1);
  }
}
// The knob's pad: a bar across the back of the knob, between its two rows of
// terminals, that the cover holds it on its seat by. The knob has no nut.
module knob_pad() { named("the knob's pad"); }

// The front face. It lies in the step in the walls, its bottom edge under the
// lip, and the barrel stands on it. Its inside is flat, so it prints inside down.
module cover() {
  difference() {
    union() {
      between(D, front_d) offset(delta = rebate - fit) cavity();
      if (barrel_proud > 0) between(front_d, mouth_d) disc(tube_u, tube_v, barrel_d);
    }
    between(D - 1, front_d + 0.01) disc(tube_u, tube_v, tube_d + 2 * fit);
    between(front_d, mouth_d + 1) disc(tube_u, tube_v, barrel_bore);
    for (p = posts) {
      between(D - 1, front_d + 1) disc(p.x, p.y, screw_clear_d);
      translate([wall + p.x, wall + p.y, -0.01]) cylinder(d1 = screw_head.x, d2 = screw_clear_d, h = (screw_head.x - screw_clear_d) / 2);
    }
    hook_wedge(fit);
    translate([wall + mark_at.x, wall + mark_at.y, -0.01]) linear_extrude(mark_deep) mirror([1, 0, 0]) mark(mark_w);
  }
}
// The mark, in one colour: the cut of meat with the bone cut out of it. It is
// beside the barrel, level with it or as near to that as the cover's screw lets
// it be: the cut of meat reaches 0.35 of the mark's width above its middle. It
// is mirrored in the model so that it reads from the front.
mark_at = [tube_u + barrel_d / 2 + 3 + mark_w / 2, min(tube_v, posts[1].y - screw_head.x / 2 - gap - 0.35 * mark_w)];
module mark(width) {
  scale(width / 96) translate([-48, -48]) difference() {
    import("../../../docs/mark.svg", dpi = 25.4);   // so that one of the drawing's units is 1 here
    translate([mark_bone[0], 96 - mark_bone[1]]) difference() { circle(mark_bone[2]); circle(mark_bone[3]); }
  }
}

// A tube: a plug with the bore, grooved inside as in ../../lightmeat.scad. Its
// body goes through the front face to just off the sensor, and it stops on the
// step in the barrel. The 30 degree one fills the barrel to its mouth. The
// second is shorter, so its mouth is down inside the barrel, whose bore is wide
// enough not to narrow what it lets in.
module tube(angle = tube_angle) {
  mouth = part_d + tube_len(angle);
  long = mouth - tube_d0;
  grooves = floor(long / 1.2);
  pitch = long / grooves;
  translate([wall + tube_u, wall + tube_v, z_of(mouth)]) rotate_extrude() difference() {
    union() {
      square([barrel_bore / 2 - fit, mouth - front_d]);
      square([tube_d / 2, long]);
    }
    translate([0, -1]) square([tube_bore_d / 2, long + 2]);
    for (i = [0 : grooves - 1])
      translate([tube_bore_d / 2, i * pitch])
        polygon([[-0.01, 0.1], [tube_groove, pitch / 2], [-0.01, pitch - 0.1]]);
  }
}

// The shoe foot: the shoe's profile, a slot for the tub's rail, open at the back
// and closed at the front, and a hole for its screw, whose head goes up inside
// the foot to lie against its floor.
module foot() {
  translate([W / 2, 0, T / 2]) difference() {
    translate([0, 0, -shoe_len / 2]) linear_extrude(shoe_len) {
      translate([-foot_w / 2, -foot_pad]) square([foot_w, foot_pad - fit]);
      translate([-shoe_neck_w / 2, -foot_pad - shoe_neck_h]) square([shoe_neck_w, shoe_neck_h + 0.01]);
      translate([-shoe_w / 2, -foot_pad - shoe_neck_h - shoe_t]) square([shoe_w, shoe_t + 0.01]);
    }
    translate([0, 0, -shoe_len / 2 + rail_blind - fit]) linear_extrude(shoe_len) dovetail(fit);
    rotate([90, 0, 0]) cylinder(d = screw_clear_d, h = foot_pad + shoe_neck_h + shoe_t + 1);
    translate([0, -foot_pad, 0]) rotate([90, 0, 0]) cylinder(d = screw_head.x + 0.4, h = shoe_neck_h + shoe_t + 1);
  }
}

// A button's cap, standing on its rim: the rim stays inside the case, and has a
// socket for the switch's stem.
module button_cap(dia, tall) {
  difference() {
    union() {
      cylinder(d = dia + 2 * cap_flange, h = cap_flange);
      cylinder(d = dia, h = cap_flange + tall);
    }
    translate([0, 0, -0.01]) cylinder(d = button_stem_d + 0.2, h = cap_socket + 0.01);
  }
}
module set_cap() { translate([wall + knob_u, wall + set_v, z_of(cap_flange)]) button_cap(set_cap_d, back_t); }
module read_cap() { translate([wall + read_u, wall + Hin - cap_flange, z_of(read_d)]) rotate([-90, 0, 0]) button_cap(read_cap_d, wall + read_cap_proud); }

// The knob's cap: a cylinder that stands in the hollow, pushed onto the 6 mm shaft's flat.
module knob_cap() {
  difference() {
    between(-back_t - cap_out, cap_d1) disc(knob_u, knob_v, cap_d);
    between(-back_t - shaft_out, cap_d1 + 0.01) intersection() {
      disc(knob_u, knob_v, knob_shaft.x + 0.2);
      rect(knob_u - 4, knob_v - 4, knob_u + 4, knob_v + knob_shaft.x / 2 - 1.5 + 0.1);
    }
  }
}

// One small print to find the fits before the case is printed: the tube's hole
// at three clearances, the knob's hole, the settings button's hole in its dish,
// and the hole a screw cuts its thread in.
module fit_test() {
  difference() {
    cube([61, 16, cover_t]);
    for (i = [0 : 2]) translate([7 + i * 11, 8, -1]) cylinder(d = tube_d + 2 * (0.05 + i * 0.1), h = cover_t + 2);
    translate([39.5, 8, -1]) cylinder(d = neck_d, h = cover_t + 2);
    translate([46, 8, -1]) cylinder(d = screw_pilot_d, h = cover_t + 2);
    translate([54, 8, -1]) cylinder(d = set_cap_d + cap_ease, h = cover_t + 2);
    translate([54, 8, -0.01]) cylinder(d1 = set_cap_d + cap_ease + 2 * dish, d2 = set_cap_d + cap_ease, h = dish);
  }
}

// The bought parts, as plain blocks, for the pictures. `names` picks them.
module bought_parts(names) {
  for (s = bought) if (names == [] || len([for (n = names) if (n == s[0]) 1]) > 0) solid(s);
}
behind_face = ["the screen", "the settings button", "the reading button", "the knob"];
on_shelf = ["the board", "the power switch"];
on_board = ["the sensor's board", "the sensor", "the sensor's left socket", "the sensor's right socket", "the plug of the sensor's lead"];
on_table = ["the cell", "the cell's plug"];
in_box = ["the battery's three small parts", "the two resistors from the 5V pin to D2"];
module knob_shaft_block() { between(-back_t - shaft_out, knob_d0) disc(knob_u, knob_v, knob_shaft.x); }
module usb_block() {
  translate([wall - usb_past_edge, wall + usb_v - usb_shell.x / 2, z_of(usb_d) - usb_shell.y / 2]) cube([usb_past_edge, usb_shell.x, usb_shell.y]);
}
// What shows from outside that is not printed: the screen's glass and the power switch's lever.
module shows() {
  color(glass_colour) between(-screen_glass.z, 0)
    rect(glass_u - screen_glass.x / 2, glass_v - screen_glass.y / 2, glass_u + screen_glass.x / 2, glass_v + screen_glass.y / 2);
  color(bone) translate([wall + sw_u - switch_travel / 2 - switch_lever.x / 2, wall + Hin, z_of(sw_d) - switch_lever.y / 2])
    cube([switch_lever.x, switch_lever.z, switch_lever.y]);
  color(bought_colour) usb_block();
}

// Single parts come out the way up they should be printed.
if (part == "tub") translate([0, H, T]) rotate([180, 0, 0]) tub();
else if (part == "shelf") translate([0, H, z_of(d_shelf0)]) rotate([180, 0, 0]) shelf();
else if (part == "table") translate([0, 0, -z_of(d_cell0)]) table();
else if (part == "box") translate([0, H, z_of(button_stack)]) rotate([180, 0, 0]) small_parts_box();
else if (part == "knob_pad") translate([0, 0, -z_of(D - fit)]) knob_pad();
else if (part == "cover") translate([0, H, z_of(D)]) rotate([180, 0, 0]) cover();
else if (part == "tube") translate([0, 0, -z_of(mouth_d)]) tube();
else if (part == "tube_45") translate([0, 0, -z_of(mouth2_d)]) tube(second_angle);
else if (part == "foot") translate([0, 0, shoe_len / 2 - T / 2]) foot();
else if (part == "knob_cap") translate([0, H, T + cap_out]) rotate([180, 0, 0]) knob_cap();
else if (part == "read_cap") button_cap(read_cap_d, wall + read_cap_proud);
else if (part == "set_cap") button_cap(set_cap_d, back_t);
else if (part == "fit_test") fit_test();
else if (part == "closed") {
  color(tub_colour) tub();
  color(cover_colour) cover();
  color(tube_colour) tube();
  color(foot_colour) foot();
  color(bone) knob_cap();
  color(pink) read_cap();
  color(tube_colour) set_cap();
  shows();
}
else if (part == "inside") {
  // The tub from the front with the cover off: the cell on the table, the sensor's board, and the box.
  color(tub_colour) tub();
  color(inner_colour) { shelf(); table(); small_parts_box(); knob_pad(); }
  if (show_bought) color(bought_colour) { bought_parts([]); usb_block(); }
  color(foot_colour) foot();
}
else {
  // Pulled apart along the depth, to show the order it goes together in.
  color(bone) translate([0, 0, 14]) knob_cap();
  color(tube_colour) translate([0, 0, 8]) set_cap();
  color(pink) translate([0, 8, 0]) read_cap();
  color(tub_colour) tub();
  if (show_bought) color(bought_colour) translate([0, 0, -16]) { bought_parts(behind_face); knob_shaft_block(); }
  color(inner_colour) translate([0, 0, -24]) shelf();
  if (show_bought) color(bought_colour) translate([0, 0, -32]) { bought_parts(on_shelf); usb_block(); }
  if (show_bought) color(bought_colour) translate([0, 0, -42]) bought_parts(on_board);
  color(inner_colour) translate([0, 0, -52]) { table(); small_parts_box(); knob_pad(); }
  if (show_bought) color(bought_colour) translate([0, 0, -62]) { bought_parts(on_table); bought_parts(in_box); }
  color(cover_colour) translate([0, 0, -78]) cover();
  // The two tubes stand in front of the cover and not under it, where this view would hide them.
  color(tube_colour) translate([0, -tube_v - 6, -78]) tube();
  color(tube_colour) translate([-16, -tube_v - 6, -78]) tube(second_angle);
  color(foot_colour) translate([0, -12, 0]) foot();
}
