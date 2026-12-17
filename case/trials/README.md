# Trial models of the case

<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->

**These are trials, not the meter's case.** The case that builds is [`../lightmeat.scad`](../lightmeat.scad), and nothing here replaces it. Nothing here has been printed, and the bought parts' sizes are from makers' drawings, not from parts measured in the hand ([`../parts/`](../parts/)).

Each trial is one way of laying the same parts out, in a folder of its own: its model, and the three pictures [`build.sh`](build.sh) draws of it. The sizes below are what each came to on 2026-12-18 with the parts as `../parts/parts.scad` has them: the 300 mAh cell settled on that day, 32 x 20 x 6 mm, and the 30 degree tube. Every trial follows whatever cell that file has.

| Trial | The idea | Outside, mm | Where it stands |
|---|---|---|---|
| [`pocket/`](pocket/) | As small as the parts allow. The back face is the screen and a dial let in under it; the buttons are on the edges; behind the screen the parts are stacked four deep | 34 x 53.7 x 23.6 | A mock-up, drawn face first. The newest, and the one to take further |
| [`deck/`](deck/) | The cell, the board and the sensor lie side by side on a plate across the middle of the case, and the knob stands in a column of its own | 58.4 x 47.2 x 23.3 | Drawn in full, down to print files and a fit test: the concept [`docs/research/case-design.md`](../../docs/research/case-design.md) recommends |
| [`slab/`](slab/) | The cell lies flat in a layer of its own under the front face, over everything but the tube. The screen, the board, the knob and the buttons all lie behind the back face | 66.5 x 40.3 x 21.3 | A mock-up only: boxes in a shell, with the same checks. Not printable |
| [`corner/`](corner/) | The knob leaves the back face: it stands on the top edge as a dial, in a step cut out of the top right corner, as a camera's does. The screen is at the top left and the two buttons along the bottom | 69.6 x 44.4 x 18.8 | A mock-up, drawn face first |
| [`portrait/`](portrait/) | Tall and narrow, for the hand, on one centre line: the screen, the two buttons, and a dial let into the face under the thumb | 33 x 83.5 x 18.6 | A mock-up, drawn face first |
| [`bar/`](bar/) | The portrait laid on its side: the screen at the left and the dial at the right | 83 x 33 x 18.6 | A mock-up, drawn face first. It is the portrait's model with one number changed |

## What the pocket showed

The others are wide because each is two flat layers, the parts behind the back face side by side and the cell over them, and with these parts a flat layer is about 60 mm one way. The screen is then lost on the face. The pocket stacks instead.

- **The cell sets how wide and how tall it is, and nothing else does until the cell is small.** The cell stands beside the tube behind the screen, so the case is as wide as the two together and as tall as the cell above the knob's row. [`../parts/README.md`](../parts/README.md) has its size with each of seven cells, and why 300 mAh was chosen:

  | Cell | Outside, mm |
  |---|---|
  | 200 mAh, 25 x 20 x 5 | 34 x 49.5 x 22.6 |
  | 300 mAh, 32 x 20 x 6 | 34 x 53.7 x 23.6 |
  | 400 mAh, 35 x 25 x 5 | 38.6 x 56.7 x 22.6 |
  | 500 mAh, 30 x 25 x 6 | 38.6 x 51.7 x 23.6 |

- **With a cell 20 mm wide or less it is 34 mm wide**, which the knob sets, between the settings button and the power switch. The screen needs 28.3 mm inside, and its window is 24 mm.
- **It is thick, 23.6 mm**, which is what the stack costs: the screen, the board, the sensor's board and the cell, 19.2 mm in all. No other trial is thicker.
- **The dial stands 6 mm out of the back face**, with the knob's 15 mm shaft. Nothing lies behind the dial but the knob, so it can be let in as far as wanted; 2.9 mm is left behind it.
- **The tube is a barrel, 5.2 mm out of the front face**, because the sensor's board is third in the stack and so near the front.
- **The buttons are on the edges, which the spec does not have**: the reading button on the top edge and the settings button on the left side. Whether that is wanted is a question for the owner.
- **Still to be drawn**: what holds each layer off the next. Four boards and a cell are stacked with half a millimetre between them and nothing drawn to carry them, and the board's joints, the sensor's board and the cell each want keeping apart.

## What the three drawn face first showed

These three were first drawn with the 1100 mAh cell, and the figures in this list are from then; the table above has them as they are now. The deck and the slab were packed first and given a face afterwards, and the slab's face shows it: nothing on it lines up, and the knob is a tall cap in a corner. These three were laid out on the back face first, and the parts packed behind.

- **All three are 19.6 mm thick, 2 mm less than the slab was with the same cell**, because the knob is no longer under the cell: it is let into the face beside the cell, or lies on its side under the top edge.
- **None is thin.** A body of 15 or 16 mm was hoped for and is not to be had with these parts: the cell and the board under it are 7 and 6.5 mm, and the two faces and the plate are 5.6 mm more. Only a thinner cell, or a board that is not under the cell, changes that.
- **The dial is low at last.** It stands 7.6 mm out of the portrait's and the bar's back face, where the slab's cap stands 13.8 mm, and the corner's is off the back face altogether and stands 2.5 mm above the top edge. That is with the knob's 15 mm shaft.
- **The barrel is 3.2 mm, not a lens.** The sensor's board lies over the screen and under the plate, and that sets how much of the tube is inside. A longer barrel wants the sensor nearer the front face, where the cell is.
- **The dial's height is the knob's shaft, and the mock-ups cannot hide it.** The shaft is 15 mm, and the dial is let in as far as the case is deep. A lower dial wants a knob with a shorter shaft, which has not been looked for.
- **The two buttons are one size, each in a shallow dish**, and tell apart by colour and by touch: the reading button stands out of its dish and the settings button is level with the face. The deck's were 11 and 6 mm and plain.
- **The corner's dial is pressed downwards**, into the top edge, and whether that is comfortable on a camera's shoe is not known.
- **The portrait is for the hand.** On a shoe it would stand 83.5 mm tall.
- **The bar's power switch falls on the bottom edge**, beside where the shoe foot would be, and wants moving.

## What the slab showed

- **With the 1100 mAh cell it was 17 mm less tall than the deck, 4 mm narrower and 2 mm thinner**: 66.5 x 40.3 x 21.6 mm against 70.2 x 57.2 x 23.3 mm. With the small cell the deck is the smaller of the two across, and the slab does not shrink: its width is the screen, the board and the knob side by side.
- **The cell no longer sets the plan.** The width is the screen, the board and the knob side by side, and the height is the power switch above the screen, so a larger or smaller cell changes only the thickness, until it is wider than those.
- **The knob stands 12.6 mm out of the back face.** It sits on the back face itself, where the deck sinks it on a block, so its 15 mm shaft is nearly all outside. A shorter shaft, or a knob let into the back face, is the answer if that is too tall.
- **It needs the long tube.** The sensor's board lies between the screen and the deck, 0.8 mm over the one and 2.5 mm under the other. With the 45 degree tube, which is shorter, the board comes up into the deck and the model stops.
- **Still to be drawn** before it could be judged against the deck as a thing to build: screws or inserts, the cover's lip, the shoe foot, how the sensor's board is held true to the tube, the screen's pocket, and room for the cell's lead and plug. The sensor's board over the screen's joints, and the cell over the board's, each want a sheet of card between.

## Working with the trials

| File | What it is |
|---|---|
| [`build.sh`](build.sh) | Draws every trial's pictures again and says what size each comes to. `./build.sh slab` draws one, and `./build.sh --print` also makes the deck's print files, in `print/`, which is not kept in the repo. Needs OpenSCAD and ImageMagick, as `../build.sh` does |
| `<trial>/<trial>.scad` | The model. Its head says what the idea is and what is not drawn |
| `<trial>/apart.png`, `back.png`, `inside.png` | The pictures: pulled apart, the back face, and the inside from the front with the cover off. The pale blue blocks are the bought parts, drawn as plain boxes |
| [`mock.scad`](mock.scad) | What the three drawn face first share: the case's own numbers, the checks, and the shapes they are drawn with |
| [`deck/example.sh`](deck/example.sh) | The research's worked example: one bought part's numbers changed on the command line, and what follows |

To add a trial, make a folder with a model of the same name in it. The model includes `../../parts/parts.scad`, and `../mock.scad` if it is to be a quick one, draws the parts `assembly`, `closed` and `inside`, and says its size in a line that starts `SIZE:`. Add a row to the table above, and the pictures' paths to `REUSE.toml`, which is where a picture's licence is stated.
