// SPDX-License-Identifier: CERN-OHL-S-2.0

// The lightmeat case. Units are millimetres. See docs/spec-v1.md, "Case".
//
// The meter is a flat slab. Its front face (z = 0) points at the scene and
// carries the sensor behind the tube. Its back face (z = case_t) points at the
// user and carries the screen, the knob and the reading button. Looking at the
// back face, x runs to the right and y runs up.
//
// Every size is a named number. The parts' sizes are typical values, NOT
// measured from real parts: check them with calipers before printing.
//
// Choose what to draw, or run case/build.sh to export everything:
part = "assembly";  // assembly | tray | lid | tube | foot

// The picture of the assembly gives each part its own tone of the case's
// black, to tell them apart. build.sh passes these from the project's colours
// (docs/brand.md); the values here are for opening this file by hand.
tray_colour = "#383634";
lid_colour = "#55514e";
tube_colour = "#1c1a1b";
foot_colour = "#6b6762";

$fn = 64;

/* [Case] */
case_w = 76;     // width
case_h = 44;     // height
case_t = 24;     // thickness, front face to back face
wall = 2;        // the tray's walls and front face
lid_t = 2.5;     // the back face
corner_r = 4;
fit = 0.15;      // clearance between parts that slide together

/* [Screws: M2 self-tapping, 6 mm long] */
pilot_d = 1.6;   // hole a screw cuts its thread into
clear_d = 2.4;   // hole a screw passes through
head_d = 4.2;
post_d = 5.5;
post_inset = 4.5;

/* [Screen: 0.96 inch OLED module] */
oled_pcb = [27.3, 27.8];
oled_hole_pitch = [23.5, 23.8];  // its four mounting holes
oled_glass = [27, 19.6];         // the glass, which sits in a pocket
oled_glass_h = 1.6;              // how far the glass stands above its board
oled_view = [23.5, 12.5];        // the window the lit part of the screen shows through
oled_view_up = 2.0;              // the window's centre above the board's centre
oled_pos = [20, case_h / 2];     // the board's centre on the back face

/* [Knob: EC11 rotary encoder] */
knob_hole_d = 7.4;
knob_pos = [58, 30];

/* [Reading button: 6 mm tactile switch] */
button_body = 6.2;
button_plunger_d = 3.8;
button_pos = [58, 11];

/* [Board: Seeed XIAO ESP32-S3] */
board = [21, 17.8, 1.2];
board_lift = 1.2;         // gap under the board
usb = [9.4, 3.6];         // the opening for the USB-C plug
usb_above_board = 1.7;    // the connector's centre above the board's top

/* [Sensor and tube] */
sensor_board = [18, 13];
tube_angle = 45;          // the metering angle, as a full cone
tube_bore_d = 6;
tube_outer_d = 10;
tube_flange_d = 13;
tube_flange_t = 1;
tube_groove = 0.4;        // depth of the grooves that cut reflections
sensor_pos = [case_w / 2, case_h / 2];

/* [Battery] */
battery = [20, 35];
battery_x = 51;           // its left side

/* [Shoe foot: the standard flash shoe] */
shoe_w = 18.4;
shoe_t = 1.9;
shoe_neck_w = 12.3;
shoe_neck_h = 2.2;
shoe_len = 18;
foot_pad_t = 4.5;
foot_screw_gap = 16;

// The tube's length follows from its bore and the angle: a sensor at its inner
// end sees a cone that just fills the opening.
tube_len = (tube_bore_d / 2) / tan(tube_angle / 2);
sensor_z = tube_len - tube_flange_t;  // where the sensor sits, above the front face
tray_t = case_t - lid_t;
// How far the screen's glass ends up below the back surface.
screen_recess = lid_t - oled_glass_h - 0.1;

module slab(w, h, t, r) {
  linear_extrude(t) offset(r) offset(-r) square([w, h]);
}

module at_corners() {
  for (x = [post_inset, case_w - post_inset], y = [post_inset, case_h - post_inset])
    translate([x, y, 0]) children();
}

// The front half: front face, walls, and everything that lies against the front.
module tray() {
  board_y = case_h / 2;
  board_z = wall + board_lift;
  difference() {
    union() {
      difference() {
        slab(case_w, case_h, tray_t, corner_r);
        translate([wall, wall, wall])
          slab(case_w - 2 * wall, case_h - 2 * wall, tray_t, corner_r - wall);
      }
      at_corners() cylinder(d = post_d, h = tray_t);

      // The sensor sits face down on this block, over the end of the tube.
      translate([sensor_pos.x, sensor_pos.y, 0]) {
        translate([-sensor_board.x / 2 - 1.5, -sensor_board.y / 2 - 1.5, 0])
          cube([sensor_board.x + 3, sensor_board.y + 3, sensor_z + 1.5]);
      }

      // Rails the board lies between, with strips that hold it off the floor.
      translate([wall, board_y, 0]) {
        for (side = [-1, 1])
          translate([0, side * (board.y / 2 + fit + 0.6) - 0.6, 0])
            cube([board.x + 1, 1.2, board_z + board.z + 1]);
        translate([board.x + fit, -board.y / 2, 0]) cube([1.2, board.y, board_z + board.z + 1]);
        for (x = [3, board.x - 5])
          translate([x, -board.y / 2, 0]) cube([2, board.y, board_z]);
      }

      // A low fence that keeps the battery against the right-hand wall.
      translate([battery_x - 1.2, (case_h - battery.y) / 2 + 4, 0]) cube([1.2, battery.y - 8, wall + 4]);

      // The lanyard eye, at the top right.
      translate([case_w - corner_r, case_h - 11, 0]) slab(corner_r + 5, 7, 4, 2);
    }

    // The tube plug presses in from the front.
    translate([sensor_pos.x, sensor_pos.y, -1]) cylinder(d = tube_outer_d + 2 * fit, h = sensor_z + 1);
    // The pocket the sensor board drops into.
    translate([sensor_pos.x - sensor_board.x / 2 - fit, sensor_pos.y - sensor_board.y / 2 - fit, sensor_z])
      cube([sensor_board.x + 2 * fit, sensor_board.y + 2 * fit, 10]);

    at_corners() translate([0, 0, wall]) cylinder(d = pilot_d, h = tray_t);

    // The USB-C port, through the left wall.
    translate([-1, board_y, board_z + board.z + usb_above_board])
      rotate([0, 90, 0]) linear_extrude(wall + 2)
        offset(usb.y / 2 - 0.01) square([0.02, usb.x - usb.y], center = true);

    // Two screws go down through the bottom wall into the shoe foot.
    for (side = [-1, 1])
      translate([case_w / 2 + side * foot_screw_gap / 2, -1, case_t / 2])
        rotate([-90, 0, 0]) cylinder(d = clear_d, h = wall + 2);

    translate([case_w + 2, case_h - 7.5, -1]) cylinder(d = 2.6, h = 6);
  }
}

// The back half: the back face, with the screen, the knob and the reading button.
module lid() {
  glass_pocket = oled_glass_h + 0.1;
  translate([0, 0, tray_t]) difference() {
    union() {
      slab(case_w, case_h, lid_t, corner_r);
      // A lip that sits inside the tray's walls and locates the lid.
      translate([0, 0, -1.2]) difference() {
        translate([wall + fit, wall + fit, 0])
          slab(case_w - 2 * (wall + fit), case_h - 2 * (wall + fit), 1.2, corner_r - wall);
        translate([wall + fit + 1.2, wall + fit + 1.2, -1])
          slab(case_w - 2 * (wall + fit + 1.2), case_h - 2 * (wall + fit + 1.2), 3, 1);
        at_corners() cylinder(d = post_d + 1, h = 3, center = true);
      }
      // Pins that go through the screen's four mounting holes.
      for (x = [-1, 1], y = [-1, 1])
        translate([oled_pos.x + x * oled_hole_pitch.x / 2, oled_pos.y + y * oled_hole_pitch.y / 2, -2.5])
          cylinder(d = 1.8, h = 2.5);
      // A fence that locates the reading button's body.
      translate([button_pos.x, button_pos.y, -2]) difference() {
        translate([-button_body / 2 - 1, -button_body / 2 - 1, 0]) cube([button_body + 2, button_body + 2, 2]);
        translate([-button_body / 2, -button_body / 2, -1]) cube([button_body, button_body, 4]);
      }
    }

    // The screen: its glass sits in a pocket, and shows through a window.
    translate([oled_pos.x, oled_pos.y, 0]) {
      translate([-oled_glass.x / 2, -oled_glass.y / 2, -1]) cube([oled_glass.x, oled_glass.y, glass_pocket + 1]);
      translate([-oled_view.x / 2, oled_view_up - oled_view.y / 2, -1]) cube([oled_view.x, oled_view.y, lid_t + 2]);
    }
    translate([knob_pos.x, knob_pos.y, -1]) cylinder(d = knob_hole_d, h = lid_t + 2);
    translate([button_pos.x, button_pos.y, -1]) cylinder(d = button_plunger_d, h = lid_t + 2);

    at_corners() {
      translate([0, 0, -2]) cylinder(d = clear_d, h = lid_t + 3);
      translate([0, 0, lid_t - 1.2]) cylinder(d1 = clear_d, d2 = head_d, h = 1.21);
    }
  }
}

// The tube: a plug with a flange that stops it at the front face. The bore has
// grooves cut into its wall, so they scatter stray light without narrowing the
// cone the sensor sees.
module tube() {
  grooves = floor(tube_len / 1.2);
  pitch = tube_len / grooves;
  translate([sensor_pos.x, sensor_pos.y, -tube_flange_t]) rotate_extrude() difference() {
    union() {
      square([tube_flange_d / 2, tube_flange_t]);
      square([tube_outer_d / 2, tube_len]);
    }
    translate([0, -1]) square([tube_bore_d / 2, tube_len + 2]);
    for (i = [0 : grooves - 1])
      translate([tube_bore_d / 2, i * pitch])
        polygon([[-0.01, 0.1], [tube_groove, pitch / 2], [-0.01, pitch - 0.1]]);
  }
}

// The shoe foot, under the bottom edge. It slides into a flash shoe from behind.
module foot() {
  translate([case_w / 2, 0, (case_t - shoe_len) / 2]) difference() {
    linear_extrude(shoe_len) {
      translate([-foot_screw_gap / 2 - 5, -foot_pad_t]) square([foot_screw_gap + 10, foot_pad_t]);
      translate([-shoe_neck_w / 2, -foot_pad_t - shoe_neck_h]) square([shoe_neck_w, shoe_neck_h + 0.01]);
      translate([-shoe_w / 2, -foot_pad_t - shoe_neck_h - shoe_t]) square([shoe_w, shoe_t + 0.01]);
    }
    for (side = [-1, 1])
      translate([side * foot_screw_gap / 2, 1, shoe_len / 2]) rotate([90, 0, 0]) cylinder(d = pilot_d, h = foot_pad_t + 0.5);
  }
}

// Single parts come out the way up they should be printed.
if (part == "tray") tray();
else if (part == "lid") translate([0, case_h, case_t]) rotate([180, 0, 0]) lid();
else if (part == "tube") tube();
else if (part == "foot") foot();
else {
  // Pulled apart, to show how it goes together.
  color(tray_colour) tray();
  color(lid_colour) translate([0, 0, 22]) lid();
  color(tube_colour) translate([0, 0, -14]) tube();
  color(foot_colour) translate([0, -10, 0]) foot();
}
