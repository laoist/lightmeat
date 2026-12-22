// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <cstdint>
#include <cstring>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "run.h"

// The fake parts: what stands in for the real parts wherever there is no
// board. The tests run the meter on them, and so do the simulator's page
// (web/sim.cpp) and the tool that draws the guide's pictures
// (tools/draw_screens.cpp), so a part that fails is made once, here, and
// each of them can have it (docs/adr/0004). The board never includes this.
//
// There is no test framework in here. Whatever includes this says what a
// failure does, by defining driverFailed.

// Called when the fake parts are used as real ones never are, and when the
// tests' driver (test/driver.h) cannot do what it was asked, as when no row
// has the name asked for. The tests' fails the test (test/driver_unity.h),
// and the tool's and the page's stop the program, so none comes back.
inline void driverFailed(const std::string& why);

// They are the controls, the sensor, the screen, the board's memory and the
// chip's sleep. In test_run a test plays the chip: after a sleep it starts
// the run again. In test_chip and on the page the Chip from lib/ is put in
// front of the fake and does that itself. There the fake is still asked to
// arm each sleep, so that a test can have it fail to, and is never told to
// sleep or to restart.
struct FakeParts final : Parts {
  ControlStates now{};  // as the controls are held; clicks wait until looked at
  bool sensor = true;
  // It is there, and takes nothing it is sent: not what it is set to, and not
  // its shut-down before a sleep.
  bool sensorDeaf = false;
  // It is there and takes what it is set to, and a read of its counts is not
  // answered. The counts are handed over all the same, as a bus that nobody
  // checked would hand over whatever it held.
  bool countsSilent = false;
  bool whiteSilent = false;  // it is there, and does not answer for its white channel
  // The light on the sensor, which the fake sensor counts as an ideal one
  // would (countsFor, in lib/sensor). A new fake's is sunny 16: 862.0 lux is
  // EV 15 behind the 30 degree tube (test_exposure works the sum), and a
  // reading of it is over at the first sensitivity. 1.0e9 lux is more than
  // any sensitivity can count, so the fake sensor is then full at each.
  float lux = 862.0f;
  // A light that never steadies, in place of that one: the sensor counts 50
  // at gains 1/8 and 1/4 and 3000 at gain 1, which is 201.6 lux there and
  // starts the reading again at every third counts (test_sensor works it).
  bool unsteady = false;
  std::vector<Sensitivity> sensitivities;  // each one the sensor was set to, in order
  // How many of those were where a reading starts, gain 1/8 and 100 ms
  // (Vishay's application note, document 84323, page 20). In a steady light
  // that is once a reading.
  int readingsBegun = 0;
  // How many times the white channel's counts were taken. The fake's white
  // channel counts twice what its ordinary one does (whiteCountsFor, in
  // lib/sensor).
  int whiteCountsTaken = 0;
  // How many times the sensor was told to shut down, and how many of those it
  // took: a sensor that is not there, or is deaf, takes none.
  int sensorShutDowns = 0;
  int sensorShutDownsTaken = 0;
  bool sensorOn = false;  // it was set, and has not been shut down since
  // The battery's voltage, in millivolts. The fake's pin reads half of it each
  // time it is sampled, as the real one does behind its two resistors, so an
  // even number here is the voltage the meter makes of it. A new fake's is a
  // cell not long off its charger. 0 is a pin that reads nothing, which is
  // also what the board answers for a sample it could not take.
  uint16_t batteryMillivolts = 3900;
  int batteryMissed = 0;   // the next so many samples of the pin are not taken, and answer 0
  int batterySamples = 0;  // how many times the pin was sampled
  ScreenText shown{};
  int shows = 0;  // how many screens were shown that were not dark: how often the screen was lit
  int allShows = 0;  // how many screens were shown at all, dark ones among them
  // What the board's memory holds: each block under its name. A test may put
  // one there, or change one, as a fault or another firmware would have.
  std::map<std::string, std::vector<uint8_t>> memory;
  int writes = 0;                       // how many times a block was stored, whichever it was
  std::map<std::string, int> writesTo;  // and how many times the block of each name was
  // A memory that fails: the next so many stores are not stored, and answer
  // so. With a name, only stores of that block are among them, and every
  // other is stored. kEveryStore is a memory that never stores again; with
  // nothing in it either, that is a memory that could not be opened, which on
  // the board gives no block and stores none (src/main.cpp).
  int storesToFail = 0;
  std::string onlyFailing;
  int failedWrites = 0;  // how many stores were not stored
  int loads = 0;         // how many times a block was asked for
  // The next so many blocks asked for cannot be read, and answer so. With a
  // name, only that block is among them.
  int loadsToFail = 0;
  std::string onlyUnread;
  bool asleep = false;
  // The last order a sleep was armed for, what of it was armed, and how many
  // orders have been.
  SleepOrder order{};
  Armed armed{};
  int arms = 0;
  // A chip that cannot arm a way of waking: the controls, the timer or the
  // power switch. It answers so, and that way is then not armed.
  bool controlsArm = true, timerArms = true, switchArms = true;
  // A chip that answers for every way, whatever the order named: "armed" for
  // one it was not asked to arm too, unless it is set above to refuse it.
  bool answersForEveryWay = false;
  bool restarted = false;  // told to restart, in place of a sleep

  ControlStates controls() override {
    ControlStates looked = now;
    now.knobClicks = 0;
    return looked;
  }
  bool hasSensor() override { return sensor; }
  bool setSensor(Sensitivity sensitivity) override {
    if (!sensor || sensorDeaf) return false;
    sensorOn = true;
    sensitivities.push_back(sensitivity);
    if (sensitivity == Sensitivity{Gain::Eighth, IntegrationTime::Ms100}) readingsBegun++;
    return true;
  }
  // A sensor that has gone since it was set does not answer.
  bool sensorCounts(uint16_t& counts) override {
    if (sensitivities.empty()) {
      driverFailed("the sensor's counts were taken before it was set");
      return false;
    }
    counts = unsteady ? unsteadyCounts() : countsFor(lux, sensitivities.back());
    return sensor && !countsSilent;
  }
  bool sensorWhiteCounts(uint16_t& counts) override {
    if (sensitivities.empty()) {
      driverFailed("the sensor's white counts were taken before it was set");
      return false;
    }
    whiteCountsTaken++;
    counts = unsteady ? 2 * unsteadyCounts() : whiteCountsFor(lux, sensitivities.back());
    return sensor && !whiteSilent;
  }
  bool shutSensorDown() override {
    if (asleep) driverFailed("the sensor was shut down after it was sent to sleep");
    sensorShutDowns++;
    bool taken = sensor && !sensorDeaf;
    if (taken) {
      sensorShutDownsTaken++;
      sensorOn = false;
    }
    return taken;
  }
  uint16_t batteryPinMillivolts() override {
    if (asleep) driverFailed("the battery's pin was sampled after it was sent to sleep");
    batterySamples++;
    if (batteryMissed > 0) {
      batteryMissed--;
      return 0;
    }
    return batteryMillivolts / 2;
  }
  void show(const ScreenText& text) override {
    if (asleep) driverFailed("a screen was shown after it was sent to sleep");
    shown = text;
    allShows++;
    if (text.dark == Dark::No) shows++;
  }
  // What the sensor counts in the light that never steadies, where it is set now.
  // shortcut: the counts go by the gain alone, so a sensor the diagnostics
  // screen holds at one sensitivity counts the same each time, as in no
  // changing light. If that page is to show one, make the counts change.
  uint16_t unsteadyCounts() const { return sensitivities.back().gain == Gain::One ? 3000 : 50; }
  std::optional<size_t> load(const char* name, void* bytes, size_t length) override {
    loads++;
    if (loadsToFail > 0 && (onlyUnread.empty() || onlyUnread == name)) {
      loadsToFail--;
      return std::nullopt;
    }
    auto found = memory.find(name);
    if (found == memory.end()) return 0;
    const std::vector<uint8_t>& block = found->second;
    // An empty block has no bytes to point at, and copying none from nowhere is not allowed.
    if (block.empty() || block.size() > length) return 0;
    std::memcpy(bytes, block.data(), block.size());
    return block.size();
  }
  bool store(const char* name, const void* bytes, size_t length) override {
    if (asleep) {
      driverFailed("stored after it was sent to sleep");
      return false;
    }
    if (storesToFail > 0 && (onlyFailing.empty() || onlyFailing == name)) {
      storesToFail--;
      failedWrites++;
      return false;
    }
    const uint8_t* from = static_cast<const uint8_t*>(bytes);
    memory[name].assign(from, from + length);
    writes++;
    writesTo[name]++;
    return true;
  }
  Armed arm(const SleepOrder& asked) override {
    order = asked;
    arms++;
    armed = answersForEveryWay ? Armed{true, true, true} : everyWayOf(asked);
    armed.controls = armed.controls && controlsArm;
    armed.timer = armed.timer && timerArms;
    armed.powerSwitch = armed.powerSwitch && switchArms;
    return armed;
  }
  void sleep() override { asleep = true; }
  void restart() override { restarted = true; }
};

// More stores than any meter makes: a memory that never stores again.
const int kEveryStore = 1 << 30;
