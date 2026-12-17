// SPDX-License-Identifier: CERN-OHL-S-2.0

// THE BOUGHT PARTS, each described once by its own sizes. Every trial in
// ../trials/ includes this file and works its case out from it, so to try a
// different part its numbers are changed here and nowhere else. README.md,
// beside this file, says which parts these are, what else has been ordered or
// considered, and which sizes have been measured: so far, none. Each is from a
// maker's drawing or a part's name unless marked.
//
// Units are millimetres.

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

/* [Battery: a 602030 cell, 300 mAh, settled on 2026-12-18. Not ordered] */
cell = [32.0, 20.0, 6.0];            // long, wide, thick: from the cell's name, which is its thickness, width and length,
                                     // but 32 long and not 30, as some sellers give it (README.md); not measured

/* [Tube] */
tube_angle = 30;                     // the metering angle, as a full cone (decided in issue 37)
tube_bore_d = 6;

/* [Shoe foot: the standard flash shoe, as in ../lightmeat.scad, not checked] */
shoe_w = 18.4;
shoe_t = 1.9;
shoe_neck_w = 12.3;
shoe_neck_h = 2.2;
shoe_len = 18;
