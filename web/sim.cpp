// SPDX-License-Identifier: GPL-3.0-or-later

// The meter in a browser: the firmware's own code compiled to WebAssembly, with
// the page standing in for the reading button, the knob, the settings button,
// the power switch, the sensor, the battery, the screen and the board's
// memory. The meter in lib/ drives it through Parts, as it drives the board in
// src/main.cpp. The chip that sleeps and wakes is played by Chip in lib/,
// which is what the tests use too.
#include <emscripten/emscripten.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "chip.h"
#include "display.h"
#include "exposure.h"
#include "prototype_plug.h"
#include "sensor.h"

namespace {

class Page final : public Parts {
 public:
  ControlStates now{};  // what the page last said the controls were doing
  float sceneEv = 15.0f;
  // The battery's voltage, in millivolts, as the page last set it: a cell not
  // long off its charger until it does.
  uint16_t batteryMillivolts = 3900;
  ScreenText screen;    // as last shown
  bool changed = false;

  ControlStates controls() override { return now; }

  bool hasSensor() override { return true; }
  // The page's sensor is a stand-in for the real one's counts, so the meter
  // takes the light here as it does on the board: by the sensor maker's rule,
  // a sensitivity at a time, each rested by the meter's clock (lib/sensor).
  bool setSensor(Sensitivity sensitivity) override {
    sensitivity_ = sensitivity;
    return true;
  }
  bool sensorCounts(uint16_t& counts) override {
    counts = countsFor(sceneLux(), sensitivity_);
    return true;
  }
  bool sensorWhiteCounts(uint16_t& counts) override {
    counts = whiteCountsFor(sceneLux(), sensitivity_);
    return true;
  }

  // The page's pin reads half the battery's voltage, as the board's does
  // behind its two resistors, and the same each time it is sampled.
  uint16_t batteryPinMillivolts() override { return batteryMillivolts / 2; }

  void show(const ScreenText& text) override {
    screen = text;
    changed = true;
  }

  size_t load(const char* name, void* bytes, size_t length) override {
    auto found = stored_.find(name);
    if (found == stored_.end()) return 0;
    const std::vector<uint8_t>& block = found->second;
    // An empty block has no bytes to point at, and copying none from nowhere is not allowed.
    if (block.empty() || block.size() > length) return 0;
    std::memcpy(bytes, block.data(), block.size());
    return block.size();
  }
  // The page's memory keeps whatever it is given, so the answer that the
  // block was stored is a true one: load gives it back.
  bool store(const char* name, const void* bytes, size_t length) override {
    const uint8_t* from = static_cast<const uint8_t*>(bytes);
    stored_[name].assign(from, from + length);
    return true;
  }

  // The chip in front of the page plays the sleep, and wakes by whatever this
  // says is armed. Nothing here can refuse to be: every way an order names.
  Armed arm(const SleepOrder& order) override { return everyWayOf(order); }
  // Never asked: the chip keeps these two for itself.
  void sleep() override {}
  void restart() override {}

 private:
  // The light an ideal tube would put on the sensor for that scene, which an
  // ideal sensor then counts.
  float sceneLux() const { return std::pow(2.0f, sceneEv - evFromLux(1.0f, 0.0f)); }

  Sensitivity sensitivity_{};    // as the sensor was last set
  std::map<std::string, std::vector<uint8_t>> stored_;  // what the board's memory holds, by name
};

Page page;
Chip chip(page);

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

// Sets the scene in front of the sensor, as an EV.
EMSCRIPTEN_KEEPALIVE void sim_scene(float ev) { page.sceneEv = ev; }

// Sets the battery's voltage, in millivolts: the meter's pin reads half of
// it from then on. What a voltage means is the meter's to say
// (lib/meter/battery). A number that 16 bits of millivolts do not hold is
// taken as the nearest that they do.
EMSCRIPTEN_KEEPALIVE void sim_battery(int millivolts) {
  page.batteryMillivolts = static_cast<uint16_t>(std::min(std::max(millivolts, 0), UINT16_MAX));
}

// PROTOTYPE (#74): the page's cable, which drawing of the plug, and whether a
// low battery and the plug show by turns and not side by side.
EMSCRIPTEN_KEEPALIVE void sim_plug(int pluggedIn, int look, int byTurns) {
  plugPrototype.pluggedIn = pluggedIn != 0;
  plugPrototype.look = look;
  plugPrototype.byTurns = byTurns != 0;
}

// PROTOTYPE (#75): the plug picture in place of the screen, each dot of the
// plug that many dots square, or 0 for the screen as it is.
EMSCRIPTEN_KEEPALIVE void sim_plug_picture(int scale) { plugPrototype.picture = scale; }

// PROTOTYPE (#74): whether the screen last drawn had room for all of it.
bool lastFitted = true;
EMSCRIPTEN_KEEPALIVE int sim_fits() { return lastFitted; }

// One look at the controls, as the firmware's loop takes many times a second.
// Each is 1 while it is pressed, and the power switch is 1 while it is at off.
// Answers 1 when the screen, or what is said in its place, has changed.
EMSCRIPTEN_KEEPALIVE int sim_step(uint32_t nowMs, int readingButton, int knobPush, int knobClicks,
                                  int settingsButton, int switchedOff) {
  // The meter's clock starts at the first look, as the board's starts when it
  // is powered. The page's has been running since it began to load, which
  // would have used up some of the switch-on picture's time, or all of it.
  static uint32_t firstMs = nowMs;
  nowMs -= firstMs;
  // Each by its name, so that no two can be swapped unseen. The page's knob
  // is never left between clicks, so its turning contacts stay open.
  page.now = ControlStates{};
  page.now.readingButton = readingButton != 0;
  page.now.knobPush = knobPush != 0;
  page.now.knobClicks = knobClicks;
  page.now.settingsButton = settingsButton != 0;
  page.now.switchedOff = switchedOff != 0;
  page.changed = false;
  bool wasAsleep = chip.asleep(), wasOff = chip.off();
  chip.step(nowMs);
  // Falling asleep blanks the screen, and a sleeping meter that is switched
  // off is then said to be off, though nothing is shown to do either.
  return page.changed || chip.asleep() != wasAsleep || chip.off() != wasOff;
}

// Draws the screen and gives the display's buffer: 8 bands of 128 bytes, each
// byte a column of 8 dots with its lowest bit at the top. Asleep, or switched
// off, it is blank.
EMSCRIPTEN_KEEPALIVE const uint8_t* sim_dots() {
  if (!displayReady) {
    u8g2_Setup_ssd1306_i2c_128x64_noname_f(&display, U8G2_R0, noHardware, noHardware);
    displayReady = true;
  }
  if (chip.asleep() && !plugPrototype.picture) {  // PROTOTYPE (#75): the picture is of a dark meter
    u8g2_ClearBuffer(&display);
  } else {
    lastFitted = drawScreen(&display, page.screen);
  }
  return u8g2_GetBufferPtr(&display);
}

// The same screen as words, for screen readers.
EMSCRIPTEN_KEEPALIVE const char* sim_screen() {
  text = chip.off() ? offWords() : chip.asleep() ? asleepWords() : screenWords(page.screen);
  return text.c_str();
}

}  // extern "C"
