# lightmeat v1 spec

What v1 is, how it behaves and what it is built from, as agreed on 2026-12-15. Terms in **bold** are defined in [`GLOSSARY.md`](../GLOSSARY.md).

## Goal

An open-source physical light **meter** for film photographers that handles what shoe-mount meters such as KEKS do not: very small apertures, very long times and **reciprocity correction**. It must serve both **pinhole cameras** and **lens cameras**.

v1 is done when one working unit exists and someone else could build it from this repo alone.

## Out of scope for v1

- Incident and spot metering
- Any phone, WiFi or Bluetooth link
- Per-camera shutter or aperture scales
- A countdown timer for the exposure
- Solargraphy and anything longer than 24 hours
- A custom circuit board
- Kits or assembled units for sale

## Behaviour

### Reading

- **Reflective metering** only, with a 45° **metering angle**.
- Pressing the reading button takes one **reading**, which stays on screen until the next press.
- The screen shows the **EV** of the reading in small type.
- If the scene is darker than the sensor can read reliably, the meter says so instead of showing a number.

### Cameras

- The meter stores four **cameras**. Each is a pinhole camera or a lens camera.
- Each camera carries its loaded **film**, its **rated ISO** and its **compensation**. Switching camera switches all three.
- **Pinhole camera**: one aperture, entered as a whole f-number from 1 to 999. The meter gives an exact time, such as "2 min 14 s".
- **Lens camera**: the user sets either the aperture or the time and the meter gives the other.
  - Shutter speeds are on a full-stop scale from 1/8000 s to 1 s; apertures are in thirds of a stop from f/1 to f/64.
  - The result is the nearest setting on the scale, with the leftover shown beside it in thirds of a stop, such as "1/125 +⅓".
  - Times longer than 1 second are exact, as for a pinhole camera.
  - When the answer is off the end of a scale, the meter gives the end of the scale (1/8000 s, f/1 or f/64) and the leftover says by how many thirds of a stop it is out.

### Film and reciprocity

- A film is a name, a **box speed** and a reciprocity correction.
- The reciprocity correction is a threshold and an exponent `p`. Above the threshold, **corrected time** = threshold × (**metered time** ÷ threshold) ^ `p`; at or below it, nothing changes. With a threshold of 1 second this is the metered time raised to `p`. See [ADR 0001](adr/0001-reciprocity-as-threshold-and-exponent.md).
- The rated ISO starts at box speed and can be changed per camera. Exposures are calculated from the rated ISO.
- Compensation is one value in stops, in thirds, per camera. Positive means more exposure: a 3-stop ND filter is +3.
- Reciprocity correction applies to every camera. When the user sets a time on a lens camera, that time is the real time on the shutter, and the meter works the correction backwards to find the aperture.
- The corrected time is shown large and the metered time small.
- Corrected times over 24 hours show "too long".

Built-in films. Each film's numbers come from its maker's own data sheet; the makers' figures and sources are in [`docs/research/film-reciprocity.md`](research/film-reciprocity.md), and `tools/fit_films.py` reproduces the fitted ones.

- Ilford: HP5+, FP4+, Delta 100, Delta 400, Pan F+
- Kodak: Tri-X, T-Max 100, T-Max 400, Portra 400
- Foma: Fomapan 100, 200, 400
- Fuji: Acros II

How closely each maker's figures are followed:

- Ilford publishes the exponent itself, so those five are exact.
- Kodak's black-and-white films are fitted to Kodak's tables, to within 0.04 stop.
- The Fomapan films are fitted loosely, up to 0.4 stop from Foma's figures, and start correcting before Foma's stated 1/2 s.
- Acros II follows Fuji's single step to within a quarter of a stop.
- Portra 400 is uncorrected at every length, because Kodak publishes nothing past 1 second.

There are four **custom film** slots, named "Custom 1" to "Custom 4", entered on the meter as numbers only. A new named film is added by contributing to the built-in list.

### Power and memory

- The meter sleeps after 30 seconds untouched. Any control wakes it.
- It wakes exactly as it was: same camera, film, settings and last reading.
- There is no power switch.

### Calibration

Each unit needs **calibration** once: a single adjustment in stops, stored on the meter. It is set by pointing the meter and a trusted phone metering app at the same evenly lit wall and adjusting until the EV figures agree.

## Build

| Part | Choice | Why |
|---|---|---|
| Sensor | VEML7700 breakout | Reported to be what KEKS uses; the only sensor seen working in a shoe meter |
| Board | Seeed XIAO ESP32-S3, wireless off | 21 × 18 mm, built-in battery charger, 13 µA measured asleep |
| Screen | 0.96" SSD1306 OLED | Small, cheap, used by comparable open projects |
| Battery | 400 mAh or larger rechargeable cell | Charged through the board's USB-C port |
| Controls | One reading button, one clickable rotary knob | Turn to change a value, click for the next field, hold for settings |
| Case | 3D printed | Holds the tube that sets the metering angle |
| Firmware | C++ on Arduino, built with PlatformIO | Exposure and reciprocity sums are kept free of hardware and tested on a computer |
| Sensor driver | Adafruit VEML7700 library, automatic range | It already steps the sensor's sensitivity up and down the way Vishay's application note describes |

Licence: GPL 3.0 or later for the firmware, the simulator, the tests and the tools; CERN OHL-S 2.0 for the design of the case and the wiring; CC BY-SA 4.0 for the documents and the pictures.

## Known risks

None of these has been measured on real parts.

- **Low-light floor.** The Vishay datasheet (rev 1.8) gives the VEML7700 a typical dark offset of 3 counts at its most sensitive setting, where one count is 0.0042 lux. The meter calls a reading too dark below 0.06 lux, about 15 counts, because under that the offset is more than a third of a stop of the reading. Behind an ideal 45° tube 0.06 lux is about EV 0 at ISO 100. At f/256 and ISO 100, EV 0 is already an 18-hour metered time, so this covers pinhole use; it limits lens cameras at night. The TSL2591 is the fallback if that matters, but its low end is unproven.
- **Slow readings in the dark.** The sensor library tries each sensitivity in turn, so a reading in very low light takes about 4 seconds.
- **Sensor library figure.** The Adafruit library converts counts to lux with an older datasheet figure (0.0036 lux a count, not 0.0042), so its lux reads about 0.2 stop low. Calibration takes this up.
- **Battery life.** The OLED draws roughly 25 mA and the board about 28 mA awake. About 10 hours of screen-on time from 400 mAh is an estimate.
- **Sunlight.** Whether the OLED stays readable in direct sun was not verified. A Sharp memory LCD is the fallback, at the cost of size and price.
- **Metering angle.** None of the open projects reviewed documents how it sets its angle, so the tube is ours to design and test.

- **Long times.** Makers publish reciprocity figures only up to 100 s (Kodak, Foma), 1000 s (Fuji) or about 50 s (Ilford's graph). Past that, corrected times are the formula carried on unverified, and the screen shows them with no mark. Portra 400 gets no correction at all.

## Not yet decided

- The allowed ranges for rated ISO and compensation
- Screen layout and the settings menu
- Pin assignments, wiring and the case design

## Sources

- VEML7700 datasheet: https://www.vishay.com/docs/84286/veml7700.pdf
- VEML7700 application note: https://www.vishay.com/docs/84323/designingveml7700.pdf
- Adafruit VEML7700 library: https://github.com/adafruit/Adafruit_VEML7700
- ESP32 board sleep measurements: https://www.qoitech.com/blog/esp32-s3-c3-c6-sleep-power-consumption/
- XIAO ESP32-S3: https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/
- KEKS KM02 review: https://www.35mmc.com/12/09/2022/keks-km02-shoe-mount-light-meter-review/
- Comparable open project (VEML7700, ESP32-C3): https://github.com/mhhy2507/compact-hotshoe-lightmeter
