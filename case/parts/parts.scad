// SPDX-License-Identifier: CERN-OHL-S-2.0

// THE BOUGHT PARTS, each described once by its own sizes. Every trial in
// ../trials/ includes this file and works its case out from it, so to try a
// different part its numbers are changed here and nowhere else. README.md,
// beside this file, says which parts these are, what else has been ordered or
// considered, and which sizes have been measured: so far, none. Each is from a
// maker's drawing or a part's name unless marked.
//
// A figure's comment names where it is from. "No source" marks one that is a
// guess, or that was carried over from an older model, and is not to be built
// on until it has one. JST's two sheets were downloaded on 2026-12-18 and read
// as extracted text: https://www.jst-mfg.com/product/pdf/eng/ePH.pdf and
// https://www.jst-mfg.com/product/pdf/eng/eSH.pdf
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
sensor_part_out = 0.45;              // the sensor's sensitive part, off the middle of the sensor towards that long edge. Vishay's sheet
                                     // draws it 1.95 mm from the edge the legs are on, on a face 3.0 mm wide; that the legs are on
                                     // the side away from the board's edge was read off Adafruit's drawing by eye. That face is
                                     // 2.35 mm wide in sensor_chip, above: which of the sensor's two short sizes is its height
                                     // is in doubt (issue 27), and this figure is taken as it is whichever that turns out to be
sensor_part_down = 0;                // the sensitive part below the sensor's top. No source: it is not in Vishay's sheet or note
sensor_holes = [20.32, 12.7];        // the four fixing holes' centres apart: 0.80 x 0.50 inch on Adafruit's drawing
sensor_socket = [6.0, 4.25, 2.95];   // each of the board's two sockets for a plugged lead, a JST SM04B-SRSS-TB: across, deep, tall
                                     // (JST's SH sheet). One is at the middle of each short end, on the sensor's side, facing
                                     // outwards (Adafruit's drawing, by eye). [0, 0, 0] is a board that has none
sensor_plug = [7.0, 6.25];           // the lead's plug, a JST SHR-04V-S-B: across its two catches, and how deep the socket and the
                                     // plug are together (JST's SH sheet)
sensor_joint = 1.0;                  // how far a wire soldered to the board stands off it, where there is no socket. No source

/* [Knob: Bourns PEC11R with push switch, 15 mm shaft] */
knob_body = [14.0, 13.4, 6.5];       // across its side lugs, across the other way, deep
knob_pins = 2.0;                     // its terminals behind the body, once bent over (3.5 straight)
knob_bush = [7.0, 5.0];              // the threaded collar: diameter, length
knob_shaft = [6.0, 15.0];            // diameter, and length from the front of the body
// To try on a bench, and not drawn: a knob with a 10 mm shaft, Same Sky's RIC11-22S10D5S-TH, looked for so that the knob's
// cap could stand lower. Issue 27 says of it that it has no thread to fix it by, that it has 20 clicks a turn, and that its
// sheet asks for at least 0.5 mA through each contact, which nobody has checked the board gives. Those three have no source
// here: its sheet, https://www.sameskydevices.com/product/resource/ric11.pdf, refused the request on 2026-12-18, so its
// body's and its collar's sizes are not known either. This knob's 24 clicks a turn are from Bourns' sheet
// (docs/research/case-design.md, section 3).
// It is not a change of knob_shaft alone. The landscape trial lets the knob in as far as the case is deep, and with
// knob_shaft = [6.0, 10.0] and nothing else changed it stops (run on 2026-12-18): its cap would hold 4.7 mm of the shaft
// where 5 mm is the least, and with that allowed the shaft ends 2.6 mm short of the outside of the back face. A shorter
// shaft lowers the cap only if the knob is let in less, which that trial does not yet do.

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
cell_lead = 1.5;                     // room at the cell's end for its lead to turn. JST's PH sheet gives 1.5 mm as the thickest
                                     // wire its plug takes; that this cell's lead is such a wire is not known
cell_plug = [11.4, 5.9, 4.5];        // the cell's plug in the socket it is plugged into: long, wide, thick. JST's PH sheet: a
                                     // PHR-2 plug in a B2B-PH-K-S socket is 8 mm tall, the socket's two legs, which the lead
                                     // to the board is soldered to, are 3.4 mm more, and the socket is 5.9 x 4.5 mm. That
                                     // the cell comes with a PHR-2 is not known: no cell is ordered

/* [The battery's three small parts, and the two resistors from the 5V pin to D2 (issue 73). All have wire legs] */
resistor = [6.5, 2.5];               // long, across. No source: the usual size of a quarter-watt resistor, and none is chosen
capacitor = [5.0, 2.5, 5.0];         // no source: a small ceramic capacitor, and none is chosen

/* [Screws: M2, self-tapping, 6 mm long. No source: these are the deck's figures, and no screw is chosen] */
screw_pilot_d = 1.6;                 // the hole a screw cuts its thread in
screw_clear_d = 2.4;                 // the hole it passes through
screw_head = [4.2, 1.5];             // across, tall
screw_len = 6;

/* [Tube] */
tube_angle = 30;                     // the metering angle, as a full cone (decided in issue 37)
tube_bore_d = 6;

/* [The camera's shoe, by ISO 518:2006. Read off the standard's drawings by eye: docs/research/standards.md, section 3] */
iso518_slot_w = 18.6;                // the slot's width: 18.6, +0.2 -0
iso518_slot_h = 2.0;                 // its height: 2, +0.15 -0
iso518_gap_w = 12.5;                 // the opening between its lips: 12.5, +0.4 -0
iso518_lip_t = 1.5;                  // the lips' thickness, at most
iso518_len = [14, 19];               // its length: 16, +3 -2
iso518_clear = [25, 2.0];            // what a camera keeps clear (Area A): this far to each side of the shoe's centre line,
                                     // nothing stands more than this above the shoe's top

/* [Shoe foot. ISO 518 gives the foot no sizes, so each is the shoe's smallest, above, less a little room. Not tried in a shoe] */
shoe_w = 18.4;                       // 0.2 less than the slot
shoe_t = 1.9;                        // 0.1 less than the slot's height, which is tight: the research suggests trying 1.8
shoe_neck_w = 12.3;                  // 0.2 less than the opening
shoe_neck_h = 2.2;                   // 0.7 more than the thickest lips
shoe_len = 18;                       // within the shoe's longest, and 4 longer than its shortest, which the standard allows for
