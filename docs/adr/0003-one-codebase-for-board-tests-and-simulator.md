# The board, the tests and the simulator run the same code

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

Everything the meter does, down to drawing the dots on its screen, lives in libraries that know nothing about the board: `lib/` holds the sums, the films, the scales, the settings, the saved state, the drawing, and what each press and turn of the controls does, including when the meter stores and sleeps. The firmware in `src/` only connects those to the real button, knob, sensor and screen. The same libraries are compiled three ways: for the board, for the tests on a computer, and to WebAssembly for the simulator. We chose this so that the design can be tried, and its screen judged dot for dot, before the parts exist and by people who never build one, with no second copy of the logic to drift.

This is why the screen library is U8g2. Its core is plain C that draws into a buffer on any machine, so the drawing code is tested and simulated as it will run on the board.

## Considered Options

- **Adafruit GFX and SSD1306.** The usual choice for this screen, but it needs the Arduino environment, so the drawing could only run on a board.
- **A simulator written separately in JavaScript.** Quicker to start, but it would be a second copy of the meter's behaviour, free to disagree with the firmware.
- **A whole-board simulator such as Wokwi.** Simulates the real chip and screen, but needs the firmware finished enough to boot and cannot be published as a plain web page.
- **Shared libraries with U8g2 (chosen).**

## Consequences

New behaviour goes in `lib/`, with tests, and `src/` stays thin. Drawing code must keep to U8g2's C interface, which is all that runs off the board. The fonts are the ones U8g2 ships.
