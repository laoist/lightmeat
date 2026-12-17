# Building a lightmeat

How to build one meter: what to buy, how to wire it, how to put the firmware on it, how to print and close the case, and how to calibrate it.

**Nobody has built one from this guide yet.** It is written from the design: the firmware in `src/`, the case model in `case/` and the makers' own pages. What still has to be checked against real parts is listed in [Not yet checked](#not-yet-checked); until that list is empty, expect to adjust as you go, and please report what you find in [issue 6](https://github.com/laoist/lightmeat/issues/6).

## Parts

Prices are in US dollars, as listed on 2026-12-16, before postage. All of it comes to about $36.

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
| Screws | Six M2 self-tapping screws, 6 mm long | $2 | Any hardware shop |
| Case | About 30 g of matte black PETG | $1 | |

You also need thin stranded wire, a soldering iron, a USB-C cable that carries data, and a 3D printer.

Four things to get right when buying:

- **The screen.** Modules that look the same are sold with an SH1106 driver, which this firmware does not drive, and with six or seven pins (SPI), which it does not use. The order of the GND and VCC pins also differs between sellers: read the labels on the board you receive, not a picture. The lid holds the board by its four mounting holes, which the model expects 23.5 × 23.8 mm apart.
- **The knob.** One pulse for each click felt. A knob with a click every half pulse counts one step for every two clicks; see "Knob type" in the [spec](spec-v1.md)'s known risks.
- **The reading button.** The back face is 2.5 mm thick, so the common 5 mm switch, whose plunger stands 1.5 mm above its body, would end below the surface. A 7 mm one stands about 1 mm proud. [Adafruit 367](https://www.adafruit.com/product/367) is the 5 mm kind.
- **The power switch.** It needs three legs, of which the middle one is joined to one end or the other as the lever slides. A switch with two legs will not do. It carries no current, so any rating is enough.

## Wiring

![Wiring, in three pictures: the screen and the light sensor each on GND, 3V3, D5 and D4; the reading button on D0; the knob on D1, D3 and D8; the settings button on D7; the power switch on D9, 3V3 and GND; the battery on the pads under the board](wiring.svg)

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

No resistors or other parts are needed: each button, and each contact of the knob, joins its pin to GND and the board's own pull-up resistors do the rest.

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

If it cannot find the board, put the board in bootloader mode and run step 4 again: unplug it, hold its BOOT button, plug it in while still holding, then let go. Press the board's Reset button afterwards to start the meter.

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
| Hold the knob pushed in | `Push *` | Check its wires to D8 and GND |
| Turn the knob one click clockwise, slowly | A star after A and after B, one after the other, both gone again at the click, and the number at the right one more than it was | If the number goes down, swap the wires on D1 and D3. If only one of A and B ever has a star, check the other's wire, and the knob's middle leg to GND. If the number moves once for every two clicks, the knob is the kind with a click every half pulse; see [Parts](#parts) |
| Point the tube at a lamp, then cover it | A number of lux and an EV at the top, both larger at the lamp, following within a second or two | "no sensor" means the board did not find the sensor: check its four wires, and that SDA and SCL are not swapped, then switch off and on. A number that does not follow is a sensor facing the wrong way, or covered |
| Press the settings button | The settings again, on "Diagnostics" | It worked if it opened the settings. `Settings *` staying on the screen is a button that was closed already: stuck, or D7 joined to GND |
| Slide the power switch to off, and back | The screen dark at once, and then the switch-on picture | Check the wire to D9, and which end is on 3V3. With nothing on D9 the meter is always on |

The last line says what woke the meter, which checks the pins that wake the board. Leave the meter on the main screen for 60 seconds, until it sleeps, wake it with the reading button and open the screen again: it should say "Woken by Read". Woken with the knob it says "knob", switched on "switch", and after the battery was joined or Reset was pressed "power-up". If it says something else, [report it](https://github.com/laoist/lightmeat/issues/6): how the board tells what woke it has not run on one yet.

Three things to know while checking:

- **Hold each control for a second or two.** While the sensor is taking a reading the board sees nothing else, and the screen reads about once a second. In the dark a reading takes about 4 seconds, so check the controls in room light.
- **No control does anything else on this screen**, so nothing can be set wrongly from it. The reading button takes no reading, and what the main screen holds is as it was afterwards. The settings button is the way out.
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
- **A 45° tube is the second.** It has the same 6 mm bore and is about 7.2 mm long. It is for pinhole cameras, which see far more than either angle, and for dim light: it passes about a stop more light, so with it the meter reads down to about EV 0.1, where the 30° tube stops at about EV 1.2.
- **Calibrate again after swapping tubes.** The meter has no setting for its tube, and its sum is for the 30° one. With the 45° tube fitted it reads about 1.1 stops high until that is done.

The model does not draw the 30° tube yet. `tube.stl` is still the first model's 45° tube, and a case that holds the longer tube is for [issue 27](https://github.com/laoist/lightmeat/issues/27).

## Putting it together

Solder the wiring with every part loose on the bench, wires about 60 mm long so the lid can fold open beside the tray, and [check the wiring](#checking-the-wiring) before anything goes in the case.

1. If the shoe foot is wanted, fit it first, while the tray is empty: hold it under the bottom edge and drive two screws through the bottom wall from inside. The driver has to come in at a slant over the opposite wall, and the screws cannot be reached at all once the case is closed.
2. Press the tube into the hole in the front face from outside, until its flange meets the face.
3. Lay the sensor face down in its pocket inside the tray, the sensor itself over the end of the tube.
4. Lay the board between its rails, USB-C port in the opening in the left wall.
5. Lay the battery flat, its length running up the case, between the low fence and the two right-hand corner posts.
6. On the lid, push the screen onto the four printed pegs with its glass in the pocket, and fix it with a drop of glue on each peg. Put the knob's shaft through its hole and tighten its nut on the outside. Glue the reading button's body into its fence: nothing is behind it, so a press would otherwise push it into the case. The lid has no hole for the settings button yet (see [Not yet checked](#not-yet-checked)). Until it has, the button stays on its wires inside the case, so load the films and calibrate before closing the lid, or make a hole for it. The case has no slot for the power switch yet either: leave it switched on inside the case, or make a slot for it.
7. Upload the firmware a last time if it has changed.
8. Close the lid and drive a screw into each corner. Push the cap onto the knob.

Nothing in this first model clamps the sensor, the board or the battery, and the tube is a sliding fit. If one is loose, hold it with a little hot glue or foam tape.

## Calibration

Each meter needs calibration once, and again whenever its [tube](#the-tube) is changed for another. It is stored on the meter and survives a flat battery.

The meter is calibrated to K = 12.5, the usual constant for a meter that reads reflected light, and the EV it shows is the EV at ISO 100. A reference built to K = 14 reads about a sixth of a stop apart from one built to 12.5 before either is wrong, so it is worth knowing which yours is.

1. On a phone, open a metering app that shows the EV at ISO 100. If it shows only an aperture and a time, set it to ISO 100 and use EV = log2(aperture² ÷ time): f/8 at 1/125 s is EV 13, and each stop more light is one EV more.
2. Find an evenly lit, plain wall, larger than both the meter and the phone can see, and stand so that no shadow of yours falls on it.
3. Press the settings button to open the settings. Turn the knob back three clicks, so that "Calibrate" is highlighted, and click it to open that row: its value is then highlighted.
4. Point the front face of the meter at the wall and press the reading button. "EV" and a figure appear at the top right of the screen.
5. Point the phone at the same part of the wall from the same place and read its EV.
6. Turn the knob until the meter's EV agrees with the phone's. Each click is a tenth of a stop, and the figure follows as you turn; there is no need to take another reading.
7. Take a second reading of a brighter or darker wall to see that the two still agree.
8. Press the settings button twice to leave the settings: once closes the row, and once more goes back to the main screen.

While "Calibrate" is open the meter stays awake for 5 minutes untouched, not its usual 60 seconds, so there is time to read the phone. If it does sleep, nothing is lost: wake it with the knob, open the settings and open "Calibrate" again, and the reading and the adjustment are as they were.

The adjustment runs from −5 to +5 stops. With the 45° tube it should come out about 1.1 stops lower than with the 30° tube. If it has to go to either end, something else is wrong: the tube, the sensor's position over it, or the phone app.

## If the meter will not wake

- **Look at the power switch.** Switched off, no control does anything.
- **Use another control.** A control that was held closed as the meter went to sleep, such as a button pressed in a bag, cannot wake it afterwards, even once it has been let go, until something else has woken it. If the reading button does nothing, press or turn the knob; if the knob does nothing, press the reading button.
- **Switch it off and on again.** That always starts it, with every control working and nothing lost.
- **The settings button never wakes it.** It works only on a meter that is awake.

## Not yet checked

These need the real parts, and are what [issue 6](https://github.com/laoist/lightmeat/issues/6) still asks for.

- **The firmware on a board.** It builds, and it has not run on one.
- **The wiring picture against a real board**, above all which battery pad is which. Seeed's page says the negative pad is "the side closest to the USB port".
- **The settings button on D7.** D7 is the chip's serial receive pin: an input with a pull-up, so a switch to GND there should be harmless. That is from the data sheet, and has not been tried.
- **The power switch on D9.** How the board reads the switch and wakes on it has not run on a board. What is to be tried is under "Power switch untried" in the [spec](spec-v1.md)'s known risks, and what a switched-off meter draws is under "Current when switched off".
- **A slot for the power switch.** The case has none. Where the switch goes is for [issue 19](https://github.com/laoist/lightmeat/issues/19).
- **A hole for the settings button.** The lid has no hole or fence for it. Where it goes, and how it is told from the reading button by touch, is for [issue 19](https://github.com/laoist/lightmeat/issues/19).
- **The case's sizes.** Three do not suit the parts above, going by the sellers' published sizes and the model's own numbers:
  - The sensor's pocket is 18 × 13 mm (`sensor_board`). Retailers give the Adafruit 4162 board as 16.6 × 16.5 mm, which does not go in. Where the sensor sits on that board, and whether the connectors on it let it lie face down, also need looking at.
  - The battery's space is 17.75 mm wide, between the fence and the corner posts, for a cell 17 mm wide. The model's own battery (`battery`) is 20 mm wide, which does not go in.
  - Nothing is behind the reading button, and its hole (`button_plunger_d`) suits only a switch 7 mm tall or more; see the note under Parts.
- **The shoe foot's screws.** They are driven from inside the tray, where a driver barely reaches, so the foot does not come off without opening the case.
- **The tube.** None has been printed, and the metering angle has not been measured. How to measure it with one lamp is in [`research/metering-angle.md`](research/metering-angle.md).
- **A test print**, and whether the parts go together in the order above. The print files join the repo once they fit.
- **A photo of a finished build.**
- **Calibration on a real meter**, and how far the adjustment has to go.

The known risks in the [spec](spec-v1.md), such as the low-light floor and battery life, are measured under [issue 7](https://github.com/laoist/lightmeat/issues/7).

## Sources

- Seeed XIAO ESP32-S3, bootloader mode and battery pads: https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/
- Adafruit 4162 board size, as listed by Mouser: https://www.mouser.com/ProductDetail/485-4162
- The power switch's price is the rough figure in [`research/power-switch.md`](research/power-switch.md), which saw one listing and only as a search snippet.
- Prices: the product pages linked in the parts table, read on 2026-12-16. The screen's price is from marketplace listings, which ranged from $4.50 to about $14 for one.
