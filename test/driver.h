// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <cstring>
#include <initializer_list>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "chip.h"
#include "fake_parts.h"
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
// In the dark, where the first counts are none, under 0.27 lux, the sensor is
// set twice: the second is at 800 ms, whose rest of 1042.5 ms is seen at 1050.
// 150 + (10 + 1050) = 1210.
const uint32_t kDarkReadingMs = 1210;
// In a dim light of 0.5 lux the first counts are 1, and 400 ms might be enough:
// it is tried, and its rest of 522.5 ms is seen at 530. It is not, and 800 ms
// is next. No steady light takes longer.
// 150 + (10 + 530) + (10 + 1050) = 1750.
const uint32_t kDimReadingMs = 1750;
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
  meter.calibration = Calibration::restored(stops);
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
