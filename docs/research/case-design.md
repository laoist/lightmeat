# Case design research: clean, printable without supports, easy to build, and following its parts

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

Gathered on 2026-12-16 for [issue 19](https://github.com/laoist/lightmeat/issues/19). It answers one question: what should the physical meter be, so that it looks modern and clean, prints on an ordinary printer without supports, goes together easily, is no bulkier than it has to be, and is modelled so that a slightly different part is a change of a few numbers. It is research only. [`case/lightmeat.scad`](../../case/lightmeat.scad) and the build guide are as they were. The rough models are in [`case/trials/`](../../case/trials/), marked as trials.

Since then: on 2026-12-17 the trial model moved to [`case/trials/deck/`](../../case/trials/deck/), and the bought parts' sizes to [`case/parts/parts.scad`](../../case/parts/parts.scad), which every trial now shares. That file has the parts as they are now, a 300 mAh cell and the 30° tube, so the three pictures below show the deck at 58.4 × 47.2 × 23.3 mm and not at the 59.2 × 44.7 × 19.3 mm this page speaks of, and `example.sh` starts from that size. With the parts this page was written for, given on the command line, the model still comes to 59.2 × 44.7 × 19.3 mm. One other layout is beside it, the landscape, which was drawn in full on 2026-12-18 for [issue 27](https://github.com/laoist/lightmeat/issues/27); five more were tried as mock-ups and removed, and what each showed is kept: [`case/trials/README.md`](../../case/trials/README.md). `case/trials/build.sh --print` now puts the deck's print files in `print/deck/`. Drawing the landscape showed one thing section 5 has wrong: the rail for the shoe foot is wider away from the wall, so laid across the bottom wall as the deck has it, its lower half would start in the air, and so would the upper lip of the foot's slot. The deck is left as it was.

**Nothing here has been printed, and no part has been measured in the hand.** Every size of a bought part is from its maker's drawing, or is marked as not known.

How it was checked:

- **The bought parts.** Each maker's data sheet or drawing was downloaded on the day and read as extracted text, or looked at as a picture where the sizes are only in a drawing: the board [1], the screen's panel [2], the sensor board [3] and the sensor [4], the knob [5][6][7], the push switch [8], the slide switch [9], the cell [10]. Where a size is read off a drawing by eye, it says so.
- **Comparable things.** Each page was opened on the day through a tool that fetches a page and answers questions about it. Words in quotation marks from those are as the tool returned them and were not checked against the page by eye. They are marked (s) in the sources. What was seen only as a search result's summary is marked (n).
- **The trial model.** It was built with OpenSCAD 2026.10.11 on the day: every part exports as a closed solid with no error or warning, the three pictures below are its output, and the worked example in section 8 is the output of [`case/trials/deck/example.sh`](../../case/trials/deck/example.sh). That the model builds says nothing about whether it prints or fits.
- **The case as it is.** Its sizes are from `case/lightmeat.scad` and [`docs/build.md`](../build.md).
- Sums marked "my sum" are mine, and so is anything marked "my reading" or "my judgement".

The case is taken to be printed with a 0.4 mm nozzle in 0.2 mm layers, in PETG, on a bed of about 250 mm, with up to four materials in one print.

The glossary's word for the meter's rotary control is the **knob**, and this file uses it for the control as it is today. Other forms of that control are described by what they are. Other makers' own words for their own parts are in quotation marks.

## Headline

**Turn the case round: make the back face and the four walls one part, and put everything in from the open front.** A flat plate, here called the deck, lies across the middle. Behind it are the screen, the two buttons and the power switch; on it are the cell, the board and the sensor; the front face closes it with two screws. No wire crosses the split, nothing is glued, each of the eight printed parts prints flat with no supports, and the back face, the one people look at, is printed against the bed with no screw, seam or layer line on it.

**It comes to 59 × 45 × 19 mm, against 76 × 44 × 24 mm today**: 51 cm³ against 80 (my sum). The spec aimed at 65 × 40 × 20.

**The knob is longer than the case is thick, and that is the bulk that is left.** Today's knob is 15 mm of shaft on a 6.5 mm body. Whatever the case's thickness, the meter is about 28 mm deep where the knob stands. No thumbwheel was found that is still made, has a push and can be wired by hand, so the recommendation is to keep the knob, sink its body as deep as the case allows, and give it a low, wide cap.

**The model can follow its parts, and the trial does.** One file describes each bought part once, works the case out from those, and stops with a sentence when something does not fit. A cell 1.8 mm thicker makes the case 1.7 mm thicker, lifts the sensor to meet the tube and sinks the knob, with no other number touched.

**Stay with OpenSCAD.**

![The trial model's back face: the screen's window at the left, a small black settings button beside it, a pink reading button at the lower right and a bone knob above it; the shoe foot under the bottom edge](../../case/trials/deck/back.png)

## 1. How comparable things are built

Little is written down. Open projects publish their case as files and say almost nothing about how it is split, joined or printed.

| Thing | How it is split and joined | How the parts are held | Printing |
|---|---|---|---|
| An open shoe-mount meter on an ESP32-C3 board: VEML7700, 0.96" OLED, two 6 × 6 push buttons, a rotary control, a slide switch, a separate charging board [11] (s) | Not stated. The case is a slicer's project file and a STEP file | "Install the OLED, push buttons, rotary control, and switch in their corresponding case openings"; "Make sure glue or case parts do not obstruct the sensor" | The saved profile "uses PETG, a 0.4 mm nozzle, and 0.12 mm layers". Supports and orientation not stated |
| An open meter on its own circuit board, with a three-way switch and a TSL2591 [12] (s) | "two shells that fit together nicely", "held together with bolts": four M2 screws into brass inserts melted into the front shell | The front shell holds the board "tightly". The shoe is a bought adapter on a 1/4" insert, or printed into the rear shell, of which the author says "I cannot guarantee that the mount will be super strong" | Not stated, beyond PLA being too weak for the printed shoe |
| An open meter with LEDs and no screen [13] (s) | The circuit board is the lid: "The PCB attaches to the case using five M1.6 4mm countersunk screws" | A piece of clear acrylic "glued in place over the sensor window" | "It's best to use multi-jet fusion, as PLA and ABS are usually not very light tight. (You could use PLA/ABS and then paint the inside of the case black.)" |
| An open meter on a Raspberry Pi Pico with an OLED and a rotary control [14] (s) | Not stated | "squeeze the parts into an enclosure" | Not stated |
| A printed remote with a rotary control, a board and a cell, from a parts maker's guide [15] (s) | Three parts: "a mounting bracket, a top lid and a main body". "The lid snap fits onto the main body" | The board and the rotary control's own breakout board "attach to the mounting bracket", which fastens to the lid, so the electronics come out as one piece. The body "has cutouts for the two switches" | "All parts print with no supports" |
| A printed case for a 21 × 18 mm board, from the same maker [16] (s) | Two covers over a frame: "Just snap fit the covers over the framing" | The board is held in the bottom cover "without any screws" | Not stated on the page read |

Three commercial shoe-mount meters, for scale. None is printed in layers.

| | Size | Body | Control | Battery |
|---|---|---|---|---|
| Hedeco Lime Two [17] (s) | 43.5 × 31.5 × 16.0 mm, 23 g | "anodized aluminium body and control wheel" | A "control wheel" and a button | CR2032 |
| Reveni Labs Light Meter [18] (s) | 24.4 × 24.6 × 25.1 mm, 14 g | Not stated | Three buttons | Rechargeable, built in |
| KEKS KM02 | 42 × 27 × 15.5 mm, 29 g ([`hardware.md`](hardware.md)) | Not read here | Buttons | Rechargeable, built in |

What to take from them:

- **Screws for a case that is opened again; a snap for one that is not.** A printing service's guide says of screws that they are "a durable and quick option for reliable repeated opening", and of snap fits that "Frequent assembly and disassembly introduce fatigue" [19][20] (s). The two open meters that say how they close both use screws [12][13].
- **Brass inserts are one answer to worn threads** [12]. They need a soldering iron and a steady hand, and one more part to buy. This case is opened rarely, so screws that cut their own thread in a printed post, as today, are kept.
- **The one design that mounts its electronics on a carrier and drops the carrier into a shell** [15] is the one whose case is a plain shell with a lid. That is the idea behind the deck.
- **Light through the walls is a known fault.** One author will not vouch for PLA or ABS [13]. Black PETG 2 mm thick has not been tried here; it is in the tests in section 10.
- **Nobody publishes a print orientation.** Only one of the six says its parts need no supports [15].
- **How others deal with layer lines on a face people look at: they do not say.** The commercial meters avoid the question with aluminium.

A parametric case was not found among them. Every one is a fixed shape: files to print, or a drawing in a graphical tool.

## 2. The bought parts, and where sellers differ

These are the sizes the model has to absorb. "Maker" means the maker's own drawing or sheet.

| Part | Sizes, mm | From | Where sellers or makes differ |
|---|---|---|---|
| Board, Seeed XIAO ESP32-S3 | 21.0 × 17.8 ± 0.1, 5.0 ± 0.2 tall with nothing soldered on. The USB-C socket stands 1.8 past the board's edge and is 8.98 across. BOOT and Reset are on the upper side, 1.65 in from the USB edge, at 14.7 and 3.0 along it. Nothing is mounted underneath; the battery's pads there are 2.0 × 1.0 | Maker [1] | The board's own thickness and the socket's height are not in the sheet's text; the model uses 1.2 and 3.2. The sheet suggests an opening of 11 × 8 with 15 mm clear in front; the model's is 9.8 × 4.0 in a 2 mm wall, which the socket nearly fills, so the plug's body stays outside |
| Screen, 0.96" OLED module | The glass: 26.70 × 19.26, 1.45 thick, "1.80 Max" as fitted. Lit area 21.74 × 10.86. The area meant to show is 12.86 tall; 23.74 wide is my reading of the same drawing | The panel's maker [2] | **The board the glass is stuck to is each seller's own.** The build guide's is 27.3 × 27.8 with holes 23.5 × 23.8 apart, for which no drawing was found. Named makers sell 26 × 26, 30 × 30 and 33 × 33.5 [21] (n). Where the glass sits on the board is not known for any of them |
| Sensor, VEML7700 on Adafruit's board 4162 | The board now sold: 25.4 × 17.8 (1.00 × 0.70 inch), holes 20.3 × 12.7 apart, a small socket at each short end. The sensor is at the middle of one long edge, about 1.3 in from it (read off the drawing by eye). The sensor itself: 6.8 × 2.35 × 3.0 tall | Maker's drawing [3]; Vishay [4] | Adafruit's page says the board changed to this shape on 2022-04-11. Retailers still list 16.6 × 16.5, the older one ([`build.md`](../build.md)). The case today allows 18 × 13, which fits neither |
| Knob, Bourns PEC11R with push | Body 12.5 × 13.4, 14.0 across its side lugs, 6.5 deep. Terminals 3.5 behind. A threaded collar M7 × 0.75, 5 long. Shaft 6 across, 15 or 20 long from the front of the body | Maker [5] | See section 3 |
| Push switch, 6 × 6 mm | Body 6.0 × 6.0 × 3.5. The stem's top is 4.3 to 17 above the base, in 18 heights. Stem about 3.5 across, travel 0.25. Legs 6.5 × 4.5 apart | A maker's series sheet [8] | Height is the buyer's choice |
| Slide switch | Body 11.6 × 4.1, 6.0 deep; lever 2.0 tall; travel 2.5; three legs 2.5 apart | A maker's sheet, as hosted by Adafruit for its part 805 [9] | A sibling part is listed as 8.8 × 3.9 ([`power-switch.md`](power-switch.md)). Levers come from 2 to 6 mm |
| Cell, 400 mAh | "MAX" 37.0 × 17.5 × 8.2, with its protection board. Leads 25 ± 5 | Maker [10] | The build guide says "about 36 × 17 × 8". The case today has a space 17.75 wide and a model cell 20 wide |

Two things in this table decide more than their size suggests:

- **The sensor is at the edge of its board.** A tube centred on it overhangs the board by about 3 mm, so the board cannot lie against a wall on that side. In the trial this adds 2.9 mm to the case's height.
- **The screen's glass is the only part of the module whose size is known.** So the trial locates the screen by its glass, in a pocket, and leaves the board free behind it. Its board's size and holes then matter only as room to leave.

## 3. The form of the controls

Which controls the meter has is settled: the knob, the reading button, the settings button and the power switch. What each is made of is not. This section weighs real parts.

### The rotary control

The firmware needs two turning contacts and a push. It treats every part below alike, with one exception: a part whose contacts go through two states for each click counts one step for every two clicks until one number in the firmware is changed ("Knob type" in the [spec](../spec-v1.md)'s known risks).

| | (a) Today's: a shaft part with a cap | (b) A low shaft part | (b2) A flat wheel turned on the face | (c1) A roller turned at the edge, with push | (c2) A hollow part with a printed wheel on an axle |
|---|---|---|---|---|---|
| Part | Bourns PEC11R-4215F-S0024 [5]; Adafruit sells its forerunner as 377 [7] | Bourns PEC11L-4115F-S0020 [6] | "ANO" wheel, Adafruit 5001 [22] | Panasonic EVQWGD001 [23] | Alps Alpine EC10E1220501 [24] |
| Footprint | 14.0 × 13.4 | 13.2 × 12.0 | About 34 across (read off the drawing) | Not found | "10mm size" |
| Depth | 6.5 body, 3.5 terminals behind, 15 shaft in front: 25 in all | 4.5 body, 3.0 terminals, 15 shaft: 22.5 in all | 6.0 above its board, legs 3.5 below | Not found | "Mount height: 9.0mm" |
| Push | Yes, 0.5 mm travel, about 6 N | Yes, the same | Yes: the middle, and four more round the rim | Yes: "a press-to-select switch" | None listed |
| Clicks a turn | 24, sold with 24 pulses or 12. 24 is one pulse a click | 20 with 20 pulses (one a click), 30 with 15, or 18 with 9 | 24, with 12 pulses: two states a click | Not found | 24, with 12 pulses: two states a click |
| Wiring by hand | Five terminals. The maker's sheet says "Hand Soldering ... Not recommended"; it is what every builder does | The same, and the same warning | Odd legs; Adafruit sells a breakout board for it, 5221, $1.50 | Made for a circuit board; SparkFun sells a breakout board, $1.95, without the part | Lugs for a circuit board. No breakout found |
| Price, where | $4.50 with a cap, Adafruit, out of stock on the day; any electronics shop | Price not found. A distributor has a page for it [6] (n) | $8.95, in stock | The part "is not manufactured anymore" (SparkFun). No seller found | Not found |
| Rated for | −30 to +70 °C | −25 to +80 °C | "0℃ to 40℃ ( with no icing )" | Not found | −5 to +45 °C |
| In gloves (my judgement) | Good: a cap 15 across to grip, and a push with the whole thumb | The same | Poor: a fingertip has to drag a flat ring | Poor in thick gloves: a rim a few millimetres wide | Depends on the printed wheel |
| Turned by accident | The most exposed: it stands out of the back face | The same | Flat, so less | The least, if the rim is sunk in the edge | The least |

One more was seen only as a distributor's summary: a "Thumbwheel with Pushbutton" from an industrial maker, optical, whose outputs need pull-up resistors and a supply [25] (n). A part that draws current to be read does not suit a meter that sleeps on 18 µA. It was not pursued.

What follows:

- **No thumbwheel was found that is still made, has a push, and can be wired by hand.** (c1) has a breakout board and no part. (c2) has no push, wants a circuit board, and is rated only down to −5 °C. A wheel without a push needs something to stand in for the click: a third push button, on D8 where the knob's push is today. The meter would then have four things to press or turn where it has three.
- **A third way to a wheel, without a new part, does not work.** A printed disc on today's shaft, with its rim through an edge, needs the 15 mm shaft cut down to about 7 to fit inside the case. 15 mm is the shortest shaft sold with a push [5].
- **The low shaft part is 2 mm lower, not thinner.** Its body is 2.0 mm shallower, but both parts' shortest shaft is 15 mm from the front of the body. In a case with depth to spare behind the knob, the body sinks 2 mm further and the cap ends 2 mm lower. It has 20 clicks a turn where today's has 24.
- **The flat wheel is 34 mm across**, three quarters of the back face's height, and it is not rated below freezing.
- **Accidental turns have two answers already**, neither of which is the part: the lock for each camera that [`controls-and-screen.md`](controls-and-screen.md) plans, and the power switch. That file records one maker naming accidental turns of its "wheel" as a problem, and a reader whose settings changed round the neck.

What the choice does to the case is in section 4: it changes the depth of the meter where the knob stands, and hardly changes the thickness of the case.

### The two push buttons

- **Heights.** The 6 × 6 mm switch is 3.5 tall in the body, and its stem's top is sold at 4.3, 5.0, 5.5, 6.0, 7.0, 7.3, 8.0 and on up to 17 mm above the base [8]. The build guide asks for 7 mm or more, because today the stem itself is the button and has to reach through a 2.5 mm back face.
- **A printed cap makes the lowest switch the right one.** The cap is the button: its size, its height above the back face and its colour are the case's to choose, and a rim inside the back face keeps it from falling out. The 4.3 mm switch then takes 4.9 mm behind the back face, cap's rim included.
- **What a flatter one would give.** In the recommended concept the buttons, at 4.9 mm, set where the deck lies; the screen needs 4.1 and the power switch 4.3. A switch 0.6 mm lower would make the case 0.6 mm thinner and no more. Through-hole switches of this kind are not sold lower than 4.3 in the series read [8]. Lower ones are surface-mount parts for a circuit board; none was looked up.
- **Held without a circuit board.** The stem sits in a socket in the cap, and the cap sits in its hole, so the switch needs no fence. The deck lies against the switch's back and takes the press. Its four legs are bent out flat and two of them wired. Today nothing is behind the reading button, and it is glued.
- **Telling the two apart.** In the trial the reading button is 11 mm across and stands 1.2 mm proud, under the knob; the settings button is 6 mm across, flush, beside the screen. They differ by size, height and place.

### The power switch

- **The common part** is 11.6 × 4.1 mm and 6.0 deep, with a lever 2 mm tall [9]. Levers of 4 and 6 mm are sold on the same body; no drawing of those was read.
- **Held without a circuit board.** It lies in the top wall, flat against the back face, between two stops, with its lever through a slot. The deck keeps it there. It goes in tilted, lever first.
- **A 2 mm lever does not reach through a 2 mm wall.** The trial thins the wall to 1 mm round the slot, from outside, so the lever ends level with the edge: it cannot be knocked, and it wants a fingernail. A 4 mm lever would stand 2 mm proud, for gloves. That is a question for the owner.
- **A flatter one** would be a surface-mount part about 1.5 mm tall, with pads too small to wire comfortably (my judgement; none was looked up). It would gain nothing: the switch does not set the deck's depth.

## 4. Bulk: what sets each dimension

### The thickness today

The back face is 2.5 mm. The knob's body and terminals reach 10 mm behind it, and the cell lies under them: 2.5 + 10 + 8 + 2, with a little room, is the 24 mm. In front, the shaft stands 12.5 mm out of the back face.

### Three ways to arrange the parts

Depths are in millimetres from the outside of the back face to the outside of the front face. All three use the same parts, the same 2.4 mm back face and 2.0 mm front face, and a 45° tube 7.2 mm long whose 1 mm flange lies on the front face.

**A. One layer.** Everything lies side by side against the back face; nothing is behind anything.

```
at the knob              at the sensor                at the cell
back face         2.4    back face            2.4     back face   2.4
knob's body       6.5    sensor board         1.6     cell        8.2
terminals, bent   2.0    sensor               3.0     foam        0.5
pad               1.0    tube, to the front   4.2     front face  2.0
front face        2.0    front face           2.0
                 13.9                        13.2                13.1
```

About 84 × 45 × 14 mm. The footprint is an estimate from the parts' areas with 15 % lost between them, not a layout (my sum). The knob's body sets the thickness. Its parts would be B's without the deck, printed the same way up, and its steps B's without step 5; the buttons would be backed by posts on the cover. Not modelled.

**B. The deck.** Two layers. Behind the back face: the screen, the buttons, the power switch. On a deck across the middle: the cell, the board and the sensor. The knob stands in a column of its own.

```
at the reading button            at the cell                  at the knob
back face              2.4       back face            2.4     back face          2.4
cap's rim and switch   4.9       screen and its foam  4.1     block              5.4
deck                   1.2       (room)               0.8     knob's body        6.5
sensor board           1.6       deck                 1.2     terminals, bent    2.0
sensor                 3.0       cell                 8.2     pad on the cover   1.0
tube, to the front     4.2       foam                 0.5     front face         2.0
front face             2.0       (room)               0.1
                                 front face           2.0
                      19.3                           19.3                       19.3
```

59.2 × 44.7 × 19.3 mm, from the trial model. The tube over the sensor over the reading button sets the thickness, and the cell is 0.1 mm behind it.

**C. Tray and lid, as today, with the parts' real sizes.** Two layers and no deck: the front face and walls are one part, the back face is the lid, and the controls hang from the lid.

```
at the cell                      at the sensor
back face            2.4         back face             2.4
screen               3.6         screen                3.6
a sheet of card      0.5         sensor board          1.6
cell                 8.2         sensor                3.0
foam                 0.5         tube, to the front    4.2
front face           2.0         front face            2.0
                    17.2                              16.8
```

About 59 × 45 × 17.2 mm: B's footprint, 2.1 mm thinner (my sums; not modelled). The cell under the screen sets the thickness. Its parts are today's four and three caps. The tray prints front face down and the lid back face down, as today, and neither needs a support. Its steps are today's eight, with two more controls on the lid.

| | Size, mm | Volume | Wires across the split | What holds the screen and the buttons |
|---|---|---|---|---|
| Today | 76 × 44 × 24 | 80 cm³ | About 13, with the two new controls | Glue |
| A. One layer | about 84 × 45 × 14 | 52 cm³ | None or 13, by which half is the tub | As B or C |
| B. The deck | 59.2 × 44.7 × 19.3 | 51 cm³ | None | The deck |
| C. Tray and lid | about 59 × 45 × 17.2 | 46 cm³ | About 13 | Glue, and posts reaching across from the other half |

### What sets each dimension in B

The trial model reports this itself:

- **Thickness, 19.3:** the tube's length, over the sensor, over the deck, over the reading button.
- **Width, 59.2:** the cell, 37 long, beside the knob's column, 15.9 wide.
- **Height, 44.7:** the cell, 17.5 wide, above the sensor board, 17.8, and the 2.9 its tube overhangs.

The battery beside the board, a lower knob and a thinner cell were each tried against these:

- **The battery beside the board.** That is what B does: the cell, the board and the sensor share the deck.
- **A lower knob** does not thin B or C. The knob's column has 5.4 mm to spare.
- **A thinner cell** does not thin B by itself, because the tube's column is as deep. Adafruit's 500 mAh cell is 4.75 mm thick but 29 × 36 across [26] (s), which adds 11.5 mm to the height.
- **A shorter tube would thin it, and that is the metering angle's business.** The length is the bore divided by twice the tangent of half the angle: a 5 mm bore at 45° is 6.0 mm long. B would then be 19.2 mm, stopped by the cell.
- **A tube that stands further out of the front face** would let the sensor sit nearer the front. With today's cell it gains nothing either.

So B is within a few tenths of what these parts allow in two layers with a deck. Nearly all of the 2.1 mm between B and C is the deck's 1.2 and the 0.8 by which the buttons are deeper than the screen.

### The depth at the knob

| | Case | Shaft above the back face | With a 1.2 mm cap | Depth at the knob |
|---|---|---|---|---|
| Today | 24 | 12.5 | 13.7 | 37.7 |
| A | 13.9 | 12.6 | 13.8 | 27.7 |
| B | 19.3 | 7.2 | 8.4 | 27.7 |
| C | 17.2 | 9.3 | 10.5 | 27.7 |
| B with the low shaft part | 19.3 | 5.2 | 6.4 | 25.7 |
| A with a control that has no shaft | 13.2 | 0 | 0 | 13.2 |
| B with a control that has no shaft | 19.3 | 0 | 0 | 19.3 |

All are my sums; B's first row is the trial model's.

A, B and C come to the same 27.7 because that figure is the knob's own length, 23.5 mm with its terminals bent, plus the pad, the front face and the cap. **The knob is longer than any of these cases is thick.** A thinner case moves the knob's length from inside to outside.

So a control turned at the edge would not make B's case thinner. It would take 8.4 mm off the meter's depth where the knob stands. Only in A does the knob set the case's own thickness, and there the gain from removing it is 0.7 mm of case and 13.8 mm of knob.

## 5. Printing without supports

For B, every part, the way up it prints and why nothing overhangs. "Rises" means the feature stands on what is below it with upright sides.

| Part | Prints | Why nothing overhangs |
|---|---|---|
| Tub: the back face and four walls | Back face down | The walls, the knob's block, the two screw posts, the deck's four rests and the switch's stops all rise from the back face. The window and the holes for the knob and the buttons are holes through the first layers. The glass's pocket is wider than the window and above it, so it opens upwards. Through the walls: the USB opening, 9.8 wide with a flat top 5.8 long between rounded ends, and the lever's slot, 5.1 wide, are short bridges. The recess round the lever, 9.1 wide and 1 deep, is a bridge between its ends. The rail for the shoe foot is a dovetail whose underside slopes at 45°. The edge round the back face is a 0.8 mm chamfer at 45° |
| Deck | Flat side down | A plate, 1.2 thick. Its ribs and rails rise |
| Cover: the front face | Outside down | The lip, the leg and the pad rise. The tube's hole is upright. The screw heads' recesses are 45° cones. The bead on the lip stands 0.3 mm out, less than one line of plastic |
| Tube | Flange down | A turned shape. The grooves in the bore slope at 39° from upright (my sum) |
| Shoe foot | On its end, so the shoe's profile is the layer | The profile is upright all the way. The slot for the rail runs across, and its upper flank slopes at 45° |
| Reading button's cap, settings button's cap | Rim down | The cap rises from its rim. The socket for the switch's stem is a blind hole 3.7 across in the first two layers: a bridge |
| Knob's cap | Face down | A disc. The hole for the shaft opens upwards |

No part needs a support, on paper. The longest bridge is under 6 mm. The model refuses an opening wider than 12 mm; that limit is mine and has no source.

What printing this way up gives and costs:

- **The back face takes the bed's surface**: one even texture, with no layer lines, on the face people look at. So does the front face.
- **Every hole in the back face is cut in the first layer**, which a printer squashes wider than the rest. The window and the caps' holes may come out small and want the slicer's correction for it, or a small chamfer. This is the first thing a test print shows.
- **The split is 2 mm behind the front face**, all the way round. The walls' layer lines run round the case, parallel to it.

### Fits, and one small print first

`case/trials/deck/deck.scad` has a part named `fit_test`: a plate 46 × 16 × 2 mm, a few minutes' printing. It has the tube's hole three times, 0.1, 0.3 and 0.5 mm wider than the tube, the knob's hole and a button's hole. Print it and the tube, and take the hole the tube pushes into firmly by hand and stays in.

- **A press fit's allowance is the printer's and the plastic's, not a number to copy.** The trial draws 0.3 mm on the diameter for the tube. A printing service's guide gives 0.5 mm as its nominal clearance for parts that must move past each other [20] (s). No source was found for a press fit in PETG, so the test stands in for one.
- **The glass's pocket** is drawn 0.15 mm larger than the glass each side. The panel's maker allows ± 0.2 mm on the glass [2].
- **Round a bought part the trial leaves 0.5 mm**, the same guide's figure for an enclosure [19] (s).

## 6. Putting it together

For B. The wiring is soldered first, with every part loose on the bench, as the build guide says now.

1. Lay the tub on its back face. Drop the two caps into their holes.
2. Lay the screen in, glass into its pocket, and stick a foam pad on its back.
3. Stand a push switch on each cap. Tilt the power switch into the top wall, lever first.
4. Put the knob's shaft through its hole, body on its block.
5. Lower the deck over the screw post. The wires come up through the cut-out round the knob.
6. Lay the board on the deck, its USB socket in the opening; the sensor board against its stop; the cell above its rib, with a foam pad on it.
7. Upload the firmware a last time. The board's BOOT button faces up, in reach, until the next step.
8. Put the cover on and drive two screws.
9. Press the tube in until its flange meets the front face. Push the cap onto the knob. Slide on the shoe foot.

| | Today | B |
|---|---|---|
| Printed parts | 4 | 8, three of them caps |
| Screws | 6 | 2 |
| Glue | The screen's four pegs, the reading button | None |
| Foam pads | As needed | 2 |
| Wires across the split | 9, and 13 with the new controls | None |
| Parts put in from | Both sides | One side |
| To reach the BOOT button | Four screws | Two screws |
| To take the shoe foot off | Four screws, then two from inside | Slide it off |

What B answers from the issue's list:

- **Nothing is soldered inside the case.**
- **Room for the wires.** The knob's column is open from the back face to the front, about 16 × 20 mm, beside the board they run to. Whether 13 wires fold into it is for a real build to show.
- **A battery that cannot rattle.** The cell lies between a rib, a stop, two walls, the deck and a foam pad under the cover.
- **The cell is kept off the screen's solder joints** by the deck. In C that is a sheet of card.
- **It opens without damage**: two screws, and nothing is pulled.

What it does not answer:

- **The deck is loose until the cover is on.** A leg on the cover and the cell's foam hold it down. With the cover off, a press on a button lifts it. That matters only on the bench.
- **The sensor board can be wired or plugged.** It has a socket for a four-wire lead, which a builder can buy with bare ends [3]; that is one more part and four fewer joints.

![The trial model pulled apart along its depth: the knob's cap and the two button caps above the tub; under it the bought parts that lie behind the back face, the deck, the cell, sensor board and board, the cover and the tube](../../case/trials/deck/apart.png)

![The trial model from the front with the cover off: the cell along one long side, the sensor board and the board along the other, a screw post between them, and the knob's block in the corner](../../case/trials/deck/inside.png)

## 7. The look

What "modern and clean" can mean for an object 59 mm wide, printed in layers, in matte black ([`brand.md`](../brand.md)):

- **One unbroken part for everything the photographer sees.** The back face and the four sides are the tub. There is no seam on them and no screw.
- **The split is a line near the front**, 2 mm from the front face, chamfered on both sides so that it reads as a shadow line round a front plate.
- **Chamfers, not rounds, on the two faces' edges.** An edge on the bed prints cleanly at 45° and steps or sags as a round. The four upright corners are round, 4 mm, which costs nothing in the printing plane.
- **The window shows only what lights.** It is 23.7 × 12.9 mm, with the glass 0.7 mm behind the surface. Black glass in a black face.
- **Controls sit in the surface by their rims.** The reading button and the settings button are caps in plain round holes. The knob's cap is low and wide, in Bone. The reading button is drawn in Pink; its real colour is left for later.
- **The power switch is in the top edge**, not on the back face.
- **The tube is the one thing on the front face**, with the two screws. In this arrangement it is off-centre, as the bone is in the mark. The spec says "in the middle".

Labels and a second colour:

- **The first version has none**, and the back face reads without them: one window, one knob, one large button, one small.
- **A second colour laid flush costs no paint.** With more than one material in a print, a mark two layers deep can be printed into the back face's first layers in Bone. Because that face is on the bed, the mark comes out flush and sharp.
- **A builder with one material gets the same marks sunk**, 0.4 mm deep.
- **It costs a material change in each of those layers**, and lettering small enough for this face is at the limit of a 0.4 mm nozzle (my judgement). Whether it is worth it is the owner's taste.

## 8. A model that follows its parts

`case/trials/deck/deck.scad` is the issue's point 6 made real, roughly. It is one file in four steps:

1. **The bought parts, each described once**, by its own sizes: `board_pcb`, `screen_glass`, `sensor_chip_in`, `knob_body`, `cell` and so on. A part's numbers appear nowhere else.
2. **The case's own numbers**: walls, and the clearances by name. `gap` is the room round a bought part, `fit` the room between two printed parts, `foam` the room for a pad, `min_wall` and `min_skin` the thinnest things worth printing.
3. **Where things go, worked out from 1 and 2.** Nothing here is a size typed in. The case's thickness is the deepest of four named columns, its width the widest of three named rows, its height the tallest of three. Every solid thing inside is then a named box.
4. **The printed parts, drawn from 3.**

The checks are in step 3. Each stops the build, and so the export, with one sentence:

- Every pair of boxes is tested: "the knob and the cell are in the same place, by 1.2 mm".
- Every box must lie inside the case.
- What lies behind the back face must be under the deck.
- The knob's body and terminals must fit the depth; its collar must not stand out of the back face; enough shaft must be left for a cap.
- The back face left over the screen's glass, the walls, the cover and the deck must each be thick enough to print.
- The holes in the back face must leave a printable wall between them.
- The power switch's lever must reach through the wall.

A build that passes says what size it came to and which part set each dimension.

`case/trials/build.sh` makes the nine print files and the three pictures again with one command, as `case/build.sh` does.

### The worked example

Each line of `case/trials/deck/example.sh` changes one part's numbers on the command line and nothing else. This is its output, shortened:

| Changed | Size, mm | What followed |
|---|---|---|
| Nothing | 59.2 × 44.7 × 19.3 | Width set by the cell beside the knob |
| A screen module 2 mm wider: `screen_pcb`, `screen_glass` | 60.4 × 44.7 × 19.3 | The pocket and window follow the glass. The screw post and the settings button move 2 mm to the right. The width is now set by the board beside the screw post, and grows 1.2 mm |
| A cell 10 mm thick, not 8.2: `cell` | 59.2 × 44.7 × 21.0 | The thickness is now set by the cell. A pad 1.7 mm tall appears under the sensor so that the tube still meets it. The knob's block grows 1.7 mm, and the shaft stands 5.5 mm out, not 7.2 |
| The sensor board's older make, 16.6 × 16.5: `sensor_pcb` | 59.2 × 44.2 × 19.3 | The height is now set by the knob above the board |
| A screen whose glass stands 2.2 mm above its board: `screen_glass` | none | The build stops: "CASE CHECK: the screen's glass stands 2.2 mm above its board, which leaves 0.1 mm of back face over it; 0.6 mm is the least that prints. Make back_t at least 2.9." |

In each, the part's own numbers were the only thing changed. The last shows the other half of the bargain: where the model cannot decide for the builder, it says what is wrong and which number answers it.

### What the real model should keep, and what the trial gets wrong

Keep:

- **One fact in one place.** A part's size is written once; a position is worked out, not typed.
- **Plain names**, in the glossary's words: `knob_body`, not `enc_b`.
- **Reasons as data.** The columns, rows and boxes carry names, so the report and the messages are sentences. That is what lets a person or an AI change the model and know at once whether it was right.
- **A check for every assumption** that a different part could break.

The trial's shortcuts:

- **Parts are boxes.** The tube and the posts are tested as the squares round them, and the knob's cap, the lever and the plugs are not tested at all.
- **Ribs and rails on the deck are not boxes**, so nothing tests them. They were placed by hand.
- **The arrangement is fixed.** The model follows a part's size, not a different arrangement. Moving the screen to the right is a rewrite of step 3b.
- **It is one file.** The real one would split the parts' sizes from the case, so that a builder edits a file with nothing but their parts in it.
- **The pictures' colours are typed in.** The real build takes them from `tools/brand.py`.

## 9. The modelling tool

| | OpenSCAD | A code-based tool in Python: build123d |
|---|---|---|
| The model is | A text file | A text file |
| A builder installs | One program. `case/build.sh` already needs a development snapshot for its faster backend ([`build.md`](../build.md)) | Python, then `pip install build123d` [27] |
| Rounded edges | In the plane, with `offset`. In three dimensions, by hand with `hull` | `fillet` and `chamfer` on chosen edges [27] |
| Files for other CAD programs | None. It writes STL, OFF, AMF and 3MF, and no STEP [28] (s) | `export_step`, as well as `export_stl` [27] |
| Checks that stop a build | `assert(condition, message)`, since 2019.05 [29] (s) | Python's own |
| Speed here | Each of the nine trial parts in under a second | Not tried |

build123d was not installed or run: the comparison is from its documentation.

**Stay with OpenSCAD.**

- **What this case needs rounded, OpenSCAD rounds.** A layered print wants chamfers on the faces that meet the bed and rounds only on its upright corners (section 7). Both are a line each in the trial.
- **STEP is the one real loss.** The open meter that ships its case as a STEP file [11] can be changed in any CAD program. This project's answer is the text file. If a builder asks for STEP, that is the time to look again.
- **A change of tool costs every builder a Python setup**, to gain features this shape does not use.
- **Choosing edges to round is a way for a model to break quietly** when a part changes and the edges are no longer the same ones (my judgement, not tried).

One thing OpenSCAD does make harder: it has no record with named fields, so a part is a handful of separate names (`knob_body`, `knob_pins`, `knob_bush`). The trial lives with that by giving each part's names a shared first word.

## 10. Recommendation

**Build B, the deck, and build it as `case/trials/deck/deck.scad` is organised.**

Why B and not C. C is 2.1 mm thinner and has four fewer printed parts. B puts no wire across the split, glues nothing, backs both buttons, keeps the cell off the screen's joints, and leaves the faces people see without a seam or a screw. The issue asks for a case that is easy to build and opens again without damage before it asks for the last two millimetres. If the owner weighs that the other way, C can be drawn from the same parts and the same checks.

Why not A. It is the thinnest case, and 84 mm long, and the knob then stands as far out of it as the case is thick.

The controls, folded in:

- **The rotary control stays a knob**: today's shaft part with a push, 24 clicks a turn and one pulse a click. It sits on a block as deep as the case allows, held by the cover, with no nut. Its cap is printed, 15 mm across, and ends 8.4 mm above the back face, against 13.7 today.
- **The knob has a column of its own in the model**, so a different part there is a change to the knob's numbers and its block. If a thumbwheel with a push appears that can be bought and wired, that is where it goes.
- **Both buttons are the lowest 6 × 6 mm switch, 4.3 mm, under printed caps.**
- **The power switch is the common small slide switch, in the top edge.**

What to test with a small print first, in this order:

1. **`fit_test` and the tube**: the press fit, and how much the first layer closes the holes.
2. **A corner of the tub with the screen's pocket and window**: whether the glass drops in, how the window's edge looks from the bed, and what the bed's texture does to the back face.
3. **The knob's block and the cover's pad**, as a slice of the case: whether the knob turns and clicks freely when held with no nut.
4. **One button**: a cap, a switch and a scrap of deck. Whether the press is clean.
5. **The foot's rail and slot**: whether it slides on, and whether it stays on when the meter is pulled out of a tight shoe. Nothing holds it but the fit.
6. **The cover's lip and bead**, at the end the screws do not reach.
7. **Light.** A sensor in the closed case, in the dark, with the screen lit and the charge light on: the tube's end rests on the sensor and leaves a gap round it, open to the inside of the case. And the same in sunlight with the tube blocked, for light through 2 mm of black PETG.

Before any of that, the parts have to be measured. Three numbers in the trial are guesses that decide something: where the glass sits on the screen's board, where the sensor sits on its board, and the height of the USB socket above the board.

## 11. Questions for the owner

1. **Two millimetres or an easier build?** B is 19.3 mm thick; C is 17.2 with wires across the split and glue. Which matters more?
2. **Is 59 × 45 × 19 right?** It is narrower and thinner than the spec's 65 × 40 × 20, and 5 mm taller. The height comes from the cell above the sensor board.
3. **The USB port on the right edge.** The spec has it on the left. In this arrangement the board is at the right wall, under the controls. Is that acceptable?
4. **The sensor off-centre on the front face.** The spec says in the middle. Here it is near the lower corner.
5. **The knob stands 8.4 mm out of the back face.** Is that acceptable? The alternatives found are a part 2 mm lower with 20 clicks a turn, or no shaft at all at the price of the click moving to a third button. **If the part does change to something turned at the edge, the glossary's word "knob" would want looking at again**: it lists "wheel" and "dial" as words to avoid for this control.
6. **The power switch's lever**: level with the edge, safe from knocks and worked with a fingernail, or 2 mm proud, for gloves? And is the top edge the right place?
7. **The settings button**: small, flush and beside the screen. Is that different enough from the reading button?
8. **Labels.** None, sunk, or a second colour laid flush? And should the mark be on the meter, once, on the front face?
9. **The charge light.** In this arrangement the board's upper side faces the front face, so a hole over the light would be in the front face. Wanted?
10. **The lanyard eye.** The trial has none. A rear corner, as the spec says?
11. **The shoe foot held by its fit alone.** Is a foot that slides off sideways by hand what "comes off" should mean, or should a screw hold it?
12. **The sensor's lead**: soldered, or a bought lead that plugs in?

## 12. Not verified

- **Anything on real parts.** Nothing was measured, printed or put together.
- **The screen module's board**: its size, its holes, and where the glass sits on it. No drawing of the build guide's module was found. The other makers' board sizes are from a search's summary.
- **The view area's width** on the panel, and where it sits on the glass, are my reading of a drawing whose text came out scrambled.
- **The sensor's place on its board** was read off the maker's drawing by eye.
- **The board's charge light**: its place is not in the data sheet's text. The board's thickness and the USB socket's height are not either.
- **The flash shoe's sizes** are those in `case/lightmeat.scad`. The standard was not read.
- **The knob Adafruit sells** is the PEC11, the forerunner of the PEC11R whose drawing was read. Its own sheet was downloaded and only its ordering code read.
- **The roller with a push** (Panasonic EVQWGD001): no data sheet was found, so its size, its clicks and its states are unknown. That it is no longer made is SparkFun's statement.
- **The hollow part's drawing** (Alps Alpine EC10E) was not looked at; only its page's text.
- **Slide switches with a taller lever**, flatter push switches and flatter slide switches: none was looked up.
- **The low shaft part's price**, and whether it is in stock.
- **Comparable projects' cases.** Only their pages were read. No case file was opened, so how they are really split is not known beyond what their authors wrote.
- **How the commercial meters are made**, beyond one maker's own page.
- **A press fit's allowance in PETG**, a bridge's safe length, and whether 2 mm of black PETG stops light: no source; each is a test in section 10.
- **build123d** was not installed. How large its installation is was not looked up.
- **A, C and the low shaft part in B** are sums on paper. Only B was modelled.
- **The simulator.** `tools/check.sh --all` and `case/build.sh` were run after the trials were added, and both passed, but the machine used has no Emscripten, so the check did not build the simulator. `case/build.sh` wrote `docs/case.png` again with different bytes; the picture in the repo was put back.

## Sources

(d) downloaded and read as extracted text or looked at as a picture; (s) read through a summarising fetch; (n) a search result's summary only.

1. Seeed Studio XIAO ESP32-S3 Series Datasheet, chapter 7, "Mechanical Dimensions" (d): https://files.seeedstudio.com/wiki/XIAO/Seeed_Studio_XIAO_ESP32-S3_Series_Datasheet-26.11.3.pdf
2. Univision UG-2864HSWEG01, the 0.96" 128 × 64 panel, as hosted by Adafruit (d): https://cdn-shop.adafruit.com/datasheets/UG-2864HSWEG01.pdf
3. Adafruit VEML7700, downloads page (s) and the drawing of the board now sold (d, as a picture): https://learn.adafruit.com/adafruit-veml7700/downloads and https://cdn-learn.adafruit.com/assets/assets/000/108/947/medium800/adafruit_products_VEML7700Q_fab_print.png ; the product page, for the date the board changed (s): https://www.adafruit.com/product/4162
4. Vishay VEML7700 data sheet (d): https://www.vishay.com/docs/84286/veml7700.pdf
5. Bourns PEC11R Series, 12 mm Incremental Encoder (d, drawings as pictures): https://www.bourns.com/docs/Product-Datasheets/PEC11R.pdf
6. Bourns PEC11L Series, 11 mm Low Profile Encoder, rev. 04/26 (d, drawings as pictures): https://www.bourns.com/docs/Product-Datasheets/PEC11L.pdf ; a distributor's page for it (n): https://www.mouser.co.uk/new/bourns/bourns-pec11l-encoders
7. Adafruit 377, "Rotary Encoder + Extras" (s): https://www.adafruit.com/product/377 ; the sheet it links (d, ordering code only): https://cdn-shop.adafruit.com/datasheets/pec11.pdf
8. Same Sky TS02 series, tactile switch, 2025-11-03 (d): https://www.sameskydevices.com/product/resource/ts02.pdf
9. Dongguan Haoyu SS-12E17 slide switch, as hosted by Adafruit for its part 805 (d, drawing as a picture): https://cdn-shop.adafruit.com/product-files/805/SS-12E17G2-revised.pdf ; the product page (s): https://www.adafruit.com/product/805
10. PKCell LP801735, 400 mAh, specification of 2016-11-29, as hosted by Adafruit for its part 3898 (d, drawing as a picture): https://cdn-shop.adafruit.com/product-files/3898/3898_specsheet_LP801735_400mAh_3.7V_20161129.pdf
11. compact-hotshoe-lightmeter, README (s): https://github.com/mhhy2507/compact-hotshoe-lightmeter
12. "Light meter for analog cameras [CH32V006F8P6 TSL2591]", the author's project page (s): https://www.pcbway.com/project/shareproject/Light_meter_for_analog_cameras_%5BCH32V006F8P6_TSL2591%5D_7560e041.html
13. mlm, README (s): https://github.com/addrummond/mlm
14. photon, README (s): https://github.com/ToLoveSong/photon
15. Adafruit, a wireless scroll remote, "3D Printing" (s): https://learn.adafruit.com/doomscroll-and-chill-wireless-ble-scroll-wheel-rotary-encoder-remote/3d-printing
16. Adafruit, "QT Py Snap Fit Case" (s): https://learn.adafruit.com/qt-py-snap-fit-case?view=all
17. Hedeco, maker's site (s): https://hedeco.de/
18. Reveni Labs Light Meter, maker's manual (s): https://www.reveni-labs.com/light-meter-mk2-user-manual
19. Hubs, "Enclosure design for 3D printing" (s): https://www.hubs.com/knowledge-base/enclosure-design-3d-printing-step-step-guide/
20. Hubs, "How to design snap-fit joints for 3D printing" (s): https://www.hubs.com/knowledge-base/how-design-snap-fit-joints-3d-printing/
21. Other makers' 0.96" modules (n): https://www.waveshare.com/0.96inch-oled-module-c.htm , https://www.waveshare.com/0.96inch-oled-a.htm , https://docs.soldered.com/ssd1306/hardware/ , https://wiki.dfrobot.com/dfr0650/
22. Adafruit 5001, "ANO Directional Navigation and Scroll Wheel Rotary Encoder" (s), and its drawing (d, as a picture): https://www.adafruit.com/product/5001 and https://cdn-shop.adafruit.com/product-files/5001/ANO+Encoder.jpg
23. SparkFun Roller Encoder Breakout (s): https://www.sparkfun.com/sparkfun-roller-encoder-breakout.html and https://github.com/sparkfun/SparkFun_Roller_Encoder_Breakout
24. Alps Alpine EC10E1220501, maker's page (s): https://tech.alpsalpine.com/e/products/detail/EC10E1220501/
25. Grayhill 62T, a distributor's listing and data sheet (n): https://www.arrow.com/en/products/62t22-l7-040c/grayhill and https://www.mouser.com/datasheet/2/626/Opt_Encoder_62T-349127.pdf
26. Adafruit 1578, 500 mAh cell (s): https://www.adafruit.com/product/1578
27. build123d, README and documentation, read through a documentation index (s): https://github.com/gumyr/build123d
28. OpenSCAD User Manual, "Export" (s): https://en.wikibooks.org/wiki/OpenSCAD_User_Manual/Export
29. OpenSCAD User Manual, "Other Language Features", `assert` (s): https://en.wikibooks.org/wiki/OpenSCAD_User_Manual/Other_Language_Features

## Notes for the other research

- **For #15 (controls).** The settings button costs the case one hole and one cap. Its place in the trial is beside the screen, level with the reading button.
- **For the power switch.** Its place in the trial is the top wall, over the screen. A second charging board the size of the XIAO, which [`power-switch.md`](power-switch.md) weighs, has no room in B as drawn: the deck is full. It would add about 18 mm to the width (my sum).
- **For the battery warning.** Its two resistors and capacitor hang between the BAT+ pad and D10, under and beside the board. The board lies 1 mm above the deck on two strips, which is room for the joint and not for a part; the parts would lie in the knob's column.
- **For the simulator's page.** If B is agreed, the back face to draw is 59 × 45: the window at the left, 24 × 13; the settings button to its right; the knob at the upper right and the reading button under it.
