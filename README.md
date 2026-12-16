# 💡🥩 lightmeat

[![Tests](https://github.com/laoist/lightmeat/actions/workflows/test.yml/badge.svg)](https://github.com/laoist/lightmeat/actions/workflows/test.yml)
[![Simulator](https://github.com/laoist/lightmeat/actions/workflows/simulator.yml/badge.svg)](https://laoist.github.io/lightmeat/)

An open-source physical light meter for film photographers. It is built for
what small shoe-mount meters leave out: very small apertures, very long times
and reciprocity correction, so it serves pinhole cameras as well as lens
cameras.

**[Try the simulator](https://laoist.github.io/lightmeat/)**: the meter's own
code running in your browser, with a knob to turn and a button to press.

## Status

Early. The exposure sums, the built-in film list, the settings, the drawing of
the screen, what each control does and when the meter stores, sleeps and wakes
are written and tested on a computer, and the firmware builds for the board. Nothing has run on the real parts yet, so
the [build guide](docs/build.md) is written from the design and has not been
followed, and the case is a first model that has not been printed.

## What it will do

- Take a reflective reading over a 45° angle.
- Store four cameras, each with its loaded film, rated ISO and compensation.
- Work the same way for every camera, with apertures from f/1 to f/1024: set
  the aperture or the time and it gives the other.
- Give short times as the nearest shutter speed, with the leftover in thirds
  of a stop, and times over a second exactly.
- Lengthen long times for the loaded film's reciprocity failure, from the
  maker's own figures. Thirteen films are built in and four more can be
  entered on the meter.

The full behaviour is in [`docs/spec-v1.md`](docs/spec-v1.md) and the terms it
uses are in [`GLOSSARY.md`](GLOSSARY.md).

## Parts

| Part | Choice |
|---|---|
| Sensor | VEML7700 breakout |
| Board | Seeed XIAO ESP32-S3 |
| Screen | 0.96" SSD1306 OLED |
| Battery | 400 mAh or larger rechargeable cell |
| Controls | One reading button, one knob that turns and clicks |
| Case | 3D printed |

No custom circuit board is needed. What exactly to buy, rough prices and where
are in the [build guide](docs/build.md), with the wiring, the assembly and the
calibration step by step.

## Building for the board

`pio run` builds the firmware for the Seeed XIAO ESP32-S3, and
`pio run -t upload` flashes it over USB; what to do when the board is not found
is in the [build guide](docs/build.md). The firmware has not yet run on real
parts.

![Wiring, in three pictures: the screen and the light sensor each on GND, 3V3, D5 and D4; the reading button on D0; the knob on D1, D3 and D8; the battery on the pads under the board](docs/wiring.svg)

The same wiring is a table in [`docs/spec-v1.md`](docs/spec-v1.md), under
"Wiring". The picture is drawn by `tools/draw_wiring.py`.

## Printing the case

![The case pulled apart: the back face with its screen window, knob hole and button hole; the tray with its walls; the shoe foot below](docs/case.png)

The case is modelled in [`case/lightmeat.scad`](case/lightmeat.scad). With
a development snapshot of [OpenSCAD](https://openscad.org/downloads.html#snapshots)
installed, `case/build.sh` exports its four
parts (tray, lid, tube and shoe foot) into `case/print/`, ready to open in a
slicer. It is a first model, drawn from typical part sizes: check the numbers at
the top of the file against your own parts before printing.

## Running the tests

The sums have no hardware in them, so they run on a computer. Install
[PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html),
then:

```sh
tools/check.sh
```

That runs `pio test -e native` and fails on a compiler warning in the project's
own code. `tools/check.sh --all` also builds the firmware for the board and,
with Emscripten installed, builds the simulator and checks it behaves. What a
review looks for is in [`CODING_STANDARDS.md`](CODING_STANDARDS.md).

To have that check run before every commit, turn on the hook once:
`git config core.hooksPath .githooks`.

To see a change to the simulator page before pushing it, `tools/screenshots.py`
saves pictures of the page in a few states; how to set it up is at the top of
the file.

`python3 tools/fit_films.py` reproduces the fitted reciprocity numbers from the
makers' published tables in
[`docs/research/film-reciprocity.md`](docs/research/film-reciprocity.md).

The simulator in `web/` is the same code compiled for the browser, drawing the
screen dot for dot. With
[Emscripten](https://emscripten.org/docs/getting_started/downloads.html)
installed, `pio pkg install -e native` fetches the screen library and
`web/build.sh` builds the simulator into `_site/`.

## Adding a film

Films join the built-in list by pull request:

1. Add the maker's published reciprocity figures, with a link to the source,
   to [`docs/research/film-reciprocity.md`](docs/research/film-reciprocity.md).
2. If the maker publishes a table of times and not an exponent, add its points
   to `tools/fit_films.py` and run it to get the threshold and exponent.
3. Add the film to `lib/films/films.cpp`, with a comment giving the source and
   how far the fit is from the maker's figures.
4. Add the maker's times to a test in `test/test_films/` and run the tests.
   They also check that the film's name fits the screen; "Fomapan 400" is
   about as long as a name can be.

Why films are a threshold and an exponent is in
[ADR 0001](docs/adr/0001-reciprocity-as-threshold-and-exponent.md). Why new
behaviour belongs in `lib/` and not `src/` is in
[ADR 0003](docs/adr/0003-one-codebase-for-board-tests-and-simulator.md). How
`lib/` drives the real parts is in
[ADR 0004](docs/adr/0004-the-meter-drives-its-parts-through-one-seam.md).

## Licence

The firmware, the simulator, the tests and the tools are under the GNU General
Public License, version 3 or, at your option, any later version: see
[`LICENSE`](LICENSE).

The design of the case and the wiring are under the CERN Open Hardware Licence
Version 2, Strongly Reciprocal: see
[`LICENSE-CERN-OHL-S-2.0.txt`](LICENSE-CERN-OHL-S-2.0.txt).

The documents and the pictures are under Creative Commons
Attribution-ShareAlike 4.0 International: see
[`LICENSE-CC-BY-SA-4.0.txt`](LICENSE-CC-BY-SA-4.0.txt).

The name "lightmeat", and any mark that goes with it, are not licensed. They
may be used to say where this work came from, and not as the name or the mark
of anything else.

Copyright © 2026 lightmeat contributors.
