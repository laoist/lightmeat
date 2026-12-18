// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <cstring>
#include <initializer_list>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "chip.h"
#include "run.h"

// The driver: how the tests, and the tool that draws the guide's pictures
// (tools/draw_screens.cpp), work the meter. It works a bare Meter, where a
// turn and a click are calls into lib/meter, and a meter run on the fake parts,
// where they are controls held closed while a clock moves on. Either way a row
// of the settings, a film in the list of films or a custom film is reached by
// its name, as the screen says it, and never by counting clicks: turnTo. So a
// row can be added or moved, and nothing that goes to another row changes.
//
// There is no Unity in here, so that the tool can include it. Whatever
// includes this says what a failure does, by defining driverFailed. The tests
// include test/driver_unity.h, which fails the test.

// Called when the driver cannot do what it was asked, as when no row has the
// name asked for, and when the fake parts are used as real ones never are.
// The tests' fails the test and the tool's stops the program, so neither
// comes back.
inline void driverFailed(const std::string& why);

// The fake that stands in for the real parts: the controls, the sensor, the
// screen, the board's memory and the chip's sleep. In test_run a test plays the
// chip: after a sleep it starts the run again. In test_chip the Chip from lib/
// is put in front of the fake and does that itself. There the fake is still
// asked to arm each sleep, so that a test can have it fail to, and is never
// told to sleep or to restart.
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
    if (shown.dark == Dark::No) driverFailed("the sensor was shut down before the screen was dark");
    sensorShutDowns++;
    bool taken = sensor && !sensorDeaf;
    if (taken) sensorShutDownsTaken++;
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
    if (text.dark == Dark::No) shows++;
  }
  // What the sensor counts in the light that never steadies, where it is set now.
  uint16_t unsteadyCounts() const { return sensitivities.back().gain == Gain::One ? 3000 : 50; }
  size_t load(const char* name, void* bytes, size_t length) override {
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

// More stores than any test makes: a memory that never stores again.
const int kEveryStore = 1 << 30;

// The controls' states, built by name: those named are closed, and every other
// is at rest. closed({&ControlStates::readingButton, &ControlStates::knobPush})
// is the reading button and the push of the knob, both pressed.
inline ControlStates closed(std::initializer_list<bool ControlStates::*> controls) {
  ControlStates states{};
  for (bool ControlStates::* control : controls) states.*control = true;
  return states;
}

// The same controls, with the power switch at off.
inline ControlStates switchedOff(ControlStates states) {
  states.switchedOff = true;
  return states;
}

// The nine sensitivities a reading can end at, by the names the tests use.
inline constexpr Sensitivity kEighth25   = {Gain::Eighth,  IntegrationTime::Ms25 };
inline constexpr Sensitivity kEighth50   = {Gain::Eighth,  IntegrationTime::Ms50 };
inline constexpr Sensitivity kEighth100  = {Gain::Eighth,  IntegrationTime::Ms100};
inline constexpr Sensitivity kQuarter100 = {Gain::Quarter, IntegrationTime::Ms100};
inline constexpr Sensitivity kOne100     = {Gain::One,     IntegrationTime::Ms100};
inline constexpr Sensitivity kTwo100     = {Gain::Two,     IntegrationTime::Ms100};
inline constexpr Sensitivity kTwo200     = {Gain::Two,     IntegrationTime::Ms200};
inline constexpr Sensitivity kTwo400     = {Gain::Two,     IntegrationTime::Ms400};
inline constexpr Sensitivity kTwo800     = {Gain::Two,     IntegrationTime::Ms800};

// A light of that many lux, as a reading the meter stands behind. It fails
// if no reading by the rule could have given that light (Reading::light, in
// lib/sensor).
inline Reading lightOf(float lux) {
  std::optional<Reading> light = Reading::light(lux);
  if (!light) driverFailed(std::to_string(lux) + " lux is a light that no reading could give");
  return light.value_or(Reading::noAnswer());
}

// One of the diagnostics screen's readings, of that light and no more: for a
// test of its first page, which shows nothing else of a reading.
inline SensorFigures figuresOf(float lux) { return {lightOf(lux), 0, kEighth100, 0}; }

inline const ControlStates kUntouched{};
inline const ControlStates kReadingButtonDown = closed({&ControlStates::readingButton});
inline const ControlStates kKnobPushed = closed({&ControlStates::knobPush});
inline const ControlStates kSettingsButtonDown = closed({&ControlStates::settingsButton});
// Every control that can wake the meter, closed: the settings button cannot.
inline const ControlStates kAllClosed = closed(
    {&ControlStates::readingButton, &ControlStates::knobPush, &ControlStates::knobA,
     &ControlStates::knobB});

const uint32_t kLookMs = 10;    // the controls are looked at this often, as the board's loop does
const uint32_t kPressMs = 100;  // how long a press lasts, and how long after it nothing is touched

// How long a reading takes on the fake parts, from the look that begins it to
// the look that has it, by the times in Vishay's application note (document
// 84323, pages 3, 4 and 15; test_sensor works them): the sensor is rested for
// 2.5 ms and 1.3 integration times after each change, which is 132.5 ms at
// 100 ms and, with the clock's own millisecond, 134. The rest is counted from
// the look after the sensor is set, 10 ms on, and the first look 134 ms after
// that is 140 ms after it. So counts are taken 150 ms after the sensor is set.
//
// In ordinary light, 54 to 5400 lux or so, the first counts are the reading.
const uint32_t kReadingMs = 150;
// In the dark, under 0.84 lux, the sensor is set seven times: four gains at
// 100 ms, and then 200, 400 and 800 ms, whose rests of 262.5, 522.5 and
// 1042.5 ms are seen at 270, 530 and 1050.
// 4 x 150 + (10 + 270) + (10 + 530) + (10 + 1050) = 2480.
const uint32_t kDarkReadingMs = 2480;
// A press of a button counts at the third look at it: it has to have stayed
// pressed for 20 ms (lib/input). So a reading begins 30 ms into a press.
const uint32_t kPressCountsMs = 30;

// A meter run on the fake parts, and its clock. What is run is a Run or a
// Chip: RunDriver and ChipDriver, below. A test keeps the parts, to set the
// sensor and to see what was shown and stored.
class Driver {
 public:
  FakeParts& parts;
  // The time of the last look. A test never passes a time in: it holds the
  // controls for as long as it is about (holdFor), and the clock moves on.
  //
  // It starts a second before the millisecond count wraps round to zero, so
  // the wrap comes a second into every meter driven, where it has to make no
  // difference. A test of a time near the wrap sets this first.
  uint32_t nowMs = 0u - 1000u;

  // One look at the controls as they are, 10 ms after the last.
  void look() {
    nowMs += kLookMs;
    step();
  }

 protected:
  explicit Driver(FakeParts& parts) : parts(parts) {}
  ~Driver() = default;

 private:
  virtual void step() = 0;
};

// Holds the controls in one state for a time, looked at every 10 ms as the
// loop would. With every control at rest, this is the meter left alone.
inline void holdFor(Driver& meter, const ControlStates& states, uint32_t ms) {
  meter.parts.now = states;
  for (uint32_t gone = 0; gone < ms; gone += kLookMs) meter.look();
}

// Turns the knob by whole clicks, with its contacts back at rest and nothing
// else touched.
inline void turn(Driver& meter, int clicks) {
  ControlStates turned{};
  turned.knobClicks = clicks;
  holdFor(meter, turned, kLookMs);
}

// One press of a control, and letting it go.
inline void press(Driver& meter, bool ControlStates::* control) {
  holdFor(meter, closed({control}), kPressMs);
  holdFor(meter, kUntouched, kPressMs);
}
inline void click(Driver& meter) { press(meter, &ControlStates::knobPush); }
inline void pressSettingsButton(Driver& meter) { press(meter, &ControlStates::settingsButton); }
inline void pressReadingButton(Driver& meter) { press(meter, &ControlStates::readingButton); }

// What the meter last showed.
inline const ScreenText& screenText(const Driver& meter) { return meter.parts.shown; }

// Drives a Run, and plays the chip's part by hand, so that a test can choose
// what woke the meter.
class RunDriver final : public Driver {
 public:
  explicit RunDriver(FakeParts& parts) : Driver(parts) {}

  // The meter is powered up, switched on or woken, now. Waking restarts the
  // board, so each start is a new Run on the same parts.
  void start(Woke woke) {
    WakeCauses causes{};
    causes.powerSwitch = woke == Woke::PowerSwitch;
    causes.timer = woke == Woke::Timer;
    causes.readingButton = woke == Woke::ReadingButton;
    causes.otherControl = woke == Woke::OtherControl;
    start(causes);
  }
  // The same, told everything a chip named as having woken it.
  void start(const WakeCauses& causes) {
    parts.asleep = parts.restarted = false;
    run_.emplace(parts);
    run_->start(causes, nowMs);
  }

 private:
  // Nothing is asked of a run that has sent the parts to sleep, or told them
  // to restart.
  void step() override {
    if (!run_) return driverFailed("the meter was driven before it was started");
    if (!parts.asleep && !parts.restarted) run_->step(nowMs);
  }

  std::optional<Run> run_;
};

// Drives a Chip, which sleeps and wakes by itself.
class ChipDriver final : public Driver {
 public:
  explicit ChipDriver(FakeParts& parts) : Driver(parts), chip_(parts) {}

  // The battery is joined, now.
  void powerUp() { chip_.powerUp(nowMs); }
  bool asleep() const { return chip_.asleep(); }
  bool off() const { return chip_.off(); }
  Woke woke() const { return chip_.woke(); }

 private:
  void step() override { chip_.step(nowMs); }

  Chip chip_;
};

// What follows works a bare Meter and a driven one alike: `meter` is either.

// The row of a list that the highlight is on.
template <class AMeter>
Row highlightedRow(const AMeter& meter) {
  ScreenText screen = screenText(meter);
  return screen.rows[screen.highlightedRow];
}

// Turns the knob, a click at a time, until the highlight is on the row of that
// name: a row of the settings, a film in the list of films, or a custom film
// in the list of those. The name is the one the screen gives the row. It fails
// if no list is showing with the highlight on a row of it, and if it comes all
// the way round the list, or stops at an end of it, without finding the name.
template <class AMeter>
void turnTo(AMeter& meter, const std::string& name) {
  const ScreenText first = screenText(meter);
  if (first.highlighted != Piece::Row) {
    return driverFailed("asked to turn to \"" + name + "\" with the highlight on no row of a list");
  }
  while (highlightedRow(meter).name != name) {
    const ScreenText before = screenText(meter);
    turn(meter, 1);
    const ScreenText after = screenText(meter);
    if (after == first || after == before) {
      return driverFailed("there is no row named \"" + name + "\" in the list \"" + first.topLeft +
                          "\"");
    }
  }
}

// Loads a film in the selected camera as the user would, from the main
// screen: the settings button opens the settings, a click on the film row
// opens the list of films, turning moves through it, and a click loads the
// film the highlight is on. It fails if the main screen does not then name
// that film, at the left of its top line: "1 Tri-X 400".
template <class AMeter>
void load(AMeter& meter, const std::string& film) {
  pressSettingsButton(meter);
  turnTo(meter, "Film");
  click(meter);
  turnTo(meter, film);
  click(meter);
  const std::string cameraAndFilm = screenText(meter).topLeft;
  if (cameraAndFilm.substr(cameraAndFilm.find(' ') + 1) != film) {
    driverFailed("\"" + film + "\" was clicked in the list of films and is not loaded");
  }
}

// Locks the selected camera, or unlocks one that is locked, from the main
// screen: a click on the lock's row of the settings flips it.
template <class AMeter>
void flipTheLock(AMeter& meter) {
  pressSettingsButton(meter);
  turnTo(meter, "Lock");
  click(meter);
  pressSettingsButton(meter);
}

// A meter that was calibrated before, as it starts: a new meter on the main
// screen, with the calibration the run gives it from the board's memory
// (lib/meter/run).
inline Meter calibratedMeter(float stops) {
  Meter meter = newMeter();
  meter.calibrationStops = stops;
  return meter;
}

// Sets the calibration from the main screen. A meter that has one has it
// locked, and a click on the calibration lock's row of the settings takes
// that off. Then a click opens the calibration's row, the knob is turned that many
// clicks, each a tenth of a stop, and a click closes the row.
template <class AMeter>
void calibrateBy(AMeter& meter, int clicks) {
  pressSettingsButton(meter);
  turnTo(meter, "Cal lock");
  if (highlightedRow(meter).value == "on") click(meter);
  turnTo(meter, "Calibrate");
  click(meter);
  turn(meter, clicks);
  click(meter);
  pressSettingsButton(meter);
}

// What a row of the settings shows as its value, looked at from the main
// screen, which it goes back to.
template <class AMeter>
std::string settingShown(AMeter& meter, const std::string& name) {
  pressSettingsButton(meter);
  turnTo(meter, name);
  std::string value = highlightedRow(meter).value;
  pressSettingsButton(meter);
  return value;
}

// Opens the diagnostics screen from the main screen: a click on its row of the
// settings, which is the last.
template <class AMeter>
void openDiagnostics(AMeter& meter) {
  pressSettingsButton(meter);
  turnTo(meter, "Diagnostics");
  click(meter);
}
