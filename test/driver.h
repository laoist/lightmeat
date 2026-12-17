#pragma once
#include <cstring>
#include <initializer_list>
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
// is put in front of the fake and does that itself, so the fake is never told
// to sleep there.
struct FakeParts final : Parts {
  ControlStates now{};  // as the controls are held; clicks wait until looked at
  bool sensor = true;
  bool sensorBusy = false;
  int readingsBegun = 0;
  float lux = 0;
  ScreenText shown;
  int shows = 0;
  std::vector<uint8_t> memory;
  int writes = 0;
  bool asleep = false;
  SleepOrder order{};

  ControlStates controls() override {
    ControlStates looked = now;
    now.knobClicks = 0;
    return looked;
  }
  bool hasSensor() override { return sensor; }
  void beginReading() override { readingsBegun++; }
  bool readingReady(float& out) override {
    out = lux;
    return !sensorBusy;
  }
  void show(const ScreenText& text) override {
    shown = text;
    shows++;
  }
  size_t load(void* bytes, size_t length) override {
    size_t held = memory.size() < length ? memory.size() : length;
    std::memcpy(bytes, memory.data(), held);
    return held;
  }
  void store(const void* bytes, size_t length) override {
    if (asleep) return driverFailed("stored after it was sent to sleep");
    const uint8_t* from = static_cast<const uint8_t*>(bytes);
    memory.assign(from, from + length);
    writes++;
  }
  void sleep(const SleepOrder& asked) override {
    asleep = true;
    order = asked;
  }
};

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
    parts.asleep = false;
    run_.emplace(parts);
    run_->start(woke, nowMs);
  }

 private:
  // Nothing is asked of a run that has sent the parts to sleep.
  void step() override {
    if (!run_) return driverFailed("the meter was driven before it was started");
    if (!parts.asleep) run_->step(nowMs);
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

// Opens the diagnostics screen from the main screen: a click on its row of the
// settings, which is the last.
template <class AMeter>
void openDiagnostics(AMeter& meter) {
  pressSettingsButton(meter);
  turnTo(meter, "Diagnostics");
  click(meter);
}
