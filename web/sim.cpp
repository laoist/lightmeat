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
#include "sensor.h"

namespace {

class Page final : public Parts {
 public:
  ControlStates now{};  // what the page last said the controls were doing
  float sceneEv = 15.0f;
  // The battery's voltage, in millivolts, as the page last set it: a cell not
  // long off its charger until it does.
  uint16_t batteryMillivolts = 3900;
  // What else the page can set: two parts that fail, and a light that no
  // reading can be taken of. Each is made in what the page's own parts
  // answer, so what the meter does about it is the meter's own code's, as on
  // the board (docs/adr/0004).
  bool noSensor = false;   // the sensor is missing, or has stopped answering
  bool unsteady = false;   // the light never holds steady, whatever the scene
  bool noStoring = false;  // the memory refuses to store, and keeps what it held
  ScreenText screen;    // as last shown
  bool changed = false;

  ControlStates controls() override { return now; }

  bool hasSensor() override { return !noSensor; }
  // The page's sensor is a stand-in for the real one's counts, so the meter
  // takes the light here as it does on the board: by the sensor maker's rule,
  // a sensitivity at a time, each rested by the meter's clock (lib/sensor).
  // A sensor that is not there says so to whatever it is asked: each answers
  // false. Counts are handed over all the same, as a bus with nothing on it
  // would hand over whatever it held, and the meter makes nothing of them.
  bool setSensor(Sensitivity sensitivity) override {
    sensitivity_ = sensitivity;
    return !noSensor;
  }
  bool sensorCounts(uint16_t& counts) override {
    counts = unsteady ? unsteadyCounts() : countsFor(sceneLux(), sensitivity_);
    return !noSensor;
  }
  bool sensorWhiteCounts(uint16_t& counts) override {
    counts = unsteady ? 2 * unsteadyCounts() : whiteCountsFor(sceneLux(), sensitivity_);
    return !noSensor;
  }
  // The page's sensor draws nothing, so there is nothing to shut down, and
  // only a sensor that is there to be told so answers.
  bool shutSensorDown() override { return !noSensor; }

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
  // block was stored is a true one: load gives it back. So is the answer
  // that it was not, from a memory set to refuse: the block it held before is
  // the one it holds still.
  bool store(const char* name, const void* bytes, size_t length) override {
    if (noStoring) return false;
    const uint8_t* from = static_cast<const uint8_t*>(bytes);
    stored_[name].assign(from, from + length);
    return true;
  }
  // Every block is gone, so load answers for each that there is none.
  void forget() { stored_.clear(); }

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
  // What the sensor counts in a light that never holds steady: too few at
  // gains 1/8 and 1/4, and at gain 1 more than that gain is kept to, as if
  // the light came up each time the rule had reached gain 1 for a dark one.
  // The rule then starts again at every third counts, and runs out of tries
  // (lib/sensor). test_sensor works them.
  // shortcut: a second copy of the counts the tests' fake sensor gives for
  // such a light (test/driver.h), since lib/ was not to change for this. If
  // either is changed, give both one home in lib/sensor, beside countsFor.
  // shortcut: the counts go by the gain alone, so a sensor the diagnostics
  // screen holds at one sensitivity counts the same each time, as in no
  // changing light. If that page is to show one, make the counts change.
  uint16_t unsteadyCounts() const { return sensitivity_.gain == Gain::One ? 3000 : 50; }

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

// Takes the sensor away, or with 0 gives it back: a sensor that is missing,
// or that stops answering if a reading is being taken.
EMSCRIPTEN_KEEPALIVE void sim_no_sensor(int gone) { page.noSensor = gone != 0; }

// Makes the light one that never holds steady, in place of the scene, or
// with 0 gives the scene back.
EMSCRIPTEN_KEEPALIVE void sim_unsteady(int unsteady) { page.unsteady = unsteady != 0; }

// Has the memory refuse to store, or with 0 store again. What it held before
// it refused, it holds still.
EMSCRIPTEN_KEEPALIVE void sim_no_storing(int refused) { page.noStoring = refused != 0; }

// Has the memory forget all it holds, as a board's does that has never been
// used. The meter reads its memory only as it starts, so it is as it was
// until it next wakes or is switched on, and is then a new meter.
EMSCRIPTEN_KEEPALIVE void sim_forget() { page.forget(); }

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
  page.now = ControlStates{};
  page.now.readingButton = readingButton != 0;
  page.now.knobPush = knobPush != 0;
  page.now.knobClicks = knobClicks;
  page.now.settingsButton = settingsButton != 0;
  page.now.switchedOff = switchedOff != 0;
  page.changed = false;
  chip.step(nowMs);
  return page.changed;
}

// Draws the screen and gives the display's buffer: 8 bands of 128 bytes, each
// byte a column of 8 dots with its lowest bit at the top. Asleep, or switched
// off, the meter has shown a dark screen, which draws as no dots.
EMSCRIPTEN_KEEPALIVE const uint8_t* sim_dots() {
  if (!displayReady) {
    u8g2_Setup_ssd1306_i2c_128x64_noname_f(&display, U8G2_R0, noHardware, noHardware);
    displayReady = true;
  }
  drawScreen(&display, page.screen);
  return u8g2_GetBufferPtr(&display);
}

// The same screen as words, for screen readers. A dark screen is said as why
// it is dark (screenWords).
EMSCRIPTEN_KEEPALIVE const char* sim_screen() {
  text = screenWords(page.screen);
  return text.c_str();
}

}  // extern "C"
