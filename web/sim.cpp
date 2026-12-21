// SPDX-License-Identifier: GPL-3.0-or-later

// The meter in a browser: the firmware's own code compiled to WebAssembly, with
// the page standing in for the reading button, the knob, the settings button,
// the power switch, the sensor, the battery, the screen and the board's
// memory. The meter in lib/ drives it through Parts, as it drives the board in
// src/main.cpp. The page's parts are the fake parts the tests run the meter
// on (lib/meter/fake_parts.h), so this file holds none of its own: it sets
// the fake as the page asks and hands the page what the fake was shown. The
// chip that sleeps and wakes is played by Chip in lib/, which is what the
// tests use too.
#include <emscripten/emscripten.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "chip.h"
#include "display.h"
#include "exposure.h"
#include "fake_parts.h"

#ifdef __EMSCRIPTEN__
// The meter used a part as a real one never is. The program stops, and says
// why where a browser shows a page's errors. The page's driver then looks at
// it no more (web/driver.js), and the page's check (web/smoke.js) fails on it. The adapter's tests fail the test instead (test/test_sim).
inline void driverFailed(const std::string& why) {
  std::fprintf(stderr, "%s\n", why.c_str());
  std::abort();
}
#endif

namespace {

// A new fake's light is sunny 16, its battery a cell not long off its
// charger, and its memory empty, as a board's is that has never been used.
//
// shortcut: the fake keeps every sensitivity its sensor was set to, for a test
// to read, so the page's list grows by 8 bytes each time the sensor is set,
// up to fourteen times a reading, and is never emptied. If a page left reading
// for days ever runs out of memory, have the fake keep only the last unless
// a test asks.
FakeParts parts;
Chip chip(parts);

std::string text;

// The real screen library, set up for the real screen, with nothing wired to it.
u8g2_t display;
bool displayReady = false;
uint8_t noHardware(u8x8_t*, uint8_t, uint8_t, void*) { return 1; }
}  // namespace

// Powering up, as the board's setup() does. The page's power switch starts at
// on, so each time the page loads the meter is switched on, and shows its
// switch-on picture.
int main() {
  chip.powerUp(0);
  // Only a function named main may end without saying what it returns, and
  // the adapter's tests build this one under another name (test/test_sim).
  return 0;
}

extern "C" {

// Sets the scene in front of the sensor, as an EV: the light an ideal tube
// would put on the sensor for that scene, which the fake's ideal sensor then
// counts.
EMSCRIPTEN_KEEPALIVE void sim_scene(float ev) {
  parts.lux = std::pow(2.0f, ev - evFromLux(1.0f, 0.0f));
}

// Sets the battery's voltage, in millivolts: the meter's pin reads half of
// it from then on. What a voltage means is the meter's to say
// (lib/meter/battery). A number that 16 bits of millivolts do not hold is
// taken as the nearest that they do.
EMSCRIPTEN_KEEPALIVE void sim_battery(int millivolts) {
  parts.batteryMillivolts = static_cast<uint16_t>(std::min(std::max(millivolts, 0), UINT16_MAX));
}

// Takes the sensor away, or with 0 gives it back: a sensor that is missing,
// or that stops answering if a reading is being taken.
EMSCRIPTEN_KEEPALIVE void sim_no_sensor(int gone) { parts.sensor = gone == 0; }

// Makes the light one that never holds steady, in place of the scene, or
// with 0 gives the scene back.
EMSCRIPTEN_KEEPALIVE void sim_unsteady(int unsteady) { parts.unsteady = unsteady != 0; }

// Has the memory refuse to store, or with 0 store again. What it held before
// it refused, it holds still.
EMSCRIPTEN_KEEPALIVE void sim_no_storing(int refused) {
  parts.storesToFail = refused != 0 ? kEveryStore : 0;
}

// Has the memory forget all it holds, as a board's does that has never been
// used. The meter reads its memory only as it starts, so it is as it was
// until it next wakes or is switched on, and is then a new meter.
EMSCRIPTEN_KEEPALIVE void sim_forget() { parts.memory.clear(); }

// One look at the controls, as the firmware's loop takes many times a second.
// Each is 1 while it is pressed, and the power switch is 1 while it is at off.
// Answers 1 when the screen has changed, a screen going dark among them.
EMSCRIPTEN_KEEPALIVE int sim_step(uint32_t nowMs, int readingButton, int knobPush, int knobClicks,
                                  int settingsButton, int switchedOff) {
  // The meter's clock starts at the first look, as the board's starts when it
  // is powered. The page's has been running since it began to load, which
  // would have used up some of the switch-on picture's time, or all of it.
  static uint32_t firstMs = nowMs;
  nowMs -= firstMs;
  // Each by its name, so that no two can be swapped unseen. The page's knob
  // is never left between clicks, so its turning contacts stay open.
  parts.now = ControlStates{};
  parts.now.readingButton = readingButton != 0;
  parts.now.knobPush = knobPush != 0;
  parts.now.knobClicks = knobClicks;
  parts.now.settingsButton = settingsButton != 0;
  parts.now.switchedOff = switchedOff != 0;
  int shownBefore = parts.allShows;
  chip.step(nowMs);
  return parts.allShows != shownBefore;
}

// Draws the screen and gives the display's buffer: 8 bands of 128 bytes, each
// byte a column of 8 dots with its lowest bit at the top. Asleep, or switched
// off, the meter has shown a dark screen, which draws as no dots.
EMSCRIPTEN_KEEPALIVE const uint8_t* sim_dots() {
  if (!displayReady) {
    u8g2_Setup_ssd1306_i2c_128x64_noname_f(&display, U8G2_R0, noHardware, noHardware);
    displayReady = true;
  }
  drawScreen(&display, parts.shown);
  return u8g2_GetBufferPtr(&display);
}

// The same screen as words, for screen readers. A dark screen is said as why
// it is dark (screenWords).
EMSCRIPTEN_KEEPALIVE const char* sim_screen() {
  text = screenWords(parts.shown);
  return text.c_str();
}

}  // extern "C"
