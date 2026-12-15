# lightmeat

An open-source physical light meter for film photographers. It is built for
what small shoe-mount meters leave out: very small apertures, very long times
and reciprocity correction, so it serves pinhole cameras as well as lens
cameras.

## Status

Early. The exposure sums and the built-in film list are written and tested on
a computer. Nothing has run on the real parts yet, so there is no wiring guide
or case to print.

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
| Controls | One push button, one clickable rotary knob |
| Case | 3D printed |

No custom circuit board is needed.

## Running the tests

The sums have no hardware in them, so they run on a computer. Install
[PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html),
then:

```sh
pio test -e native
```

`python3 tools/fit_films.py` reproduces the fitted reciprocity numbers from the
makers' published tables in
[`docs/research/film-reciprocity.md`](docs/research/film-reciprocity.md).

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
