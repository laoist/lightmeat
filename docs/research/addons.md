# Add-ons research: what the board's spare pins are worth

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

Gathered on 2026-12-16 for [issue 20](https://github.com/laoist/lightmeat/issues/20), to answer one question: is there anything worth adding to the meter on the pins it does not use. It is research only. Nothing here is built, and nothing here has been tried on real parts.

The bar, from the issue: an add-on has to answer a need this meter's users have, it must not be something the screen and the knob could do as well, its cost has to be small beside what it gives, and it must not get in the way of taking a reading. Most ideas should be turned down.

How the claims were checked. Every claim about a pin comes from a document opened on the day: Seeed's own pages and pinout pictures for the board [1][2][3][4], Espressif's data sheet for the chip (v2.2, read as extracted text, cited by section, table and page) [5], and Espressif's programming guide [6][7][8]. Parts are from the maker's data sheet or a distributor's page. Evidence of a need is marked as one of three kinds: **meter** (another meter or metering tool has the feature, by its maker's page or manual), **review** (a third party describing such a tool), or **users** (photographers talking, not a maker). Several pages were read through a summarising fetch or only as search snippets; the sources list says which. Sums marked "my sum" are mine.

## Headline

**One add-on clears the bar now: a battery warning.** Two resistors and a capacitor on one pin, about 2 µA, and it closes a risk the spec already lists. It can go on D2, which turns out to be more usable than the spec assumes, so it need not take either of the two spare pins that #15 may want.

**One is worth having later, and only if a countdown is taken into scope: a small sounder** that marks the end of a timed exposure. It is $1.50, and it fits the one pin nothing else can use well (D7). Without a countdown it has no job.

**Since this was written, D7 has gone to the settings button** ([issue 24](https://github.com/laoist/lightmeat/issues/24)). A sounder, if it is ever built, needs another pin, and everything below that gives it D7 is out of date.

**And D9 has gone to the power switch** ([issue 25](https://github.com/laoist/lightmeat/issues/25)), so the meter now has one. D10 is kept for a possible battery warning. Everything below that calls D9 or D10 spare, or says there is no power switch, is out of date.

**And the battery warning is built, on D10 and not on the D2 preferred below** ([issue 28](https://github.com/laoist/lightmeat/issues/28)). The meter says that the battery is low and never a level, with a mark on its main screen that takes turns with the rated ISO, and what it reads and how well is in [`../spec-v1.md`](../spec-v1.md), under "Screen and controls", "Wiring", "Power and memory" and "Known risks". One thing below is not how the board is: while it charges, the pin does not read the charger in place of the cell. The BAT+ pad is the cell with the charger on it, so a low cell on charge reads low until the charge has raised it.

**Everything else is turned down**: vibration, opening a shutter, a second sensor, a level, a lamp, a remote reading button, a battery gauge chip, flash metering.

## 1. What each free pin can do

The board's names and the chip's: D2 is GPIO3, D6 is GPIO43, D7 is GPIO44, D9 is GPIO8, D10 is GPIO9 (Seeed's pin map table under "Hardware Overview" [1]; the same numbers are in the Arduino core's `pins_arduino.h` for this board [9]).

| Pin | Read a voltage | Drive a small load | Wake the meter from sleep | Catch |
|---|---|---|---|---|
| D9 (GPIO8) | Yes, ADC1_CH7 | Yes | Yes, RTC_GPIO8 | Driven low for about 60 µs at power-up |
| D10 (GPIO9) | Yes, ADC1_CH8 | Yes | Yes, RTC_GPIO9 | Driven low for about 60 µs at power-up |
| D2 (GPIO3) | Yes, ADC1_CH2 | Yes | Yes, RTC_GPIO3 | Strapping pin, but ignored unless an eFuse has been burned; no pull resistor of its own at reset; low for about 60 µs at power-up |
| D7 (GPIO44) | No | Yes | No | The chip's serial receive pin: an input with a weak pull-up at reset. Otherwise quiet |
| D6 (GPIO43) | No | Yes | No | The chip's serial transmit pin: the chip's ROM prints its start-up messages on it at every reset |

The passages behind each column:

- **Reading a voltage.** The data sheet's Table 2-8 "Analog Functions" (p. 24) gives GPIO3 as ADC1_CH2, GPIO8 as ADC1_CH7 and GPIO9 as ADC1_CH8, and has no row for GPIO43 or GPIO44 [5]. Seeed says the same: "among the 11 built-in GPIO pins, except for D6 and D7 pins used for serial communication, the remaining 9 pins support Analog function" ("Analog" section [4]). How well: Table 5-6 "ADC Calibration Results" (p. 66) gives, after calibration, within 10 mV over 0 to 1600 mV and within 50 mV over 0 to 2900 mV, measured "with an external 100 nF capacitor connected to the ADC" [5].
- **Driving a load.** Table 2-1, note 5 (p. 18): "The default drive strengths for each pin are as follows: GPIO17 and GPIO18: 10 mA; GPIO19 and GPIO20: 40 mA; All other pins: 20 mA". Table 5-4 "DC Characteristics" (p. 65) gives, at the strongest setting, a typical 40 mA sourced and 28 mA sunk, and 45 kΩ for the built-in pull-up and pull-down resistors [5]. The board's 3V3 pin can supply more: "You can draw 700mA" ("Power Pins" [1]). So a pin can run an LED or a piezo sounder directly; the small vibration motor in section 2, at 60 mA, is past it.
- **Waking the meter.** The firmware wakes on what Espressif calls ext1. The guide speaks of "EXT0 and EXT1 wakeup sources, which can only be used with RTC IOs", and the other way to wake from deep sleep on a pin has the same limit: "Only GPIOs powered by the VDD3P3_RTC power domain can be used as Deep-sleep GPIO wakeup sources" ("GPIO Wakeup from Light-sleep" and "GPIO Wakeup from Deep-sleep" [6]). Table 2-6 "RTC Functions" (p. 23) lists RTC_GPIO0 to RTC_GPIO21 only, and Table 2-1 (pp. 16 to 17) puts GPIO3, GPIO8 and GPIO9 on VDD3P3_RTC and U0TXD and U0RXD (GPIO43 and GPIO44) on VDD3P3_CPU [5]. Seeed's front pinout picture marks "RTC" against D0 to D5 and D8 to D10 and not against D6 or D7 [2]. The spec's "D6 and D7 cannot wake the board" is right.
- **D2 at power-up.** Section 3.4 "JTAG Signal Source Control" (p. 34): "The strapping pin GPIO3 can be used to control the source of JTAG signals during the early boot process. This pin does not have any internal pull resistors and the strapping value must be controlled by the external circuit that cannot be in a high impedance state." Table 3-5 (p. 35) shows GPIO3 as "Ignored" in every row but the two where EFUSE_STRAP_JTAG_SEL is 1 [5]. The programming guide says how that comes about: "By default, ESP32-S3 JTAG interface is connected to the built-in USB_SERIAL_JTAG peripheral" and "Burning STRAP_JTAG_SEL eFuse will enable selection of JTAG interface by a strapping pin, GPIO3" [8]. So on a board whose eFuses are as the chip ships, the level on D2 at power-up changes nothing, and even with the eFuse burned it chooses only where a debugger connects, not whether the firmware starts or can be uploaded. **Not verified: that Seeed ships the board with that eFuse unburned.** `espefuse.py summary` on a real board shows it.
- **D6 and D7 at reset.** Table 2-4 "IO MUX Functions" (p. 22) gives pins 49 and 50 the default functions U0TXD (an output) and U0RXD (an input), and Table 2-1 (p. 17) gives both "WPU, IE" (weak pull-up, input enabled) at and after reset. Section 3.3 "ROM Messages Printing Control" (p. 34): "During the boot process, the messages by the ROM code can be printed to: (Default) UART0 and USB Serial/JTAG controller" [5]. Waking from deep sleep restarts the chip through the same boot, so D6 should carry a burst of serial data at every wake. That last step is my reading of the two documents, not something observed. The firmware's own serial port is on USB (the board definition sets `ARDUINO_USB_CDC_ON_BOOT=1` [9]), so the firmware itself does not use D6 or D7.
- **The power-up pulse.** Table 2-2 "Power-Up Glitches on Pins" (p. 18) lists GPIO1 to GPIO14, so D2, D9 and D10 among them, with a "Low-level glitch" of 60 µs, defined as "the pin is at a low level output status during the time period" [5]. It matters only to something that acts on a single short low pulse.
- **Touch.** D2, D9 and D10 are also touch pins (TOUCH3, TOUCH8, TOUCH9 in Table 2-8 [5]; "9 touch detection pins" on Seeed's page [4]), and a touch can wake the chip ("Touchpad" [6]). The data sheet's figure for sleeping while watching a touch pin is 18 µA, against 7 to 8 µA without (Table 5-10, p. 68 [5]).

Three more things on the board, none of them a header pin:

- **Four more pads under the board.** Seeed's back pinout picture shows pads marked MTDO, MTDI, MTCK and MTMS beside the battery pads [3]; its pin map gives them as GPIO40, GPIO41, GPIO39 and GPIO42 [1]. They are on VDD3P3_CPU, so they cannot wake the meter, and have no analog function [5]; Seeed says of two of them that they "do not support ADC functionality" [1]. The data sheet lists them as pins to "be used with caution" because they are the JTAG interface (section 2.3.5, p. 26). They could drive a load. Using them as plain pins on this board is untested, and they are small pads, not holes.
- **The battery's voltage is on no pin.** "we do not have a GPIO configured for the battery pin. this means that we cannot get the battery voltage at the software level by reading the analog value of one of the GPIOs" ("Battery Usage" [1]). The spec's known risk is right, and so is its remedy: the BAT+ pad under the board is the place to tap [3].
- **The board has a charge light already.** "The red light flashes when the battery is connected and the Type-C cable is connected for charging. When connecting Type-C to charge the battery fully, the red light turns off." ("Battery Usage" [1]). It is inside the case, where nobody sees it.

## 2. Every idea considered

Prices are as listed on 2026-12-16. "Asleep" is added to Seeed's 14 µA for the board [1]. Awake, the spec's estimate is about 53 mA with the screen on.

| Idea | The need | Evidence | Parts and price | Pins | Current, awake / asleep | Case | Verdict |
|---|---|---|---|---|---|---|---|
| Battery warning | To know before going out, not in the field, that the cell is nearly flat. There is no power switch and no sign of charge | **Meter**: Sekonic L-308X has a three-level indicator [11]; Reveni Labs Lumo shows the battery's voltage [12]; Reveni Labs Spot Meter has a "battery level readout" [13]; Reflx Lab's meter has a battery icon [15]. **Review**: KEKS KM02 shows one [14] | Two 1 MΩ resistors and a 100 nF capacitor; cents (not priced from a listing) | One that reads a voltage: D2, or D9 or D10 | About 2 µA both (my sum) | None; the parts sit on the wires under the board | **Keep** |
| Sounder for the end of a timed exposure | Timing minutes by hand with eyes on the scene or the cable release, not on a screen | **Review**: the AE Pinshot, a pinhole meter, gave "an audible tone if you're going to manually operate the shutter" [17]. **Meter (apps)**: Pinhole Assist has a "built-in exposition timer" [16]; others exist [19]. **Users**: time with a watch, a phone or by counting [19]. No handheld meter read here has a timer or a sound [11][12][13][15] | Passive piezo, TDK PS1240P02BT, 12.2 mm across, 6.5 mm tall, $1.50 [20] | One that can drive: D7 | Not stated by the maker, "extremely low" [20]; nothing when silent. The cost is staying awake to count | A place for the disc and a hole for the sound | **Later**, with a countdown |
| Vibration for the same | As above, silently | None found on a meter | Disc motor, 10 mm across, 2.7 mm thick, $1.95; 60 mA at 3 V [21], so also a transistor and a resistor | One that can drive | 60 mA while running / none | Has to be fixed to the case wall | **No** |
| Opening and closing a shutter | Exposures that end by themselves | **Review**: the AE Pinshot drove a lever with a servo, and was also sold as a whole camera [17]; a 2006 prototype drove an electric shutter [18]. Both are builders. No photographer asking was found | A socket and an isolating switch for cameras with an electric release; a servo or solenoid and a bracket for each camera for the rest. Not priced | One or two that can drive | Not looked up | A socket, or a motor and its mount | **No** |
| Second sensor for incident light | Light falling on the subject, not coming from it | **Meter**: Sekonic L-308X [11]; Reveni Labs Lumo has a dome and a separate 45° sensor [12] | A second VEML7700, $4.95, a diffusing dome and a second opening | Two: the VEML7700 "has a fix slave address" [24], so two cannot share D4 and D5 | 45 µA while reading, 0.5 µA shut down [24] | A second opening on another face | **No** |
| Narrower metering angle | Reading one part of the scene | **Meter**: Reveni Labs sells a separate spot meter [13] | None: a longer tube | None | None | Another printed tube | **No** (not hardware) |
| Level | A straight horizon on a camera with no viewfinder | **Meter (app)**: Pinhole Assist, "bubble level for optimal shot" [16]. Pinhole cameras are sold with a bubble level built in [26] | LIS3DH accelerometer breakout, $4.95 [23] | None; it shares D4 and D5 | "As low as 2uA" for the chip [23] | Room for a board, fixed square to the case | **No** |
| Lamp | Seeing a film holder or a tripod head in the dark | None found: the L-308X lights only its own screen; the Lumo manual has no lamp [11][12] | An LED and a resistor; cents | One that can drive | 5 to 20 mA while lit (my estimate) / none | A hole or a clear window | **No** |
| Remote reading button | None identified | None found; no meter read here has a socket for one | A socket and a switch | One; to wake the meter, one of D2, D9, D10 | None | A socket | **No** |
| Battery gauge chip, in place of the resistors | As the battery warning, as a percentage | Not looked for | MAX17048 breakout, $5.95, 25.7 × 20.3 × 7.2 mm [22] | None; it shares D4 and D5 | 23 µA active, 3 µA in its own sleep [22] | A board larger than the XIAO | **No** |
| Flash metering | Exposure by flash | **Meter**: L-308X and Lumo both have it [11][12] | A different, faster sensor | Not worked out | Not worked out | Not worked out | **No** |
| Reading through the exposure | Light that changes while the shutter is open | **Review**: the AE Pinshot "continually moniters the light and adjusts the time" [17]; the 2006 prototype "integrates or sums incident light over the exposure time" [18] | None | None | The meter stays awake | None | **No** (not hardware) |

Why each "no":

- **Vibration.** Its current is past what a pin supplies, so it needs three parts where the sounder needs one, and a meter sitting in the camera's flash shoe would shake the camera in the last seconds of the exposure it is timing.
- **Opening and closing a shutter.** There is no one shutter to open: an electric release suits only cameras with a socket for one, a mechanical cable release needs a motor to press it and hold it for the whole exposure, and a pinhole camera's shutter is different on every camera, which is why the one product found shipped its own camera [17]. Cameras with an electric release already have timer remotes that hold the shutter open for a set time [25]. It would turn a meter into a camera controller, tied to the camera by a cable or a bracket.
- **Second sensor for incident light.** It takes both spare pins or a different sensor, a second opening and a second calibration, to do what a dome pressed in where the tube goes would do with no new electronics. That cheaper way is a case and firmware change, already out of scope for v1, and has nothing to do with the spare pins.
- **Narrower metering angle.** The spec already allows it: "A different metering angle can be tried by printing another plug." No pin is involved. A true spot reading needs a lens and a way to aim, which is a different instrument.
- **Level.** A bubble does it with no parts and no power, and pinhole cameras are sold with one built in [26]. The meter is square to the camera only while it sits in the shoe, and showing a level needs a screen of its own, between the user and a reading.
- **Lamp.** No evidence of the need on a meter was found, the user has a phone or a head torch, and the screen is already a light source that firmware could turn fully on.
- **Remote reading button.** No need could be stated. Pressing the reading button shakes nothing that matters, because the shutter is not open during a reading.
- **Battery gauge chip.** It costs twelve times what the resistors do, draws more asleep, and its board is larger than the XIAO in a case with no room. What it adds is a percentage, where a warning is what is wanted. It would be the fallback only if no analog pin could be spared.
- **Flash metering.** The VEML7700's shortest integration time is 25 ms [24], far longer than a flash. It would mean another sensor and is a different meter.
- **Reading through the exposure.** It needs no hardware at all: it is firmware on top of a countdown. It belongs with the countdown, if that is ever taken up.

## 3. The two worth having

### Battery warning (keep)

**What it answers.** The spec's known risk "No battery warning". The meter has no power switch, sleeps by itself and shows nothing about its cell, so the first sign of a flat battery is a screen that stays dark, away from a charger. Every other meter read for this file shows its battery's state [11][12][13][14][15]. Seeed's page says software alone cannot [1], so this cannot be done without hardware.

**What building it would involve.**

- Three parts. A resistor from the BAT+ pad under the board to the pin, an equal resistor from the pin to GND, and a 100 nF capacitor across the second. The pin then sits at half the battery's voltage: 2.1 V for a full cell at 4.2 V, inside the 0 to 2900 mV range the data sheet gives [5].
- Seeed describes exactly this for the sister board, crediting a user: "The battery voltage was divided by 1/2 with 200k and connected to the A0 port", read with `analogReadMilliVolts()` and averaged 16 times, agreeing with a multimeter "with an error of about 5 mV" ("Check the battery voltage" [10]). That is a user's report on the ESP32-C3, relayed by Seeed, not a figure for this board.
- Larger resistors than Seeed's. Two of 200 kΩ draw 10.5 µA all the time, which is three quarters of the 14 µA the whole board draws asleep. Two of 1 MΩ draw 2.1 µA (my sums). The capacitor is what lets the pin be read through so large a resistance; the data sheet's own accuracy figures assume it [5].
- The pin: **D2**. It reads a voltage, and nothing else wants it. The resistors hold it at a steady level, which is what the data sheet asks of whatever is on GPIO3, and on a board with its eFuses as shipped the level is ignored anyway (section 1). If a real board says otherwise, D10 does the same job.
- Firmware: one more call across the `Parts` seam for the battery's voltage, the thresholds and the mark in `lib/` with tests, and a way to set the voltage in the simulator. Where the mark goes on the main screen is #15's to say.
- Soldering: one more joint on the BAT+ pad, where the battery's own wire already goes, and two on D2 and GND. Seeed warns about shorting the battery when doing this [10].

**What it would change in the spec.** The known risk goes. "Wiring" gains a row for D2 and loses "D2 is left free because the chip reads it at power-up". "No resistors or other parts are needed" in [`build.md`](../build.md) stops being true, and its parts table gains three parts. "Screen and controls" gains the mark.

**What is not yet known.**

- The voltage at which to warn, and the voltage at which the board stops working. Neither Seeed's page nor the data sheet gives the second for the board as a whole.
- How close the reading is on this chip. The data sheet's 50 mV at the pin is 100 mV at the battery.
- Whether a pin held at half the supply raises the current asleep. That worry is mine. Espressif's nearest word is about pins with pull resistors of their own: "If an external circuit drives this pin in Deep-sleep mode, current consumption may increase", with `rtc_gpio_isolate()` as the remedy ("Configuring IOs (Deep-sleep Only)" [6]).
- What the mark should say while charging, when the pin reads the charger and not the cell.
- Whether a hole in the case over the board's own charge light is wanted as well. It costs no pin and no part, and tells charging from charged, which the resistors cannot.

### Sounder for the end of a timed exposure (later)

**What it answers.** This meter's results run to minutes and hours, the user times them by hand, and during the exposure the user's eyes belong on the scene or the camera. A countdown on the screen is firmware and needs no add-on; the sounder is what a screen cannot do, which is tell someone who is not looking. The one pinhole meter found that timed exposures had it [17], and the apps pinhole photographers use have timers [16][19]. Against that: no handheld meter read here has a timer at all, and photographers manage with a watch, a phone or counting [19].

**Why later and not now.** A countdown is out of scope for v1. With no countdown the sounder has nothing to announce. If a countdown is taken up, the sounder should be decided with it.

**What building it would involve.**

- One part with two legs: one to the pin, one to GND. "connect one pin to ground (either one) and the other pin to a square wave out from a timer or microcontroller" [20]. TDK gives 70 dB(A) at 10 cm at 4 kHz from a 3 V square wave [20], which a pin supplies.
- The pin: **D7**. It can drive a load, it can do nothing #15 wants of a pin (it cannot wake the meter or read a voltage), and at reset it is an input with a pull-up, under which a piezo is silent. Not D6, which should chatter at every wake (section 1).
- Firmware: the countdown itself, which is most of the work and not part of this add-on; then one call across the `Parts` seam to sound, and a setting to turn the sound off.
- The case: somewhere for a 12.2 × 6.5 mm disc and a hole to let the sound out. TDK's thinner one is 3.5 mm tall and 10 dB quieter [20].

**What it would change in the spec.** "A countdown timer for the exposure" leaves "Out of scope". "Wiring" gains D7. "Power and memory" has to say what the meter does for the length of an exposure: stay awake, or sleep and wake by its timer at the end.

**What is not yet known.**

- Whether it is loud enough. 70 dB(A) at 10 cm is about 50 dB(A) at a metre in the open (my sum), from a bare part; inside a closed case, outdoors, in wind, it may not be heard.
- The cost of counting. Awake with the screen on is about 53 mA by the spec's estimate, so an hour's exposure is about an eighth of a 400 mAh cell (my sum). Asleep with a timer wake is 14 µA, but then nothing is on the screen, and how well the chip keeps time asleep was not looked up.
- The piezo's current. The maker gives none.
- Where it fits in a case that is already tight.

## 4. The pin budget

What is free, by what it can do:

- **Can wake the meter and read a voltage:** D2, D9, D10.
- **Can only drive, or be read while awake:** D7, and D6 with its start-up chatter.
- **Under the board, untested:** four more pads that can only drive or be read while awake.

With both add-ons above:

| Pin | Use |
|---|---|
| D2 | Battery warning |
| D9 | Free for #15 |
| D10 | Free for #15 |
| D7 | Sounder, if a countdown is taken up; free until then |
| D6 | Free; fit only for something that does not mind a burst of data at start-up |

So #15 keeps both spare pins whole. Where it gets tight:

- **If D2 proves unusable on a real board**, the battery warning takes D10, and #15 has one pin that can wake the meter (D9) and D6 and D7 that cannot.
- **If #15 wants three pins that can wake the meter**, such as a second knob with a push, it needs D2 as well. The battery warning then has no pin that reads a voltage, and the choice is between the warning, the gauge chip (no pin, but no room), and putting the new knob's push on D7, where it works but cannot wake the meter.
- **A control that need not wake the meter** can go on D7 without taking anything from the add-ons, as long as the sounder is not there.

## 5. Questions only the owner can answer

1. Is a battery warning worth giving up "no resistors or other parts are needed"? It adds three small parts and one joint on a battery pad to every build.
2. Should the warning be a mark that appears only when the battery is low, or a level that is always shown? The first asks less of the screen.
3. Is a countdown coming back into scope? The sounder is decided by that and by nothing else.
4. If it is: is a meter that makes a sound acceptable at all, given where film is often shot, and must it be possible to turn off?
5. If #15 asks for three pins that can wake the meter, which gives way: the third control, or the battery warning?

## Notes for the other research

For #15 (controls and screen):

- **The pin budget is in section 4.** Neither add-on takes D9 or D10.
- **D2 can wake the meter** (RTC_GPIO3 [5]) and is not the hazard the spec takes it for (section 1). If the battery warning is refused, D2 is a third pin for a control. It has no pull resistor at reset, but the firmware turns on a pull-up as it does for the other controls.
- **D7 can take a control that only matters while the meter is awake.** D6 can too, but a switch closed to GND on D6 during start-up shorts a pin that is being driven; a 1 kΩ resistor in series would make that harmless (my reasoning).
- **A touch pad needs no part.** D2, D9 and D10 can sense a touch and wake on one, at about 18 µA asleep against 7 to 8 µA [5]. Nothing here says a touch control is a good control.
- **The battery warning needs a small, fixed place on the main screen**, under the rule that every piece has one size and one place. A countdown, if it comes, needs a screen of its own and a setting for the sound.

For #16 (what a stored camera should know about its limits):

- **A camera's longest timed shutter speed is what would decide when a countdown is offered**: past it, the user is timing by hand. If #16 stores that limit, the countdown and the sounder have what they need from it.
- **A camera need not store how its shutter is released.** Opening the shutter from the meter was turned down.
- Nothing else here needs anything from a stored camera.

Found along the way, for the spec's known risk "Current while asleep": the firmware keeps the chip's RTC peripherals powered through sleep so the controls' pull-ups stay on. Espressif's guide says ext1 wake does not need that: "If we turn off the RTC_PERIPH domain, we will use the HOLD feature to maintain the pull-up and pull-down on the pins during sleep" [6]. The data sheet's difference between the two is 8 µA against 7 µA for the chip alone (Table 5-10 [5]), so it is small either way.

## Not checked

- Anything on real parts: the pins, the eFuse, the currents, the sounder's loudness.
- KEKS's own page or manual. Its battery indicator is from a review [14], as in [`hardware.md`](hardware.md).
- The AE Pinshot from its maker. The maker's site, pin-shot.com, no longer resolves; what is here is one user's blog post from 2023 [17].
- The forum threads themselves. The forum refused the fetch, so "users" evidence is from search snippets [19].
- The MAX17048 data sheet on its maker's site, which did not answer; the figures are from the copy Adafruit hosts [22].
- Prices for the resistors and the capacitor, a servo, a socket or an LED.
- Whether photographers ask for any of the ideas turned down. Two searches for a meter with a timer and for how people time long exposures were made; none was made for a lamp, a level on a meter or a remote reading button beyond the manuals read.

## Sources

Read as text extracted from the page or PDF unless marked: (s) through a summarising fetch, (n) search snippet only.

1. https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/
2. https://files.seeedstudio.com/wiki/SeeedStudio-XIAO-ESP32S3/img/XIAO_ESP32-S3_front_pinout.png (looked at as a picture)
3. https://files.seeedstudio.com/wiki/SeeedStudio-XIAO-ESP32S3/img/XIAO_ESP32-S3_back_pinout.png (looked at as a picture)
4. https://wiki.seeedstudio.com/xiao_esp32s3_pin_multiplexing/
5. ESP32-S3 Series Datasheet v2.2: https://www.espressif.com/sites/default/files/documentation/esp32-s3_datasheet_en.pdf
6. https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/sleep_modes.html
7. https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/gpio.html
8. https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-guides/jtag-debugging/configure-other-jtag.html
9. `variants/XIAO_ESP32S3/pins_arduino.h` in the Arduino core, and `boards/seeed_xiao_esp32s3.json` in the espressif32 platform, both as PlatformIO installs them for this repo's `xiao` build
10. https://wiki.seeedstudio.com/XIAO_ESP32C3_Getting_Started/
11. Sekonic L-308X operating manual, section 3-5 "Checking the Battery Capacity", in a retailer's copy: https://www.adorama.com/col/productManuals/SKSK401305.pdf
12. https://www.reveni-labs.com/lumo-user-manual (s)
13. https://reveni-labs.squarespace.com/spot-meter-user-manual (s)
14. https://casualphotophile.com/2022/12/06/keks-km02-oled-light-meter-review/ (s)
15. Reflx Lab light meter manual, in a third-party copy: https://manuals.plus/reflx-lab/light-meter-manual (s)
16. https://apps.apple.com/us/app/pinhole-assist/id466757473 (s)
17. https://pinholica.blogspot.com/2023/02/trying-out-rudolph-cranes-ae-pinshot.html (s)
18. https://makezine.com/article/craft/integrated-pinhole-light (s)
19. https://www.photrio.com/forum/threads/mechanical-timer-for-bulb-exposure.118244 and https://www.photrio.com/forum/threads/light-meter-for-pinholes.154475 (n); the listings of other timer apps, https://apps.apple.com/us/app/id898649178 and https://apps.apple.com/us/app/-/id6723898785 (n)
20. https://www.adafruit.com/product/160 (s) and TDK's PS series data sheet, February 2022: https://cdn-shop.adafruit.com/product-files/160/160_ds.pdf
21. https://www.adafruit.com/product/1201 (s)
22. https://www.adafruit.com/product/5580 (s) and the MAX17048/MAX17049 data sheet, 19-6171 rev 7, as hosted by Adafruit: https://cdn-learn.adafruit.com/assets/assets/000/114/607/original/MAX17048-MAX17049.pdf
23. https://www.adafruit.com/product/2809 (s)
24. VEML7700 data sheet, rev 1.8: https://www.vishay.com/docs/84286/veml7700.pdf
25. https://www.bhphotovideo.com/c/product/1360307-REG/phottix_ph18300_taimi_digital_timer_remote.html and https://www.bhphotovideo.com/c/product/1425606-REG/vello_tsr_40_threaded_shutter_release_cable.html (n)
26. https://bluemooncamera.com/shop/product/RSS69F/reality-so-subtle-6x9-filter-pinhole-camera and https://www.freestylephoto.com/14709-Zero-Image-2000-6x6-Wood-Pinhole-Camera-with-Bubble-Level-Back-to (n)
