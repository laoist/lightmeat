# Trial models of the case

<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->

**These are trials, not the meter's case.** The case that builds is [`../lightmeat.scad`](../lightmeat.scad), and nothing here replaces it. Nothing here has been printed, and the bought parts' sizes are from makers' drawings, not from parts measured in the hand ([`../parts/`](../parts/)).

Each trial is one way of laying the same parts out, in a folder of its own: its model, and the pictures [`build.sh`](build.sh) draws of it. The sizes below are what each model printed on 2026-12-18 with the parts as `../parts/parts.scad` has them: the 300 mAh cell, 32 x 20 x 6 mm, and the 30 degree tube. Every trial follows whatever parts that file has.

| Trial | The idea | Outside, mm | Where it stands |
|---|---|---|---|
| [`landscape/`](landscape/) | Wider than it is tall, for a camera's shoe. The screen at the left and the knob's cap let into the face at the right; behind the screen the parts are four deep, each held off the next | 53.9 x 41.9 x 23.6 | Drawn in full, down to print files and a fit test, for [issue 27](https://github.com/laoist/lightmeat/issues/27). The owner decided on 2026-12-18 that the meter is a landscape one |
| [`deck/`](deck/) | The cell, the board and the sensor lie side by side on a plate across the middle of the case, and the knob stands in a column of its own | 58.4 x 47.2 x 23.3 | Drawn in full, down to print files and a fit test: the concept [`docs/research/case-design.md`](../../docs/research/case-design.md) recommends, and the one to fall back on |

Five more were tried as mock-ups, boxes in a shell, and were removed once the landscape was drawn in full: the pocket, the slab, the corner, the portrait and the bar. What each showed is at the end of this page.

## What the landscape came to

![The landscape trial's back face: the screen's window at the left, the black settings button in a dish at the right and the bone cap of the knob under it; the shoe foot under the bottom edge, on its rail, with its screw's hole, and the lanyard eye by the bottom right corner](landscape/back.png)

**It is 53.9 x 41.9 x 23.6 mm.** As a mock-up it was 51.5 x 33.6 x 23.6 mm. It is as thick as it was, 2.4 mm wider and 8.3 mm taller.

- **Holding the layers apart cost no thickness.** The stack is 19.2 mm inside, as the mock-up's was. The shelf is 1 mm thick and takes the room the mock-up left under the board for the battery's two joints, which hang in a window in it. The table is 1.2 mm thick and lies in the 2.6 mm between the board and the cell, which the sensor's board had already made.
- **The height is the sensor's board, and that is the one thing the mock-up had wrong.** Adafruit's board has a socket for a plugged lead at each short end, on the sensor's side, 2.95 mm tall. The mock-up drew the board as a bare plate and laid the cell 0.5 mm over it. With the cell over the sockets the body would be 26.6 mm thick, more than the 25 mm the owner set. So the board lies higher, with its sockets and the lead's plug clear of the cell's top edge, and the tube goes up with the sensor: the tube's centre is 32.55 mm above the bottom wall where the mock-up had it at 25.2 mm. That is 7.35 mm of the 8.3 mm. Of it, 0.45 mm is the tube centred on the sensor's sensitive part, which is that much nearer the board's edge than the middle of the sensor.
- **The other 0.95 mm is the barrel.** It is part of the cover, so it has to stand wholly on the cover, which lies inside the walls: the tube's centre is 5.35 mm under the top wall where the mock-up had it at 4.4 mm.
- **Without the sockets it would be 53.9 x 38.9 x 24.1 mm.** `-D 'sensor_socket=[0,0,0]'` draws it: the lead is then soldered, its joints lift the cell 1 mm, and the height is set by the screen under the corner's screw post. That is 3 mm less tall and 0.5 mm thicker.
- **The width is the cell, its lead and a wall, beside the knob**: 49.9 mm inside. The mock-up had the cell 0.5 mm from the knob's terminals. Here the cell's lead has 1.5 mm to turn in at the cell's end, and a wall 1.2 mm thick stands between the cell and the knob.
- **The knob's cap stands 3.6 mm out of the back face**, as in the mock-up, and the barrel 5.2 mm out of the front face. The knob lies 10.2 mm behind the back face with 0.5 mm left behind its terminals, 2.4 mm of its shaft is outside, and the cap holds 9.7 mm of it.
- **The sensor's lead came to plugged.** The sockets are on the board as it is sold and have to be kept clear of the cell whether or not anything is plugged into them, so the plug adds nothing to the thickness. It goes in sideways, at the board's right end, and the lead runs into the room between the stack and the knob's column.
- **The body is wider than the space ISO 518 keeps clear.** A camera keeps clear 25 mm to each side of the shoe's centre line, up to 2 mm above the shoe's top. The body's underside is 5.7 mm above the shoe's top, so it is over anything the standard lets a camera have there. It reaches 1.9 mm past the 25 mm on each side, where the standard promises nothing. The foot's own block is 0.7 mm above the shoe's top, so it is drawn no wider than the shoe's slot, and the model refuses a wider one.

### Where each thing is

![The landscape trial from the left and a little above, standing on its foot: the USB socket in the left side, the screen and the knob's cap on the back face, and on the top edge the power switch's lever in its recess and the pink reading button](landscape/left.png)

![The top edge: the pink reading button at the right, standing a little proud, and over the screen the power switch's bone lever in a recess, level with the edge, with a small sunk dot at the right-hand end of its travel](landscape/top.png)

![The front face: the barrel with the tube in it near the top, the mark sunk beside it, the two screws that hold the cover under the top edge, the line where the cover lies inside the walls, and the lanyard eye through the corner](landscape/front.png)

| What | Where | How it is held |
|---|---|---|
| Screen | The back face, at the left | Its glass in a pocket in the back face, a foam pad behind it, and the shelf behind that |
| Knob | The back face, at the right, its cap let into a hollow | It has no nut. Its body sits on the bottom of the hollow, between the wall beside the cell and the right wall, and a printed pad between its two rows of terminals bears on the cover |
| Settings button | The back face, over the knob's cap, level with the face in a dish 0.6 mm deep | Its cap's rim is inside the back face, and a printed box behind its switch reaches the cover, which takes the press |
| Reading button | The top edge, at the right, over the knob, 0.8 mm proud | Its switch stands on a rib, between two cheeks, with a block behind it. Its cap's rim is 0.15 mm off the cover, which is what sets how near the front the button is. Between the switch and the cover there is 1.65 mm, which a foam pad fills |
| Power switch | The top edge, over the screen. Its lever ends level with the edge, in a recess, and a sunk dot marks the right-hand end of its travel | It lies on the shelf between two stops, its lever through a slot. The builder wires it so that the dot's end is "on" |
| USB socket | The left side | It is on the board's end, which lies against the left wall |
| Shoe foot | Under the middle of the bottom edge | It slides from the back onto a rail 16 mm long that runs from front to back, as far as the closed end of its slot, which takes the push when the meter goes into a shoe. One screw from below keeps it on. The screw's head goes up inside the foot; the hole it cuts its thread in stops 0.6 mm short of the inside of the case, and the screw's end 1 mm short. The foot's block is 18.4 mm wide, no wider than the part that goes in the shoe |
| Lanyard eye | Through the bottom right corner, 2.2 mm across | It is a hole through the solid corner outside the knob's hollow. Its two ends come out on the bottom edge and the right side, 6.6 mm from the corner |
| Tube | The front face, near the top | A plug pressed into the barrel, which stops on a step at the front face and ends 0.15 mm off the sensor |
| Second plug, 45 degrees | The same hole | It keeps the 6 mm bore and is 4 mm shorter, so its mouth is down inside the barrel. The barrel's bore is 9.6 mm, wide enough not to narrow what the plug lets in. The two cannot be mistaken: one fills the barrel and the other does not |
| Mark | The front face, beside the barrel, 10 mm wide. Its middle is 3 mm lower than the barrel's, since one of the cover's screws is over it | Sunk 0.4 mm, in one colour: the cover prints with its inside on the bed. It is the mark as drawn for small sizes, without the line of fat |

There are no words on the controls, no hole over the board's charge light, and no sight. No room is kept for the reserve charging board.

### What holds each layer off the next

![The landscape trial from the front with the cover off: the cell on the table, over it the sensor's board with its two sockets, the lead's plug and the cell's plug, and beside the stack the knob under its pad and the box with the small parts in it](landscape/inside.png)

Depths are from the inside of the back face.

| Layer | Depth, mm | What carries it |
|---|---|---|
| Screen | 0 to 3.6 | The back face. A foam pad fills the 0.5 mm to the shelf |
| Shelf, printed | 4.1 to 5.1 | A ledge round the screen, which rises from the back face |
| Board | 5.1 to 10.1 | The shelf, between two rails and two end stops, over a window for the battery's two joints and a slot their wires leave by. Two pads under the table keep it from lifting |
| Sensor's board | 10.6 to 12.2 | The shelf's tall rail, which is also the board's upper rail, and two posts under its two upper holes, with a screw in each |
| Table, printed | 11.5 to 12.7 | The wall beside the cell, two rests on the left wall, and a leg on the shelf. It ends short of the sensor's board |
| Cell | 12.7 to 18.7 | The table. It is stopped by the bottom wall, the left wall, the wall at its lead's end and a stop over its top edge, and a foam pad fills the 0.5 mm to the cover |

- **The cell is on a plug.** Its plug, in the socket whose lead is soldered to the board, lies over the sensor's board above the cell's top edge, and the lead has 1.5 mm to turn in at the cell's end.
- **The five small parts are in the box** over the knob, which is 14.4 x 12.9 x 13 mm inside: the battery's two resistors and its capacitor, and the two resistors from the 5V pin to D2.
- **The wires** go up a space 3 mm wide between the stack and the knob's column, above the wall beside the cell.

### The printed parts

![The landscape trial pulled apart along its depth: the knob's cap and the settings button's cap over the tub, the foot beside it, then the parts behind the back face, the shelf, the board and the power switch, the sensor's board, the table and the box, the cell, and the cover with the two tubes in front of it](landscape/apart.png)

There are eleven printed parts in a meter, a second tube and a fit test, and five screws, all M2 by 6 mm: two for the cover, two for the sensor's board and one for the foot. `./build.sh --print landscape` exports each the way up it prints.

That none needs supports is on paper: nothing here has been printed. A round hole on its side is given by its width, since its crown is flatter than 45 degrees however it is drawn, and a slicer bridges it.

| Part | Prints | Longest bridge | Steepest overhang |
|---|---|---|---|
| Tub: the back face and four walls | Back face down. Everything inside rises from the back face | 9.1 mm: the recess round the power switch's lever, 1 mm deep. The USB opening's flat top is 5.8 mm and the lever's slot 5.1 mm | 45 degrees: the hollow closing round the knob's collar, the back end of the foot's rail, the lip the cover goes under, and the chamfers. The rail itself is upright. Holes on their side: the reading button's, 7.4 mm, the eye, 2.2 mm, the foot's screw, 1.6 mm, and the dot, 1.2 mm |
| Shelf | The side that faces the screen down | None | None: its rails, stops and posts rise |
| Table | The side the cell lies on down | None | None: its leg and pads rise |
| Box | Its floor down | None | None: its two walls rise, and their notches open upwards |
| Knob's pad | Flat | None | None |
| Cover: the front face | Inside down. Its inside is flat, and the barrel rises | None | None: the hole widens upwards at the step, and the screws' recesses and the mark open upwards |
| Tube | Mouth down | None | 38 degrees from upright: the grooves in the bore |
| Second tube | Mouth down | None | 33 degrees from upright: its grooves |
| Shoe foot | On its front end, so that the shoe's profile is the layer and the slot is upright, its closed end on the bed | None | None but holes on their side: its screw's, 2.4 mm, and the screw's head's, 4.6 mm |
| Reading button's cap, settings button's cap | Rim down | 3.7 mm: the socket for the switch's stem, in the first two layers | None |
| Knob's cap | Face down | None | None: the hole for the shaft opens upwards |
| Fit test | Flat | None | None |

The model refuses a USB opening or a recess round the lever that is wider than 12 mm; no other opening is tested. That limit is the deck's and has no source.

**The deck's rail would not print as that table has it.** The deck lays its rail across the bottom wall, and so did this trial until a review of it on 2026-12-18: the rail is wider away from the wall, so with the tub on its back face the lower half of it, and the upper lip of the foot's slot, would start in the air. Here the rail was turned to run from front to back. The deck is left as it was.

**The fit test** is a plate 61 x 16 x 2 mm with the tube's hole three times, 8.5, 8.7 and 8.9 mm across for a tube of 8.4 mm, the hole for the knob's collar, the hole a screw cuts its thread in, and the settings button's hole in its dish. Print it and the tube first, and take the hole the tube pushes into firmly by hand and stays in. The cover is drawn with the 8.7 mm one.

**It goes together** with the tub lying on its back face: the two buttons' caps, the screen and its foam, the two push switches, the knob, the shelf, the power switch, the board, the sensor's board and its two screws, the table, the box and the knob's pad, the cell and its foam. The cover goes on bottom edge first, under its lip, and two screws under the top edge hold it. Then the tube is pressed in, the knob's cap pushed on, and the foot slid on and screwed.

### What follows a part, and what is refused

[`landscape/example.sh`](landscape/example.sh) changes one bought part's numbers on the command line and nothing else. This is what it printed on 2026-12-18:

| Changed | Size, mm | What followed |
|---|---|---|
| Nothing | 53.9 x 41.9 x 23.6 | |
| A cell 5 mm longer | 58.9 x 41.9 x 23.6 | It grows 5 mm wider |
| A cell 5 mm wider | 53.9 x 46.9 x 23.6 | It grows 5 mm taller: the sensor's board goes up with the cell's top edge |
| A cell 8 mm thick | none | It stops: "CASE CHECK: the second plug, at 45 degrees, ends 0.8 mm inside the front face, and has nothing to stop on. What lies in front of the sensor is too thick for it: the cell, for one." |
| A cell 12 mm thick | none | It stops: "CASE CHECK: the knob's shaft ends 3.6 mm short of the outside of the back face, so its cap would be sunk. The knob is let in 16.2 mm, as far as a case 25.2 mm deep inside allows: a thinner cell or a knob with a longer shaft is needed." |
| A screen on the largest board sold, 33 x 33.5 mm | 58.4 x 44.6 x 23.6 | It grows both ways. The width is then the screen between the shelf's rests, and the height the screen under the corner's screw post |
| A screen whose glass stands 2.2 mm above its board | none | It stops: "CASE CHECK: the screen's glass stands 2.2 mm above its board, which leaves 0.1 mm of back face over it; 0.6 mm is the least that prints. Make back_t at least 2.9." |
| A sensor's board with no sockets | 53.9 x 38.9 x 24.1 | The lead is soldered, and its joints lift the cell 1 mm |

Two things the model does not do well, which a change of part will meet:

- **A cell thicker than about 6.6 mm is refused, and what refuses it is the second plug.** The 45 degree plug stops on a step at the front face, and a deeper case puts its mouth inside the cover. That is how the two plugs are seated here, and not a limit of the cell: the 30 degree tube would still fit. A step further in would lift it.
- **A knob with a shorter shaft is refused too.** The knob is let in as far as the case is deep, which leaves 2.4 mm of today's 15 mm shaft outside. With `-D 'knob_shaft=[6.0,10.0]'` the model stops: the cap would hold 4.7 mm of the shaft where 5 mm is the least, and with that allowed the shaft ends 2.6 mm short of the outside of the back face. A shorter shaft lowers the cap only if the knob is let in less, which this model does not yet do.

### What is not known, and what only a print or a part can tell

Nothing here has been checked against a part held in the hand. Every new figure in `../parts/parts.scad` names its source or says it has none; these are the ones the layout leans on.

- **The sensor's board.** That its sockets are on the sensor's side, at the middle of each short end, was read off Adafruit's drawing by eye, and it is what sets the height. The board that was ordered is another maker's, smaller, and nothing is known of it.
- **The sensor's sensitive part.** It is taken as 0.45 mm off the middle of the sensor, towards the board's edge, and level with the sensor's top. Which way it is off was read by eye, and its depth has no source. The sensor's own height is still in doubt, 3.0 or 2.35 mm.
- **Where the battery's pads are under the board.** The shelf's window is along the board's middle. Pads nearer an edge would be over the shelf.
- **What the board's tallest part is.** The table's two pads are 0.15 mm over the board's whole height, 5 mm, so a board lower than that where they are can lift by the difference.
- **The cell's plug, the screws, the resistors and the capacitor** have no part chosen. The screws' sizes are the deck's, with no source.
- **The tube's press fit, and how much the first layer closes the holes**: the fit test.
- **Whether the tube is true to the sensor.** The tube is in the cover and the sensor's board on the shelf, with 0.15 mm of play at each of two joints between them. A third of a millimetre off is about 1.5 degrees.
- **Light.** The tube ends 0.15 mm off the sensor, open to the inside of the case, where the screen and the charge light are. And 2 mm of black PETG has not been tried in the sun.
- **Whether a cap 3.6 mm proud, in a hollow 2 mm wider than itself, turns well under the thumb**, and whether the knob clicks cleanly held by a pad and no nut.
- **The two buttons.** The settings button's switch is trapped between its cap and the box with no play drawn and none taken up. The reading button's is kept in by a foam pad.
- **The cover's bottom edge**, held by a lip 0.6 mm deep and no screw, and whether the cover goes in under it.
- **The foot**: whether it slides on, and whether 1.9 mm goes into a real shoe. The research suggests trying 1.8 mm. The end of its slot takes the push into a shoe; pulling the meter out again is held by the one screw and nothing else.
- **The lanyard eye.** It leaves 1.5 mm of plastic outside it and 1.2 mm between it and the knob's hollow, which is the least the model allows.
- **The cell's stop** catches 1 mm of the cell's corner.
- **Whether the wires fold into the space left for them.**
- **The pictures do not show** the screen or the shelf in the one pulled apart, where the tub and the board are in front of them.

## What the five mock-ups showed

Each was a shell with the bought parts in it as boxes, and the same checks for two parts in one place. They were removed on 2026-12-18, so their figures are as this page recorded them then and cannot be run again. They are in the repo's history, last at commit 8ebdb0a.

| Mock-up | The idea | Outside, mm, with the 300 mAh cell |
|---|---|---|
| The pocket | As small as the parts allow. The back face is the screen and the knob's cap let in under it; the buttons are on the edges; behind the screen the parts are stacked four deep | 34 x 53.7 x 23.6 |
| The slab | The cell lies flat in a layer of its own under the front face, over everything but the tube. The screen, the board, the knob and the buttons all lie behind the back face | 66.5 x 40.3 x 21.3 |
| The corner | The knob leaves the back face: it stands on the top edge, in a step cut out of the top right corner, as a camera's does. The screen is at the top left and the two buttons along the bottom | 69.6 x 44.4 x 18.8 |
| The portrait | Tall and narrow, for the hand, on one centre line: the screen, the two buttons, and the knob's cap let into the face under the thumb | 33 x 83.5 x 18.6 |
| The bar | The portrait laid on its side: the screen at the left and the knob's cap at the right. It was the portrait's model with one number changed | 83 x 33 x 18.6 |

### The landscape, as a mock-up

It was the pocket's stack on its side, and came to 51.5 x 33.6 x 23.6 mm, with the knob's cap 3.6 mm out of the back face and the barrel 5.2 mm out of the front.

- **The four-deep stack does lie on its side.** The screen's board is nearly square, 27.3 x 27.8 mm, so turning it upright over a cell that lies along the width costs nothing.
- **With the cell upright it was 48.5 x 37 x 23.6 mm**: 3 mm narrower and 3.4 mm taller. The cell lying down was kept: it is the lower and the more landscape of the two.
- **Where else each control was tried**, by moving the part in a copy of the model, which was not kept:

  | What | Where it is | Where else |
  |---|---|---|
  | Reading button | The top edge, at the right, over the knob: pressed downwards into the shoe, as a shutter's is | None tried: the owner asked for this |
  | Settings button | The back face, over the knob | The left side, over the USB socket, fitted if the tube moved 1.1 mm to the right. The top edge at the left did not fit: the button and the sensor's board were in the same place by 1.6 mm |
  | Power switch | The top edge, over the screen | The top edge nearer the front, left of the tube, fitted. The right side over the knob fitted. The left side over the USB socket did not: the switch and the board were in the same place by 0.3 mm |
  | USB socket | The left side | The top edge, with the board on end, fitted if the power switch moved. The right side cannot be reached: the knob is between the board and it |

- **The two buttons and the knob are in one column.** Whether that is too close is a question for the owner.

### The pocket

The others were wide because each was two flat layers, the parts behind the back face side by side and the cell over them, and with these parts a flat layer is about 60 mm one way. The screen is then lost on the face. The pocket stacked instead.

- **The cell set how wide and how tall it was.** The cell stood beside the tube behind the screen, so the case was as wide as the two together and as tall as the cell above the knob's row:

  | Cell | Outside, mm |
  |---|---|
  | 200 mAh, 25 x 20 x 5 | 34 x 49.5 x 22.6 |
  | 300 mAh, 32 x 20 x 6 | 34 x 53.7 x 23.6 |
  | 400 mAh, 35 x 25 x 5 | 38.6 x 56.7 x 22.6 |
  | 500 mAh, 30 x 25 x 6 | 38.6 x 51.7 x 23.6 |

- **With a cell 20 mm wide or less it was 34 mm wide**, which the knob set, between the settings button and the power switch.
- **It was thick, 23.6 mm**, which is what the stack costs: 19.2 mm in all. No other trial was thicker.
- **The knob's cap stood 6 mm out of the back face**, with the knob's 15 mm shaft, and 2.9 mm was left behind the knob.
- **The tube was a barrel, 5.2 mm out of the front face**, because the sensor's board is third in the stack and so near the front.
- **The buttons were on the edges, which the spec does not have.** On a camera's shoe it stood taller than it was wide, which is why its stack was kept and its shape was not.

### The corner, the portrait and the bar

These three were drawn with the 1100 mAh cell, and the figures in this list are from then. They were laid out on the back face first, and the parts packed behind.

- **All three were 19.6 mm thick, 2 mm less than the slab was with the same cell**, because the knob was no longer under the cell: it was let into the face beside the cell, or lay on its side under the top edge.
- **None was thin.** A body of 15 or 16 mm was hoped for and is not to be had with these parts: the cell and the board under it were 7 and 6.5 mm, and the two faces and the plate 5.6 mm more.
- **The knob's cap was low at last.** It stood 7.6 mm out of the portrait's and the bar's back face, where the slab's stood 13.8 mm, and the corner's was off the back face altogether and stood 2.5 mm above the top edge.
- **The barrel was 3.2 mm.** The sensor's board lay over the screen and under the plate. A longer barrel wants the sensor nearer the front face, where the cell is.
- **The cap's height is the knob's shaft, and the mock-ups could not hide it.** The shaft is 15 mm, and the knob was let in as far as the case was deep.
- **The two buttons were one size, each in a shallow dish**, and told apart by colour and by touch: the reading button stood out of its dish and the settings button was level with the face.
- **The corner's knob was pressed downwards**, into the top edge, and whether that is comfortable on a camera's shoe is not known.
- **The portrait was for the hand.** On a shoe it would have stood 83.5 mm tall.
- **The bar's power switch fell on the bottom edge**, beside where the shoe foot would be.

### The slab

- **With the 1100 mAh cell it was 17 mm less tall than the deck, 4 mm narrower and 2 mm thinner**: 66.5 x 40.3 x 21.6 mm against 70.2 x 57.2 x 23.3 mm. With the small cell the deck is the smaller of the two across, and the slab did not shrink: its width was the screen, the board and the knob side by side.
- **The cell no longer set the plan**, so a larger or smaller cell changed only the thickness, until it was wider than those.
- **The knob stood 12.6 mm out of the back face.** It sat on the back face itself, where the deck sinks it on a block.
- **It needed the long tube.** The sensor's board lay between the screen and the plate, 0.8 mm over the one and 2.5 mm under the other. With the 45 degree tube, which is shorter, the board came up into the plate and the model stopped.

## Working with the trials

| File | What it is |
|---|---|
| [`build.sh`](build.sh) | Draws every trial's pictures again and says what size each comes to. `./build.sh landscape` draws one, and `./build.sh --print` also makes each trial's print files, in `print/<trial>/`, which is not kept in the repo. Needs OpenSCAD and ImageMagick, as `../build.sh` does |
| `<trial>/<trial>.scad` | The model. Its head says what the idea is and what its shortcuts are |
| `<trial>/apart.png`, `back.png`, `inside.png` | The pictures: pulled apart, the back face, and the inside from the front with the cover off. The pale blue blocks are the bought parts, drawn as plain boxes |
| `landscape/top.png`, `left.png`, `front.png` | Three more of the landscape, standing as it does on a camera: those three show the bottom edge and the right side, and it has things on its top edge, its left side and its front face |
| `<trial>/example.sh` | One bought part's numbers changed on the command line, and what follows. The deck's is the research's worked example |

To add a trial, make a folder with a model of the same name in it. The model includes `../../parts/parts.scad`, draws the parts `assembly`, `closed` and `inside`, and says its size in a line that starts `SIZE:`. Say in its row of the table which edge stands on a camera's shoe, since that decides whether it is wide or tall there: the pocket was 34 mm wide and 53.7 mm tall on a camera, and nobody had asked. If it is drawn in full, name the parts it prints in `build.sh`. Add a row to the table above, and the pictures' paths to `REUSE.toml`, which is where a picture's licence is stated.
