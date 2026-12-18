# <img src="docs/mark.svg" width="34" height="34" alt=""> lightmeat

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

[![Tests](https://github.com/laoist/lightmeat/actions/workflows/test.yml/badge.svg)](https://github.com/laoist/lightmeat/actions/workflows/test.yml)
[![Simulator](https://github.com/laoist/lightmeat/actions/workflows/simulator.yml/badge.svg)](https://laoist.github.io/lightmeat/)
[![Licence: GPL 3.0, CERN OHL-S 2.0, CC BY-SA 4.0](https://img.shields.io/badge/licence-GPL%203.0%20%C2%B7%20CERN%20OHL--S%202.0%20%C2%B7%20CC%20BY--SA%204.0-c2335c.svg)](#licence)

An open-source physical light meter for film photographers that knows the
film and the camera. Thirty-eight films are built in, most with their maker's
own reciprocity correction, so a long exposure comes out as the time to give
and not the time metered. It holds four cameras, each with its own film and
its own limits. And it reaches as far as a pinhole camera needs: apertures to
f/1024 and times to 24 hours.

Small shoe-mount meters reach that far already. None of those this project
read knows a film or corrects for reciprocity: that is left to phone apps
([`docs/research/controls-and-screen.md`](docs/research/controls-and-screen.md)).

**[Try the simulator](https://laoist.github.io/lightmeat/)**: the meter's own
code running in your browser, with a knob to turn, buttons to press and a
power switch.

<a href="https://laoist.github.io/lightmeat/"><img src="docs/simulator.png" width="500" alt="The meter as the simulator draws it. Its screen shows camera 1 loaded with Acros II at ISO 100 and set to f/16, and a result of 2m 6s with an R beside it, which marks a time lengthened by reciprocity correction. Above the screen is the power switch, switched on. Below it are the knob, the settings button and the reading button."></a>

What everything on the screen means, and what each control does, is in
[Using a lightmeat](docs/using.md), with each piece of the screen labelled.

## Status

Early. The exposure sums, the built-in film list, the settings, the drawing of
the screen, what each control does and when the meter stores, sleeps and wakes
are written and tested on a computer, and the firmware builds for the board.
Nothing has run on the real parts yet, so the [build guide](docs/build.md) is
written from the design and has not been followed. The case is waiting on the
controls and the other parts being settled; see [The case](#the-case).

## What it will do

- Take a reflective reading over a 30° angle. A second tube, of 45°, is
  documented for pinhole cameras and dim light.
- Store four cameras, each with its loaded film, rated ISO and compensation.
  A camera can be locked, so that a pinhole's one aperture is not changed by
  accident.
- Work the same way for every camera, with apertures from f/1 to f/1024: set
  the aperture or the time and it gives the other. From f/32 up a camera
  can have an exact aperture, such as a pinhole's f/300.
- Give short times as the nearest shutter speed, with the leftover in thirds
  of a stop, and times over a second exactly. Each camera has its fastest
  shutter speed, and a result stops there.
- Lengthen long times for the loaded film's reciprocity failure, by the
  maker's own figures as published, and mark a time that they do not reach:
  one past the end of them, or a long one on a film whose maker publishes
  none. Thirty-eight films are built in and four more can be entered on the
  meter.

The full behaviour is in [`docs/spec-v1.md`](docs/spec-v1.md) and the terms it
uses are in [`GLOSSARY.md`](GLOSSARY.md).

## Parts

| Part | Choice |
|---|---|
| Sensor | VEML7700 breakout |
| Board | Seeed XIAO ESP32-S3 |
| Screen | 0.96" SSD1306 OLED |
| Battery | 400 mAh or larger rechargeable cell |
| Battery reading | Two 1 MΩ resistors and a 100 nF capacitor, so that the meter can tell when its battery is low |
| Controls | One reading button, one knob that turns and clicks, one settings button, one power switch |
| Case | 3D printed. Its design is waiting on the parts above being settled |

No custom circuit board is needed. What exactly to buy, rough prices and where
are in the [build guide](docs/build.md), with the wiring, the assembly and the
calibration step by step.

## Building for the board

`pio run` builds the firmware for the Seeed XIAO ESP32-S3, and
`pio run -t upload` flashes it over USB; what to do when the board is not found
is in the [build guide](docs/build.md). The firmware has not yet run on real
parts.

The firmware has numbered releases. Each is on the
[releases page](https://github.com/laoist/lightmeat/releases) with the
`firmware.bin` built from it, its licence, the
[notices](THIRD-PARTY-NOTICES.md) of what it is built from, the source of the
Arduino core that is in it and the script PlatformIO built that core with, and
[`CHANGELOG.md`](CHANGELOG.md) says what changed in each. `firmware.bin` is
the program alone, as `pio run` builds it, so a board is still flashed from
the repo, as above. A meter built at a release shows its version, such as
"v0.3.0", in the last row of its settings.

![Wiring, in four pictures: the screen and the light sensor each on GND, 3V3, D5 and D4; the reading button on D0; the knob on D1, D3 and D8; the settings button on D7; the power switch on D9, 3V3 and GND; the battery on the pads under the board; and, to read the battery, a 1 MΩ resistor from the BAT+ pad to D10, with a second 1 MΩ resistor and a 100 nF capacitor from D10 to GND](docs/wiring.svg)

The same wiring is a table in [`docs/spec-v1.md`](docs/spec-v1.md), under
"Wiring". The picture is drawn by `tools/draw_wiring.py`.

## The case

Not designed yet. The case follows its parts, and those are still changing: the
settings button and the power switch have just been added, and the sizes of
the bought parts have not been measured in the hand. What it is to be is in
[the case investigation](docs/research/case-design.md) and
[issue #27](https://github.com/laoist/lightmeat/issues/27): smaller, printed
without supports, and modelled so that it follows its parts.

[`case/`](case) holds an earlier first model and the investigation's trial
model. Neither is ready to print: the first model has no hole for the settings
button and no slot for the power switch.

## Where things are

| Folder | What is in it |
|---|---|
| [`lib/`](lib) | Everything the meter does, free of hardware and tested on a computer |
| [`src/`](src) | The firmware for the board, which connects the real parts to `lib/` |
| [`web/`](web) | The simulator: the same code compiled for the browser |
| [`test/`](test) | The tests, which run on a computer |
| [`case/`](case) | An earlier model of the case and a trial of the next one, in OpenSCAD. Not ready to print |
| [`docs/`](docs) | The spec, the build guide, the guide to using the meter, the research behind the choices and the decisions made |
| [`tools/`](tools) | The check the workflows run, and the scripts that draw things and check them |

How the project looks and sounds, and how its pictures are made, is in
[`docs/brand.md`](docs/brand.md). The pictures of the screen in
[Using a lightmeat](docs/using.md) are drawn from the meter's own code by
`python3 tools/draw_screens.py`, once `tools/check.sh` has run.

The decisions that shaped it are short reads in [`docs/adr/`](docs/adr): why
a film holds [its maker's figures as points](docs/adr/0007-a-film-holds-its-makers-figures-as-points.md),
why [every camera works the same way](docs/adr/0002-every-camera-works-the-same-way.md),
why [the board, the tests and the simulator run the same code](docs/adr/0003-one-codebase-for-board-tests-and-simulator.md),
how [that code drives the real parts](docs/adr/0004-the-meter-drives-its-parts-through-one-seam.md),
why [a stored film is its name](docs/adr/0005-a-stored-film-is-its-name.md),
why [the power switch does not cut the battery off](docs/adr/0006-the-power-switch-is-read-by-the-firmware.md),
why [the meter takes its reading by its own rule](docs/adr/0008-the-meter-takes-its-reading-by-its-own-rule.md), with no sensor library,
why [its calibration is stored apart from its settings](docs/adr/0009-calibration-is-stored-apart-and-the-settings-stay-one-block.md),
why [a reading it cannot stand behind is no number](docs/adr/0010-a-reading-ends-in-one-of-five-ways.md),
why [it wakes with no result on its screen](docs/adr/0011-a-result-is-only-from-a-reading-taken-in-this-waking.md),
and why [a time it cannot stand behind says whether it was lengthened](docs/adr/0012-a-time-in-doubt-says-whether-it-was-lengthened.md).

## Contributing

Trying the simulator, adding a film and building one are all help, as much as
code is. [`CONTRIBUTING.md`](CONTRIBUTING.md) says how, including how to add a
film to the built-in list.

The tests need only
[PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html)
and a computer:

```sh
tools/check.sh
```

A security problem goes in a private report: see [`SECURITY.md`](SECURITY.md).

## Licence

The firmware, the simulator, the tests and the tools are under the GNU General
Public License, version 3 or, at your option, any later version: see
[`LICENSE`](LICENSE). So are the workflows, the hooks and the build's own
files.

The design of the case and the wiring are under the CERN Open Hardware Licence
Version 2, Strongly Reciprocal: see
[`LICENSE-CERN-OHL-S-2.0.txt`](LICENSE-CERN-OHL-S-2.0.txt). That is everything
in [`case/`](case), the wiring diagram, the picture of the case and the
[build guide](docs/build.md).

The other documents and pictures are under Creative Commons
Attribution-ShareAlike 4.0 International: see
[`LICENSE-CC-BY-SA-4.0.txt`](LICENSE-CC-BY-SA-4.0.txt).

Every file says which of the three it is under: in a line near its top or, if
it cannot hold one, in [`REUSE.toml`](REUSE.toml). Which licence a file takes
by where it is, and the check that keeps every file to it, are in
[`CONTRIBUTING.md`](CONTRIBUTING.md#licences). [`LICENSES/`](LICENSES) has the
three texts again, each under the name the files state.

A built firmware and the simulator also hold other people's work: the screen
library and its two fonts, the Arduino core, Espressif's libraries for the
chip, and the compilers' own libraries.
[`THIRD-PARTY-NOTICES.md`](THIRD-PARTY-NOTICES.md) lists each with its
version, its licence and its notice, and goes with every release and with the
simulator's page. Every part of the firmware is built from source that is
published, and the notices say where each part's is. The Arduino core is
under the GNU Lesser General Public License, which asks for its source to be
offered with the firmware, so each release has it attached beside
`firmware.bin`, with the script PlatformIO built it with. How each part was
read is in
[`docs/research/third-party.md`](docs/research/third-party.md).

The name "lightmeat", and any mark that goes with it, are not licensed. They
may be used to say where this work came from, and not as the name or the mark
of anything else. A file that holds the mark is under its licence as a file,
and says this too.

Copyright © 2026 lightmeat contributors.
