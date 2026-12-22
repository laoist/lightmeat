# Building a lightmeat

<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->

How to build one meter: what to buy, how to wire it, how to put the firmware on it, how to print and close the case, how to calibrate it, and how to check that the calibration holds.

**Nobody has built one from this guide yet.** It is written from the design: the firmware in `src/`, the case model in `case/` and the makers' own pages. What still has to be checked against real parts is listed in [Not yet checked](#not-yet-checked); until that list is empty, expect to adjust as you go, and please report what you find in [issue 6](https://github.com/laoist/lightmeat/issues/6).

## Parts

Prices are in US dollars, as listed on 2026-12-16, before postage. All of it comes to about $37.

| Part | What to buy | Rough price | Where |
|---|---|---|---|
| Sensor | VEML7700 breakout | $4.95 | [Adafruit 4162](https://www.adafruit.com/product/4162) |
| Board | Seeed XIAO ESP32-S3, the plain one (not Sense or Plus) | $7.49 | [Seeed](https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html) |
| Screen | 0.96" 128 × 64 OLED module, SSD1306 driver, four pins (I2C), board 27.3 × 27.8 mm | $5 to $8 | Marketplace sellers; no one maker |
| Battery | 3.7 V lithium polymer cell with protection circuit, 400 mAh, about 36 × 17 × 8 mm | $6.95 | [Adafruit 3898](https://www.adafruit.com/product/3898) |
| Knob | Sold as an "EC11 rotary encoder with push switch": 24 clicks a turn, one pulse a click, a threaded collar with a nut, and a cap for its 6 mm shaft | $4.50 | [Adafruit 377](https://www.adafruit.com/product/377), or any electronics shop |
| Reading button | 6 × 6 mm tactile switch, 7 mm tall or more | $3 for a pack | Any electronics shop |
| Settings button | Another 6 × 6 mm tactile switch | From the same pack | |
| Power switch | A small slide switch with three legs in a row, sold as "SPDT" or "1P2T" | About $1 | Any electronics shop |
| Battery reading | Two 1 MΩ resistors of 1 %, with wire legs, and one 100 nF ceramic capacitor, with wire legs | About $1 for the three | Any electronics shop |
| Screws | Six M2 self-tapping screws, 6 mm long | $2 | Any hardware shop |
| Case | About 30 g of matte black PETG | $1 | |

You also need thin stranded wire, a soldering iron, a USB-C cable that carries data, and a 3D printer.

Five things to get right when buying:

- **The screen.** Modules that look the same are sold with an SH1106 driver, which this firmware does not drive, and with six or seven pins (SPI), which it does not use. The order of the GND and VCC pins also differs between sellers: read the labels on the board you receive, not a picture. The lid holds the board by its four mounting holes, which the model expects 23.5 × 23.8 mm apart.
- **The knob.** One pulse for each click felt. A knob with a click every half pulse counts one step for every two clicks; see "Knob type" in the [spec](spec-v1.md)'s known risks.
- **The reading button.** The back face is 2.5 mm thick, so the common 5 mm switch, whose plunger stands 1.5 mm above its body, would end below the surface. A 7 mm one stands about 1 mm proud. [Adafruit 367](https://www.adafruit.com/product/367) is the 5 mm kind.
- **The power switch.** It needs three legs, of which the middle one is joined to one end or the other as the lever slides. A switch with two legs will not do. It carries no current, so any rating is enough.
- **The two resistors.** Of 1 %, which are often sold as "metal film", and not the commoner 5 %. The meter takes the battery's voltage to be twice what it finds between the two, and two of 5 % can put that out by 0.17 V, which is more than the meter's whole margin. The smallest kind with wire legs, a quarter or an eighth of a watt, is right. The capacitor is a small ceramic one, often marked "104", and any voltage rating will do.

## Wiring

![Wiring, in four pictures: the screen and the light sensor each on GND, 3V3, D5 and D4; the reading button on D0; the knob on D1, D3 and D8; the settings button on D7; the power switch on D9, 3V3 and GND; the battery on the pads under the board; and, to read the battery, a 1 MΩ resistor from the BAT+ pad to D10, with a second 1 MΩ resistor and a 100 nF capacitor from D10 to GND](wiring.svg)

| Part | Its pin | Board pin |
|---|---|---|
| Screen and sensor | SDA | D4 |
| Screen and sensor | SCL | D5 |
| Screen and sensor | VCC or VIN | 3V3 |
| Screen and sensor | GND | GND |
| Reading button | One side | D0 |
| Reading button | Other side | GND |
| Knob | Turning contact A | D1 |
| Knob | Turning contact B | D3 |
| Knob | Turning common (the middle of the three) | GND |
| Knob | Push, one side | D8 |
| Knob | Push, other side | GND |
| Settings button | One side | D7 |
| Settings button | Other side | GND |
| Power switch | Middle leg | D9 |
| Power switch | The end the lever is at when the meter is on | 3V3 |
| Power switch | The other end | GND |
| Battery | Negative (black) | The pad under the board nearest the USB port |
| Battery | Positive (red) | The pad under the board away from the USB port |
| Battery reading | First 1 MΩ resistor | Between the positive battery pad (BAT+) and D10 |
| Battery reading | Second 1 MΩ resistor | Between D10 and GND |
| Battery reading | 100 nF capacitor | Between D10 and GND |

The controls need no resistors or other parts: each button, and each contact of the knob, joins its pin to GND and the board's own pull-up resistors do the rest.

The battery does need three: two resistors and a capacitor, so that the meter can read the battery's voltage and say when it is low. The board cannot read its own battery. The two resistors, one after the other from the BAT+ pad to GND, put half the battery's voltage on D10, where they meet, and the capacitor holds it steady there while the meter reads it. They are large resistors, so they take next to nothing from the battery: about two millionths of an amp. They are soldered into the wires, with no board of their own:

1. Twist one leg of each resistor and one leg of the capacitor together, and solder them. This joint goes to D10, by a short wire.
2. Twist the other leg of the capacitor to the other leg of one of the resistors, and solder them. This joint goes to GND, by a wire to any joint that is already on GND.
3. The leg that is left, on the other resistor, goes to the BAT+ pad by a wire. Solder that wire to the pad before the battery is joined, or in the same joint as the battery's red wire: once the battery is on, the pad is live, and an iron that slips from it to the pad beside it shorts the cell.
4. Cut the legs short, and cover the three parts and every bare leg with heat-shrink tube or tape, so that nothing can touch the board or the cell.

What the meter then shows, and what it shows when one of the three is not joined, is under [Checking the wiring](#checking-the-wiring). A meter built without them works, and never knows that its battery is low. What its bare D10 then reads has not been seen ([Not yet checked](#not-yet-checked)): if its diagnostics screen says "Battery low", join D10 to GND with a wire. The pin then reads nothing, the screen says "Battery --", and the meter never says low.

The power switch does not cut the battery off. The meter reads it, and switched off it sleeps until it is switched on, so the battery charges over USB whichever way the switch is. A switched-off meter still draws what a sleeping one does; why is in [ADR 0006](adr/0006-the-power-switch-is-read-by-the-firmware.md). Slid towards the leg on 3V3 the meter is on, and towards the leg on GND it is off. A board with nothing on D9 takes itself to be switched on, so a bare board can be tried, and a meter can be built without the switch.

The battery's plug is cut off and its two wires are soldered to the pads. Cut and solder one wire at a time, so the bare ends can never touch. Getting the two the wrong way round can destroy the board.

A cell on a plug would be better: a lead with a socket to match the cell's plug is soldered to the pads, and the cell is plugged in last. Nobody then solders a live cell, and a tired cell can be replaced. The guide will change to that with the next case ([#27](https://github.com/laoist/lightmeat/issues/27)). Whoever does it sooner should check with a multimeter which way round the lead's wires are before plugging the cell in, since sellers differ.

If the knob turns the wrong way, swap the wires on D1 and D3.

## Putting the firmware on the board

Do this before soldering anything, to find out that the board works, and again whenever the firmware changes.

1. Install [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html).
2. Get this repo: `git clone https://github.com/laoist/lightmeat.git`, then `cd lightmeat`.
3. Plug the board into the computer.
4. Run `pio run -t upload`. The first run downloads the tools for the board, which takes a few minutes. It ends with `SUCCESS`.

If it cannot find the board, put the board in bootloader mode and run step 4 again: unplug it, hold its BOOT button, plug it in while still holding, then let go. With the battery joined, the board stays powered when it is unplugged, so that probably does nothing: hold BOOT and press Reset once instead, then let go of BOOT. That is reasoned from how the board is powered, and has not been tried. Press the board's Reset button afterwards to start the meter.

A sleeping meter cannot be found either, and it sleeps after 60 seconds. Press the knob, or the Reset button on a bare board, to wake it and upload straight away. A meter that is switched off cannot be found at all: switch it on first. The BOOT button is out of reach once the case is closed, so upload once more before the last screws go in.

A bare board shows nothing. Once the screen and the reading button are wired, a press shows "no sensor" until the sensor is wired too. What the screen shows from then on, and what each control does, is in [Using a lightmeat](using.md).

## Checking the wiring

With everything soldered and still loose on the bench, the first thing to open is the diagnostics screen. It says what each part is reporting, so a wire on the wrong pin shows there before it shows as a meter that behaves oddly.

1. Switch the meter on. It shows the switch-on picture for a second and then the main screen.
2. Press the settings button, which opens the settings.
3. Turn the knob one click back, from the first row to the last, "Diagnostics".
4. Click the knob.

![The diagnostics screen: the light in lux and as an EV at the top, then the reading button and the settings button, then the knob's push, its contacts A and B and the clicks turned, and at the bottom what woke the meter](screens/diagnostics.svg)

Each control has a star after its name while it is closed and a dash while it is open. Getting there is itself a check: it takes the screen, the settings button, a turn and a click. If the screen stays dark, look at the power switch and at the screen's four wires. If a control does nothing on the way, check its wires in the table above.

| Do this | The screen should show | If it does not |
|---|---|---|
| Nothing, with the knob resting in a click | A dash after every name: `Read -`, `Settings -`, `Push - A - B -` | A star with nothing pressed is a pin joined to GND: a short, or a wire on the wrong leg. On A or B it can also be the knob resting between clicks |
| Hold the reading button | `Read *`, for as long as it is held | Check its wires to D0 and GND. A star after another name is two wires swapped |
| Push the knob in and let it go | The screen's second page, with "Counts" on its second line: a click of the knob turns the page | Check its wires to D8 and GND |
| Push the knob in again and let it go, with the meter on its battery and USB unplugged | The third page, with `Battery` and a voltage on its second line: between 3.5 and 4.2 V, steady from one second to the next, and within 0.1 V of a multimeter held on the two battery pads | `Battery --`, or `No battery` with a voltage under 2 V, is a meter that cannot see its battery: check the resistor between the BAT+ pad and D10, and that D10 is not joined to GND. If both are sound, `Battery --` is a pin the board could not read: [report it](https://github.com/laoist/lightmeat/issues/6). A voltage well over 4.2 V is the second resistor not joined to GND. A steady voltage that is not the multimeter's is two resistors that are not alike. A voltage that wanders may be the capacitor not joined. `Battery low` on a cell that the multimeter has over 3.6 V is a meter that reads low: report that too. On a cell that is under 3.5 V it is right, and charging puts it right |
| Push the knob in a third time, and hold it | The first page again, with `Push *` for as long as it is held | Check its wires to D8 and GND |
| Turn the knob one click clockwise, slowly | A star after A and after B, one after the other, both gone again at the click, and the number at the right one more than it was | If the number goes down, swap the wires on D1 and D3. If only one of A and B ever has a star, check the other's wire, and the knob's middle leg to GND. If the number moves once for every two clicks, the knob is the kind with a click every half pulse; see [Parts](#parts) |
| Point the tube at a lamp, then cover it | A number of lux and an EV at the top, both larger at the lamp, following within a second or two | "no sensor" means the board did not find the sensor: check its four wires, and that SDA and SCL are not swapped. The screen looks for the sensor again each second. A number that does not follow is a sensor facing the wrong way, or covered. "too dark" in the EV's place is right while it is covered. "too bright" or "unsteady" there, with "--" for the lux, is a sensor with more than 100 000 lux on it, or one that never counts the same twice. A lamp almost against the tube's end can be that bright: with the lamp held off, suspect the sensor or its wiring, and [report it](https://github.com/laoist/lightmeat/issues/6) |
| Press the settings button | The settings again, on "Diagnostics" | It worked if it opened the settings. `Settings *` staying on the screen is a button that was closed already: stuck, or D7 joined to GND |
| Press the settings button once more, turn the knob a click on the main screen, open this screen again as before, and leave its first page alone for 5 seconds | The last line still says what woke the meter: `Woken by`, and then `switch` or `power-up` | `Store failed` there means the board's memory did not keep what the meter is set to. The meter stores what has changed 3 seconds after the last touch, which here is the click that opened the screen, and the turn gave it something to store: with nothing changed it stores nothing, and has nothing to say. The meter tries again by itself, after 10 seconds and then after longer and longer, and the line says what woke the meter again once a store works. If it stays, the meter will forget what it is set to, and its calibration, each time it sleeps or is switched off: [report it](https://github.com/laoist/lightmeat/issues/6), since what a board does when a store fails has not been seen |
| Slide the power switch to off, and back | The screen dark at once, and then the switch-on picture | Check the wire to D9, and which end is on 3V3. With nothing on D9 the meter is always on |

The last line says what woke the meter, which checks the pins that wake the board. Leave the meter on the main screen for 60 seconds, until it sleeps, wake it with the reading button and open the screen again: it should say "Woken by Read". Woken with the knob it says "knob", switched on "switch", and after the battery was joined or Reset was pressed "power-up". If it says something else, [report it](https://github.com/laoist/lightmeat/issues/6): how the board tells what woke it has not run on one yet. Two of those would say that the board would not arm a way of waking: "timer" on a meter that only woke once a control had been held down for some seconds, and "power-up" on a meter that nobody reset. What the meter does then is under ["If the meter will not wake"](#if-the-meter-will-not-wake). While the last line says "Store failed" it does not say what woke the meter.

Three things to know while checking:

- **The light is read about once a second.** The controls show at once, whether or not a reading is being taken. In the dark a reading takes up to two seconds, and the light on the screen is the last one until the next is in.
- **No control changes a setting on this screen**, so nothing can be set wrongly from it. The reading button takes no reading, and what the main screen holds is as it was afterwards. A click of the knob turns to its second page, which has the sensor's own figures, a second click to its third, which has the battery's voltage and says what the meter's calibration is, and a third back to the first. The settings button is the way out, from any page.
- **The meter stays awake there for 5 minutes untouched**, not its usual 60 seconds.

More about the screen is in [Using a lightmeat](using.md#the-diagnostics-screen).

## Printing the case

1. Install a development snapshot of [OpenSCAD](https://openscad.org/downloads.html#snapshots). `case/build.sh` uses the Manifold backend, which the 2021.01 release does not have.
2. Measure your own parts with calipers and correct the numbers at the top of [`case/lightmeat.scad`](../case/lightmeat.scad). They are typical values, and some are already known not to match the parts above; see [Not yet checked](#not-yet-checked).
3. Run `case/build.sh`. It writes `tray.stl`, `lid.stl`, `tube.stl` and `foot.stl` into `case/print/`, each the way up it should be printed, and redraws the picture below.
4. Print all four in matte black PETG. Black matters for the tube, which has to swallow stray light.

![The case pulled apart: the back face with its screen window, knob hole and button hole; the tray with its walls; the shoe foot below](case.png)

### The tube

The tube sets the metering angle, and the meter's is 30°.

- **The 30° tube** has a 6 mm bore and is about 11.2 mm long. The length is measured from the tube's mouth to the sensor's sensitive part, not to the face of the sensor board, and the bore is centred on that part, which is 0.45 mm from the middle of the sensor's package.
- **A 45° tube is the second.** It has the same 6 mm bore and is about 7.2 mm long. It is for pinhole cameras, which see far more than either angle, and for dim light: it passes about a stop more light, so with it the meter reads down to about EV 0.1, where the 30° tube stops at about EV 1.3.
- **Calibrate again after swapping tubes.** The meter has no setting for its tube, and its sum is for the 30° one. With the 45° tube fitted it reads about 1.1 stops high until that is done.

The model does not draw the 30° tube yet. `tube.stl` is still the first model's 45° tube, and a case that holds the longer tube is for [issue 27](https://github.com/laoist/lightmeat/issues/27).

## Putting it together

Solder the wiring with every part loose on the bench, wires about 60 mm long so the lid can fold open beside the tray, and [check the wiring](#checking-the-wiring) before anything goes in the case.

1. If the shoe foot is wanted, fit it first, while the tray is empty: hold it under the bottom edge and drive two screws through the bottom wall from inside. The driver has to come in at a slant over the opposite wall, and the screws cannot be reached at all once the case is closed.
2. Press the tube into the hole in the front face from outside, until its flange meets the face.
3. Lay the sensor face down in its pocket inside the tray, the sensor itself over the end of the tube.
4. Lay the board between its rails, USB-C port in the opening in the left wall.
5. Lay the battery flat, its length running up the case, between the low fence and the two right-hand corner posts.
6. On the lid, push the screen onto the four printed pegs with its glass in the pocket, and fix it with a drop of glue on each peg. Put the knob's shaft through its hole and tighten its nut on the outside. Glue the reading button's body into its fence: nothing is behind it, so a press would otherwise push it into the case. The lid has no hole for the settings button yet (see [Not yet checked](#not-yet-checked)). Until it has, the button stays on its wires inside the case, so load the films, calibrate the meter and check it before closing the lid, or make a hole for it. The case has no slot for the power switch yet either: leave it switched on inside the case, or make a slot for it.
7. Upload the firmware a last time if it has changed.
8. Close the lid and drive a screw into each corner. Push the cap onto the knob.

Nothing in this first model clamps the sensor, the board or the battery, and the tube is a sliding fit. If the sensor, the board or the tube is loose, hold it with a little hot glue or foam tape. Hold the battery with foam tape only, and never with glue: a lithium cell should not be heated, and it has to come out again with no heat, no solvent and no tool.

## Calibration

Each meter needs calibration once, and again whenever its [tube](#the-tube) is changed for another or its firmware is updated across a change that moves its readings, which the release's change list says ([After a change](#after-a-change)). It is stored on the meter and survives a flat battery. It is stored apart from the settings, so it also outlasts whatever resets them: an update to a firmware that keeps its settings another way, or a settings block that was damaged. A meter that has no calibration says "not set" in its "Calibrate" row, and never shows a figure nobody set.

Calibration is one figure, in tenths of a stop from −5 to +5, which the meter adds to every EV it works out. It is set by reading one surface with the meter and with a **reference**: another meter, which is trusted. The meter can be no better than its reference, so choose the reference first.

**Nobody has calibrated a meter by these steps yet.** They are written from [`research/calibration.md`](research/calibration.md), which measured nothing: every figure it has for this meter is a sum.

### What the meter is calibrated to

The meter is calibrated to K = 12.5, and the EV it shows is the EV at ISO 100.

K is the constant that ties how bright a surface is to the exposure a meter gives for it: 2^EV = luminance × ISO ÷ K, with the luminance in candelas per square metre. The standard for hand-held meters, ISO 2720, lets a maker choose K between 10.6 and 13.4, and asks the maker to state it. So two good meters can differ before either is wrong.

Every lightmeat is calibrated to K = 12.5, whatever its reference was built to. [The reference's constant](#the-references-constant) says how.

### The reference

Use the best of these that you have. They are ranked, best first.

| | Reference | Trust it to | What to know |
|---|---|---|---|
| 1 | A hand-held meter known to be good, reading reflected light | 0.1 to 0.3 stop | It shows the EV in tenths. Use its mode for reflected light, not its white dome, which reads the light falling on the subject. A spot meter will do, since the surface is even. An old meter with a selenium or cadmium cell, or one never checked against anything, is not known to be good |
| 2 | A lux meter and a card of known reflectance | About 0.2 stop, in light of 500 lux or more | The only reference that does not lean on another exposure meter: it tests the constant itself. In dim light a cheap lux meter is too coarse: about 0.26 stop out at 50 lux. So it is for calibrating, and for the stations in daylight, and not for the dim ones. The card must be matt and evenly lit, and that it reflects 18% or 90% is its maker's word |
| 3 | A camera's own meter | About a third of a stop | It shows thirds or halves of a stop, so it can be read only to a sixth of a stop either way. It reads through its lens, so it includes the light the lens loses |
| 4 | A phone metering app | A stop either way | The last choice, and only when there is nothing else. Read the warning below first |

**A phone app is the weakest of the four, and may be badly out.** The research found one test of phone apps against a real meter, of two phones: one was two thirds of a stop under the meter, and the other two stops over. A second test, of apps that show lux, found errors of up to 113%, with no pattern to them: an app set right at one light level was not right at another. No app maker's figure for accuracy was found. A meter calibrated against an app is as far out as that phone is, and nothing in this guide can tell you how far that is. If an app is all there is, write "phone app" and the phone in the record, and calibrate again when a better reference can be borrowed. An app becomes usable once it has itself been set against a hand-held meter or a camera on the same surface.

How to read each as an EV:

- **A hand-held meter.** Set it to ISO 100 and read its EV.
- **A camera.** Set it to ISO 100, never to auto-ISO, to its averaging or centre-weighted pattern, and to one aperture. Point it at the surface so that nothing else is in the frame; it need not be in focus. Read the time it gives. EV = log2(aperture² ÷ time). At f/8, 1 second is EV 6 and each halving of the time is one EV more: 1/2 s is EV 7, 1/30 s is EV 11 and 1/125 s is EV 13. A time a third of a stop shorter is a third of an EV more.
- **A lux meter and a card.** Hold the lux meter flat against the card, facing the way the card faces, read the lux, and take it away before the meter reads the card. Off the grey side of a card that reflects 18%, EV = log2(lux) − 1.13. Off a white side that reflects 90%, EV = log2(lux) + 1.20. With 1000 lux on the card that is EV 8.8 off the grey and EV 11.2 off the white. The sum is for K = 12.5: a matt surface that reflects a share of the light on it has a luminance of that share × lux ÷ π, and 2^EV = 8 × luminance. A card maker's advice to add half a stop to a reading off the grey side is about what suits a subject, and has no place here.
- **A phone app.** Set it to ISO 100 and read its EV. If it shows only an aperture and a time, use the camera's sum.

### The reference's constant

Look in the reference's manual for its constant, K. The correction is log2(the reference's K ÷ 12.5), in stops, and it is **added to the reference's EV** before the two meters are compared.

| The reference's manual states | Add to the reference's EV | Why |
|---|---|---|
| K = 12.5 | 0 | It is the meter's own constant. Sekonic states it for its L-308X |
| K = 14 | 0.16 | log2(14 ÷ 12.5) = 0.16. Kenko states it for its KFM-1100 |
| Another K | log2(K ÷ 12.5) | Positive when K is over 12.5, and negative when it is under |
| Nothing: it is a lux meter and a card | 0 | Its EV is worked out with K = 12.5 in the sum, so there is nothing to allow for |
| No constant | 0 | Nothing can be allowed for. Write "not stated" in the record. The meter then takes on the reference's constant, whatever it is, and the two that makers state are 0.16 stop apart |

Most makers state none: of the seven hand-held meters the research read, only those two do. It read no camera maker's statement. A secondary source gives 12.5 for Canon and Nikon and 14 for Pentax, which is not confirmed, so write "not stated" unless the camera's own manual says.

Why the correction is added: for the same surface, a meter built to K = 14 shows a lower EV than one built to 12.5, and so gives 0.16 stop more exposure. A lightmeat calibrated to 12.5 must therefore show 0.16 EV more than a reference built to 14. It then gives 0.16 stop less exposure than that reference, and that is not a fault in either.

A worked example. The reference's manual states K = 14, and on the surface the reference shows EV 11.3. The meter shows EV 10.7, and its "Calibrate" row says "not set", which counts as 0.0.

- The correction is log2(14 ÷ 12.5) = log2(1.12) = 0.16.
- The meter should show 11.3 + 0.16 = 11.46.
- The change is 11.46 − 10.7 = 0.76, which is 0.8 to the nearest tenth.
- The new calibration figure is 0.0 + 0.8 = +0.8.

With +0.8 set, the meter shows EV 11.5 where the reference shows 11.3. At ISO 100 and f/8 the reference's 11.3 is 1/39 s, and the 11.46 the meter was set to is 1/44 s: the shorter time, so less exposure, by 0.16 stop. The knob moves in tenths, so 0.04 stop of the 0.8 is rounding.

One doubt remains about K = 14. It is outside the 10.6 to 13.4 the standard allows. The standard has a second constant, 1.26 times the first, for film speeds on the DIN scale, and 14 is inside its limits. Which of the two a maker that states 14 means was not found ([`research/standards.md`](research/standards.md), section 4). The 0.16 takes it to be the first. The record keeps the constant as the manual states it, so the figure can be worked again if that is settled.

### What calibration needs

- **The reference**, with a fresh battery.
- **One matt, neutral surface.** A sheet of matt white mounting board about 60 × 80 cm is best, because it can be carried from place to place for [checking the meter](#checking-the-meter). A matt white or grey wall will do. A grey card will do if the meter and the reference can each be held 15 cm from it.
- **A copy of the [record sheet](validation/record.md)**, and a pen.

### A fair comparison

Every reading in calibration, and in checking the meter, keeps these rules.

- **The surface more than fills what each meter sees.** The meter reads a circle about half as wide as the meter is far from the surface: 27 cm across from half a metre, and 8 cm across from 15 cm. Nobody has measured how sharp the circle's edge is, so keep it well inside the surface. A camera with a wide lens sees much more: go nearer until nothing else is in its frame. The two need not be at the same distance, because an even matt surface is as bright from one metre as from two.
- **Matt.** No shine on it: a painted matt wall, white mounting board or a grey card.
- **Neutral.** White or grey. The sensor, a camera and a film each see colours a little differently, so a coloured wall makes them disagree for a reason that is not calibration.
- **Evenly lit.** With the meter on the diagnostics screen, tilt it about 5° to each side and watch the EV. If it moves by more than 0.1, the surface is not evenly lit, or something else is in view.
- **Steady light.** An overcast sky, open shade, or a room lit by a window with no sun on the surface. Not sun through moving cloud. After dark, a filament lamp: a cheap LED lamp or a fluorescent tube can flicker faster than the eye sees.
- **No shadow and no light of your own.** Stand so that neither the meter, your hand nor your body shades the surface. In a dim room, keep a phone's screen and pale clothing from lighting it.
- **The same part of the surface, square on, one meter straight after the other.** Seconds apart, not minutes.
- **The reference at ISO 100, and read as an EV.** The EV on the meter's diagnostics screen is the EV at ISO 100 whatever film or camera is set.

### The steps

The readings are taken on the first page of the [diagnostics screen](using.md#the-diagnostics-screen), where the meter reads the light again about once a second and no control changes anything. The "Calibrate" row is opened only to set the figure.

1. Fill in the top of the record: the date, the meter, its tube, the surface, and the reference with its constant and the correction that goes with it.
2. Press the settings button to open the settings. Turn the knob back two clicks, to "Firmware", and write down the version or commit it shows. Turn back one more click, to "Calibrate", and write down what it shows. A meter that has never been calibrated shows "not set": it adds nothing, so its figure counts as 0.0 in step 8.
3. Turn the knob on two clicks, to "Diagnostics", and click it. The screen shows the light in lux at the top left and the EV at the top right.
4. Find daylight in which the reference shows about EV 12 to 13 on the surface: beside a window on a bright day with no sun on the surface, or outdoors in open shade. Move the surface nearer the window or further from it until the reference shows that.
5. Check that the surface is evenly lit, by the tilt in the rules above.
6. Point the meter's front face square at the surface and write down the EV it shows. Read the same part of the surface with the reference straight afterwards, and write down its EV.
7. Add the correction for the reference's constant to the reference's EV. That is the EV the meter should show.
8. Take the EV the meter shows from the EV it should show, and round the answer to the nearest tenth. Add that to the calibration figure from step 2. That is the new figure. The worked example under [The reference's constant](#the-references-constant) does this step and the one before it.
9. Press the settings button, which goes back to the settings, on "Diagnostics". Turn the knob back two clicks, to "Calibrate". The row above it, "Cal lock", is its lock, and what it says now is what counts:
   - **If it says "on"**, a click on "Calibrate" would open nothing. Turn back one more click, to "Cal lock", and click: it says "off". Turn on one click, to "Calibrate". A meter that showed a figure in step 2 says "on" the first time this step is reached.
   - **If it says "--" or "off"**, there is nothing to do here. "--" is a meter with no calibration, which has nothing to lock. "off" is a lock taken off already, or a first figure set, since the settings were opened.

   Click to open the row: its value is then highlighted. Turn the knob until it shows the new figure; each click is a tenth of a stop, and from "not set" the first click on shows "+0.1". It is the turn that sets the calibration: if the new figure is +0.0 on a meter that showed "not set", turn one click on and one back, so that the row shows "+0.0". Click again to close the row.
10. Turn the knob on two clicks, to "Diagnostics", and click. Read the surface again with the meter and with the reference. The meter should now show the reference's EV plus the correction, within 0.1. If it does not, the light has changed or a reading was wrong: go back to step 6. "Cal lock" does not say "on" when step 9 comes round again, whichever meter it is.
11. Write the new figure in the record. Write it on a strip of tape inside the lid as well, with the date and the tube it is for.
12. If the meter is to be checked now, stay on the diagnostics screen and go on to [Checking the meter](#checking-the-meter). If not, press the settings button twice to go back to the main screen, which locks the calibration again.

Seven things to know:

- **Read on the first page**, the one with "Read" and "Settings" on its second line. A click of the knob there turns to the sensor's page, where a turn can hold the sensor at one sensitivity. If the second line says "Counts", click once: the first page comes back, and it is always read by the meter's own rule.
- **Take no notice of an EV at the top right while "Calibrate" is open.** It is the EV of the last reading taken with the reading button, which may be an old one. The readings that count here are the diagnostics screen's.
- **The figure is stored 3 seconds after the knob was last touched**, and before the meter sleeps or is switched off if that comes first. Do not take the battery off before then.
- **The meter stays awake for 5 minutes untouched** on the diagnostics screen and while "Calibrate" is open, not its usual 60 seconds. If it does sleep, nothing is lost: wake it with the knob and open the diagnostics screen again.
- **The calibration's lock goes back on by itself**: whenever the settings are left for the main screen, and each time the meter wakes or is switched on. So nothing has to be done after step 10 to guard the figure, and a meter that slept on the way after a figure was set has its lock on again at step 9. Going to the diagnostics screen and back does not put it on. It is not stored, and taking it off writes nothing. The third page of the diagnostics screen says what the calibration is, in the row's own words, so the figure can be looked at from there without opening anything.
- **What figure to expect.** With the 30° tube, somewhere between about −0.7 and +0.8. That is the research's judgement of −0.5 to +1.0, less the 0.2 stop it allowed for the lux figure of the sensor library the meter then read through, and nothing has been measured. With the 45° tube it should come out about 1.1 stops lower. If the figure is further out than that, stop and find out why before going on: the tube, the sensor's position over it, or the reference.
- **A rough check in clear sun.** Pointed at an ordinary sunlit scene with no sky in it, a calibrated meter should show about EV 15. If it shows 13 or 17, something is wrong that calibration should not be asked to hide.

## Checking the meter

Calibration makes the meter agree with the reference at one light level. Checking finds out whether it agrees at the others. The surface is read at nine **stations**, from full sun to as dark as the meter reads, in daylight and in tungsten light. A station is one place and one light: the surface, lit one way, read by the meter and by the reference.

It takes about an hour and a half, in three sittings on one day: half an hour around midday, twenty minutes in dim daylight or at dusk, and half an hour after dark.

**Nobody has run this yet.** The stations' EVs are sums and not readings, and whether a meter can meet the pass mark has not been tried. A meter that fails may be showing a fault in the design and not in the build, so [report](https://github.com/laoist/lightmeat/issues/6) what you find either way.

### The pass mark

At each station the **difference** is the meter's EV less the reference's EV, with the correction for the reference's constant already added to the reference's. A positive difference means the meter reads brighter than the reference, so its result gives less exposure.

| Stations | The reference's EV | The station passes when the difference is |
|---|---|---|
| 1 to 7, in daylight | Over 16 | Written down, and not marked |
| 1 to 7, in daylight | 4 to 16: the main range | Between −0.3 and +0.3 |
| 1 to 7, in daylight | Under 4, down to where the meter says "too dark": the dark end | Between −0.5 and +0.5 |
| 8 and 9, in tungsten light | Any | Between −0.5 and +0.5 |

- **0.3 is as tight as a builder's reference can show.** Two good meters differ by about a third of a stop before either is wrong, so a tighter mark could not be told from the reference's own error. It will be tightened when a better reference allows.
- **0.5 at the dark end.** In the dark the sensor reports a little light that is not there, and one adjustment cannot remove it. On a typical sensor it makes the meter read about 0.03 stop high at EV 4, and about 0.3 stop high at the darkest it reads, which is about EV 1.3.
- **0.5 in tungsten light.** The sensor does not see a filament lamp as it sees other light. By its maker's chart it reads one about 0.14 stop higher than a white LED lamp that is as bright to the eye. The reference has a colour response of its own.
- **Over EV 16** is a white surface in full sun. It is read and written down, and not marked.
- **Against a phone app, a pass says the meter agrees with that phone**, and no more.

### What checking needs

- **The calibrated meter**, charged, and with the firmware it will be used with.
- **The reference and the surface used for calibration.** One board carried from station to station is better than a different wall at each.
- **A filament lamp**: a halogen bulb in a plain holder, with no dimmer. Dimming a filament changes its colour, so move the lamp instead. A warm white LED bulb will not do in its place: it looks the same colour, and the sensor reads it about 0.06 stop low where it reads a filament about 0.14 high.
- **Black tape**, or a thumb, to cover the tube.
- **The record** begun at calibration. A thermometer, if there is one.

### At each station

Keep the [rules for a fair comparison](#a-fair-comparison), and stay on the first page of the diagnostics screen. From calibrating to the end of the last station the "Calibrate" row is not opened.

1. Move the surface, or wait for the light, until the reference shows about the EV the station aims for.
2. Check that the surface is evenly lit, by the tilt.
3. Point the meter square at the surface, hold it still, and write down the lux and the EV it shows. Count ten seconds and write both down again. Count ten more and write them down a third time. The screen reads again by itself, so there is nothing to press. In the dark a reading takes up to two seconds, and ten seconds is long enough for a new one at any station.
4. Read the same part of the surface with the reference, straight afterwards, and write down its EV.
5. Add the correction for the reference's constant to the reference's EV.
6. Of the meter's three EVs, take the middle one in size, and take the answer to step 5 from it. That is the station's difference.
7. Mark the station "pass" or "fail". It passes when its difference is inside [the pass mark](#the-pass-mark) and its three readings agree: within 0.1 of each other where the reference's EV is 4 or more, and within 0.2 below that.

| | Station | Light | Aim for about | Its mark, if the EV is as aimed |
|---|---|---|---|---|
| 1 | The surface in full sun, outdoors | Daylight | EV 16 to 17 | Not marked |
| 2 | Outdoors in open shade, or under an overcast sky | Daylight | EV 12 to 14 | Within 0.3 |
| 3 | Indoors beside a window, where it was calibrated | Daylight | EV 12 to 13 | Within 0.3 |
| 4 | Indoors, across the room from the window | Daylight | EV 6 to 8 | Within 0.3 |
| 5 | Indoors with the curtains nearly closed, or at dusk | Daylight | EV 5 to 6 | Within 0.3 |
| 6 | Darker still | Daylight | EV 3 to 4 | Within 0.5 |
| 7 | As dark as still gives an EV and not "too dark" | Daylight, or whatever there is | EV 1.5 to 2.5 | Within 0.5 |
| 8 | At night, the filament lamp about a metre from the surface, and no other light | Tungsten | EV 6 to 8 | Within 0.5 |
| 9 | The same lamp moved well back, or turned to bounce off the ceiling | Tungsten | EV 4 to 5 | Within 0.5 |

- **The aims are what the reference should show on the surface.** They were worked out for a white surface, from a table of the light in everyday places: a living room is about 50 lux, an overcast day 1000, and daylight out of the sun 10 000 to 25 000. A grey card is about two stops darker than a white board in the same place, so it wants brighter places.
- **The mark goes by the EV the reference really shows**, not by the station's number. A station 5 that comes out at EV 3.8 is marked as the dark end.
- **Station 7** is a room at night with its own light off and a door a little open onto a lit hall. Open the door until the meter gives an EV and not "too dark", and then a little more.
- **Between stations 3 and 6 the sensor changes its sensitivity six times**, at about EV 11, 10, 8, 7, 6 and 5, from the way it reads daylight to the way it reads the dark. Each of those moves by the meter's calibration figure: with +0.5 set, they are at 11.5, 10.5 and so on. Nobody has yet seen whether a reading jumps at a change. If two stations next to each other disagree, take more between them, one on each side of each change that lies there.
- **Tungsten against daylight.** Take station 4's difference from station 8's, and station 5's from station 9's, and write both down. That is how much higher this meter reads in tungsten light than in daylight. It is not marked.

### The covered reading

In a dim room, cover the tube completely with the tape or a thumb. With the meter on the diagnostics screen, click the knob to turn to its second page, the sensor's, and turn the knob one click back. The bottom line then says "Held at x2 800ms": the sensor is kept at its most sensitive setting, gain 2 and 800 ms. Write down the counts ten times, ten seconds apart. They are read again about every two seconds.

The screen should say "too dark" at the top right beside every one. An EV there means light is leaking in. A steady 3 counts is what the sensor's maker gives as typical. Counts that hop between 0 and 2, 3 or 4 are what the maker's own picture of a sensor in the dark shows.

Nothing is done with these ten figures yet. They are how it will be known whether the meter should one day store a dark reading and take it off every reading: that is worth doing only if a built meter's covered readings are steady.

Click the knob when it is done. That turns back to the first page, and puts the sensor back to being read by the meter's own rule.

### The sensor's own figures

The second page of the diagnostics screen shows what the sensor itself gave: its counts, the counts of its white channel, and the gain and integration time they were taken at. A click of the knob on the diagnostics screen turns to it, and a click turns back. On it a turn of the knob holds the sensor at one sensitivity, which the bottom line names, as "Held at x2 800ms". Turned to "By rule", the meter chooses as it does for a reading. More about the page is in [Using a lightmeat](using.md#the-diagnostics-screen).

Four more checks use it. **Nobody has run them.** None is marked, and the meter passes or fails without them. They answer questions the design still has, so write down what you find and [report](https://github.com/laoist/lightmeat/issues/6) it. Why each is asked is in [`research/reading-darker.md`](research/reading-darker.md), section 7, but for the third, which is in the [spec](spec-v1.md) under "The sensor's rest".

| Check | Hold the sensor at | Do this | Write down |
|---|---|---|---|
| Whether the counts halve when the light halves | "x2 800ms": gain 2 and 800 ms | In a dark room, with one small steady lamp and the meter on a table, find the distance at which it counts about 80. Move the lamp to 1.41 times that distance, which halves the light, and again, until it counts about 5 | The distance and the counts at each step, and the counts with the tube covered. Less the covered counts, they should halve at each step. Where they stop halving is as dark as this sensor reads |
| Which lux a count is | "x2 100ms": gain 2 and 100 ms | Put the bare sensor board, with no tube, beside a lux meter in even light of about 50 lux | The lux meter's figure and the counts. At 50 lux the figure the meter uses makes about 1490 counts, and the sensor maker's older figure about 1740 |
| Whether the meter gets the same light by its own steps | "By rule", and then the setting the bottom line showed | In a dark room, with one small steady lamp, find places where the meter shows about EV 2, 5, 7 and 9. At each, read by the rule, and then hold the setting it chose, with nothing moved | The lux and the counts both ways, five of each. In the dark the meter passes over settings that could not be enough, and goes a long way in one change. The two should agree as well as five readings of one kind do. If the rule's are lower, or "too dark", the sensor needs a longer rest after a change |
| The white channel in three lights | "By rule" | Read daylight, a white LED bulb and a halogen lamp, one after another | "Counts" and "White" in each. The maker says that a light with much infrared in it, such as a halogen lamp, counts over twice as much on the white channel as other lights of the same lux. It shows no daylight |

Held at a sensitivity, the lux and the EV at the top are still worked out from the counts. They are the light only where the counts are not very few. At 65535 the sensor is full, as many as it counts: the top line then says "--" and "too bright", for that sensitivity, and no lux or EV is made. It says the same of counts that make more than 100 000 lux, at any sensitivity, since the meter reads no light past that. For the checks above, a full sensor means the light is too much for the sensitivity named: move the lamp away.

### If the reference cannot read that dark

With its 30° tube the meter reads down to about EV 1.3. Of the hand-held meters the research read, the Sekonic and the Gossen read down to EV 0 and the KEKS and the Voigtländer to EV 1, though those two makers do not say at which ISO. That is far enough. The Kenko stops at EV 2.5, which is not. How dark a camera's own meter reads is in its manual. Where the reference shows nothing, or its own low-light warning, write "no reference" for the station. That is neither a pass nor a fail.

A digital camera in manual mode can stand in, because the meter's own result can be tried on it. **This is the research's own method, and nobody has tried it.** It rests on a camera's sensor answering in step with the time it is open, which was not checked against a source.

1. Put the camera on a tripod, in manual, at ISO 100 and one aperture that never changes, such as f/2.8, with the surface filling the frame and out of focus.
2. On the meter's main screen, load a custom film left at no correction, with the rated ISO at 100 and no compensation, and set that aperture. The time the meter gives after a press of the reading button is then the metered time. Where it is a shutter speed with a leftover, allow for the leftover on the camera.
3. At station 4, where the meter and the reference agree, take a picture at the meter's time. Look at its histogram and note where the hump sits.
4. At the dark station, take a picture at the meter's time, one a third of a stop longer and one a third of a stop shorter.
5. The picture whose hump sits where station 4's did is the right exposure. If it is the one at the meter's time, the difference is 0. If it is the one a third longer, the meter reads 0.3 high there, and the difference is +0.3. If it is the one a third shorter, the difference is −0.3.

It tells thirds of a stop and no finer. If none of the three matches, the meter is more than a third of a stop out there, and this method cannot say whether it is inside the half: write down what was seen, and leave the station at "no reference".

### Whether the meter passes

The meter passes when all of these hold:

| Check | Passes when |
|---|---|
| Each marked station | It is marked "pass" |
| Stations next to each other in the same light: 2 and 3, 3 and 4, 4 and 5, 5 and 6, 6 and 7, 8 and 9 | Their differences are within 0.3 of each other |
| The calibration figure | The "Calibrate" row shows the same figure at the end as was set |

Station 1 is not marked, and a station at "no reference" neither passes nor fails. Say in the record which those were.

What a failure points to:

| What the record shows | What it points to | What to do |
|---|---|---|
| Every difference out by about the same amount | The calibration was set on a bad reading | Calibrate again and read the stations again |
| The differences climb or fall steadily from station 3 to station 1 | The sensor's correction for bright light does not fit this one | Write it down and report it. It is a finding for the firmware |
| The meter reads higher and higher below station 5 | The light the sensor reports that is not there | Write it down with the covered readings. Together they decide whether the meter should store a dark reading |
| A jump between two stations next to each other | The sensor changing how it reads | Find the EV at which it jumps, with readings in between, and report it |
| Only stations 8 and 9 are out, reading high | The sensor's answer to tungsten light, expected at about 0.14 stop | Write down how much. In use it is a compensation of that size, for more exposure, set by hand in tungsten light |
| The three readings at a station do not agree | Light that is not steady, a lamp that flickers, or at stations 6 and 7 the sensor itself | Find steadier light and read again |

### The record

One record is kept for each meter: the [record sheet](validation/record.md), filled in. It says which firmware, which tube and which reference the figures belong to, and a calibration figure means nothing without them.

- **The project's own meters' records go in [`docs/validation/`](validation/)**, one file for each run, named by its date and the meter, such as `2027-01-16-first-meter.md`.
- **Other builders post theirs in [issue 6](https://github.com/laoist/lightmeat/issues/6)**, and keep a copy.
- **The calibration figure goes on the meter too**: the strip of tape inside the lid, from step 11 of the calibration.

### After a change

The record is what a later change is checked against. Not its EVs, which belong to the light on the day, but its differences.

| What changed | What to do |
|---|---|
| The firmware, in the sum from lux to EV or in how the sensor is read | Calibrate again, and write down the new figure. Then stations 1, 3 and 7 again, against the same reference. Each difference should be within 0.1 of the one in the record |
| The firmware, elsewhere | Nothing to read again. Look at the "Calibrate" row, as below |
| The way the firmware was put on, if it erased the board | Set the figure again from the tape, as below |
| The tube | Calibrate again, write down the new figure, then stations 1 and 7 |
| The sensor board | Calibrate again, and check the meter from the start |
| The reference | Station 3 with the old reference and with the new, to know how far apart they are |

**The release's change list says when an update of the firmware moves a reading.** A meter is calibrated to one firmware, and a change to the sum from lux to EV, or to how the sensor is read, can move its readings with nothing on the screen to say so. A change that does is listed first in its release's change list, as a breaking change, with how far a reading moves and the words to calibrate again. The change list is [`CHANGELOG.md`](../CHANGELOG.md), and each release's page has its own part of it.

- **Read every release from the firmware in the record to the new one**, not only the last.
- **The version's number does not say.** While it is under 1.0.0 such a release raises the middle number, as a new feature does.
- **A firmware built from a commit between two releases has no change list.** There the commits say, as `git log` shows them: a breaking change has a `!` before the colon of its title, and its message says how far a reading moves.

No release has had such a change yet. The rule that makes a change say so is in [`CONTRIBUTING.md`](../CONTRIBUTING.md#a-change-that-moves-a-reading).

**After any update of the firmware, compare the "Calibrate" row with the figure on the tape in the lid.** The calibration is stored apart from the settings, and an update is meant to leave it as it was. The one update that does not is the one that first stored it apart: a firmware from before kept it with the settings, and the row says "not set" after it.

- **A firmware that stores the settings in a new layout does not read the old ones.** The cameras, the films and the sleep setting start as new, and the calibration stays. A release that does this is marked as a breaking change in its change list.
- **If the row says "not set", the meter has no calibration** and adds nothing to its readings. That is what it says after the board's memory has been erased, which some ways of installing a firmware do. If a figure is stored and is damaged or cannot be read, the row says "not read", and the main screen says "Cal not read": switch the meter off and on first. It never shows a figure it cannot trust. Set the figure again from the tape: open the row and turn to it. Such a meter has nothing to lock, so the row opens at a click, and "Cal lock", the row above, says "--".
- **If the row shows a figure that is not the tape's**, it has been turned since the tape was written. The calibration's lock stops a stray turn only while it is on: not one made straight after a first figure was set, before the settings were left, and not one made under a firmware from before the lock. Set it from the tape, or calibrate again: turn to "Cal lock", the row above, and click so that it says "off", then turn on one click and open the row.

None of this has been seen on a board: not that an ordinary update keeps the settings, and not that one with a new layout keeps the calibration.

## If the meter will not wake

- **Look at the power switch.** Switched off, no control does anything.
- **Use another control.** A control that was held closed as the meter went to sleep, such as a button pressed in a bag, cannot wake it afterwards, even once it has been let go, until something else has woken it. If the reading button does nothing, press or turn the knob; if the knob does nothing, press the reading button.
- **Switch it off and on again.** That always starts it, with every control working and nothing lost.
- **The settings button never wakes it.** It works only on a meter that is awake.
- **Hold a control down for 10 seconds.** The meter does not sleep with nothing armed to wake it. If the board will not arm the controls, the meter wakes by itself every 10 seconds instead, lights nothing, and looks for a control that is held: the reading button held that long wakes it, and it then says "Woken by timer" on its diagnostics screen. A control that is stuck closed wakes such a meter too, at every look, until it is let go. If the board will not arm the power switch, the meter looks for the switch every 10 seconds in the same way, so switching off, and switching on again, can each take that long, and a meter switched on so is asleep until a control wakes it. Neither is expected on a meter wired as above: [report it](https://github.com/laoist/lightmeat/issues/6).
- **A meter that shows the switch-on picture every minute, untouched,** could arm nothing at all to wake it, and restarts where it would have slept. It works, and it is awake all the while, so its battery lasts no longer than a meter left on does, about seven and a half hours by the [spec](spec-v1.md)'s estimate, and switched off it goes on restarting until it is flat. That is not expected either: [report it](https://github.com/laoist/lightmeat/issues/6).

What is left is a flat battery, which charging puts right, and the board's Reset button, inside the case. A battery that is getting low is said before it is flat: the main screen shows a small battery at its top right, in the rated ISO's place for a second in every four, and the third page of the diagnostics screen says `Battery low`.

## Not yet checked

These need the real parts, and are what [issue 6](https://github.com/laoist/lightmeat/issues/6) still asks for.

- **The firmware on a board.** It builds, and it has not run on one.
- **The wiring picture against a real board**, above all which battery pad is which. Seeed's page says the negative pad is "the side closest to the USB port".
- **The settings button on D7.** D7 is the chip's serial receive pin: an input with a pull-up, so a switch to GND there should be harmless. That is from the data sheet, and has not been tried.
- **The power switch on D9.** How the board reads the switch and wakes on it has not run on a board. What is to be tried is under "Power switch untried" in the [spec](spec-v1.md)'s known risks, and what a switched-off meter draws is under "Current when switched off".
- **The battery's three parts.** Reading the battery through them is written from the makers' documents and has not run on a board. What is to be tried is in the [spec](spec-v1.md)'s known risks, under "The voltage at which the battery is low is from a data sheet", "How well the pin reads the battery", "A meter built without the battery's three parts" and "A low battery on charge", with what they add to a sleeping meter's current under "Current while asleep". The case has no place made for them either: they lie on their wires beside the board until the next case ([#27](https://github.com/laoist/lightmeat/issues/27)).
- **A slot for the power switch.** The case has none. Where the switch goes is for [issue 19](https://github.com/laoist/lightmeat/issues/19).
- **A hole for the settings button.** The lid has no hole or fence for it. Where it goes, and how it is told from the reading button by touch, is for [issue 19](https://github.com/laoist/lightmeat/issues/19).
- **The case's sizes.** Three do not suit the parts above, going by the sellers' published sizes and the model's own numbers:
  - The sensor's pocket is 18 × 13 mm (`sensor_board`). The Adafruit 4162 board now sold is 25.4 × 17.8 mm, with the sensor at the middle of one long edge, which does not go in; the maker's page says the board took this shape in April 2022, and some retailers still list the older 16.6 × 16.5 mm ([`research/case-design.md`](research/case-design.md), section 2). Where the sensor sits on that board, and whether the connectors on it let it lie face down, also need looking at.
  - The battery's space is 17.75 mm wide, between the fence and the corner posts, for a cell 17 mm wide. The model's own battery (`battery`) is 20 mm wide, which does not go in.
  - Nothing is behind the reading button, and its hole (`button_plunger_d`) suits only a switch 7 mm tall or more; see the note under Parts.
- **The shoe foot's screws.** They are driven from inside the tray, where a driver barely reaches, so the foot does not come off without opening the case.
- **The tube.** None has been printed, and the metering angle has not been measured. How to measure it with one lamp is in [`research/metering-angle.md`](research/metering-angle.md).
- **A test print**, and whether the parts go together in the order above. The print files join the repo once they fit.
- **A photo of a finished build.**
- **The stored calibration on a board.** That it outlasts the settings is tested on a computer. On a board it is to be seen that a meter started for the first time, with nothing stored, says "not set"; that an update over what an earlier firmware stored keeps the figure; and that taking the battery off while the figure is being stored leaves the old figure or the new one, and no other.
- **A part that does not answer.** What the meter does about one is tested on a computer, against stand-ins that are made to fail, and none of it has been seen on a board:
  - **The sensor, part way through a read.** With the diagnostics screen showing a light, take one of the sensor's wires off: the top line should say "no sensor" within a second or two, with no lux and no EV, and the light should be back once the wire is. The same with the reading button on the main screen: "no sensor", which stays until the next reading, and never a number: not a new one, and not the one before.
  - **A store that fails.** There is no way to make the board's memory fail from outside. If "Store failed" is ever seen, on the main screen or the diagnostics screen, what the meter did next, and what it woke as, is worth writing down.
  - **A way of waking that the board will not arm.** It takes a firmware changed for the purpose, with a control moved to a pin that cannot wake the board. That meter should wake by itself every 10 seconds and to a control that is held, and say "Woken by timer". Whether a meter that can arm nothing restarts, shows the switch-on picture, and says "Woken by power-up" is to be seen the same way.
- **Calibration on a real meter**, and how far the adjustment has to go. Nobody has followed [Calibration](#calibration) or [Checking the meter](#checking-the-meter) with a meter in the hand.
- **Whether a meter can meet the pass mark.** It is a sum until the nine stations have been read. The first filled record goes in [`docs/validation/`](validation/).
- **What the covered reading shows.** It decides whether the meter should store a dark reading.
- **The sensor's own figures on a real sensor.** Holding the sensor at one sensitivity, and reading its white channel, have run only against a stand-in for the sensor. Whether the white channel's counts follow the gain and the integration time as the ordinary ones do is taken from the maker's charts and not from its words.
- **Calibrating with the lid open.** Until the lid has a hole for the settings button, the diagnostics screen is reached with the case open. Whether light then gets to the sensor from behind has not been looked at.

The known risks in the [spec](spec-v1.md), such as the low-light floor and battery life, are measured under [issue 7](https://github.com/laoist/lightmeat/issues/7).

## Sources

- Seeed XIAO ESP32-S3, bootloader mode and battery pads: https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/
- Adafruit 4162 board size, as listed by Mouser: https://www.mouser.com/ProductDetail/485-4162
- The power switch's price is the rough figure in [`research/power-switch.md`](research/power-switch.md), which saw one listing and only as a search snippet.
- The resistors' and the capacitor's price is a rough figure for three common parts, and was not read from a listing.
- Prices: the product pages linked in the parts table, read on 2026-12-16. The screen's price is from marketplace listings, which ranged from $4.50 to about $14 for one.
