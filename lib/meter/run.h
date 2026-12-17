#pragma once
#include <cstddef>
#include <cstdint>

#include "controls.h"
#include "input.h"
#include "meter.h"
#include "screen.h"

// Runs the meter: the order of waking, taking a reading, storing and sleeping,
// and what each control does meanwhile. It is the one piece of lib/ that calls
// out: it drives the real parts itself, through Parts, so that the order is
// written once and tested (docs/adr/0004). The board and the simulator's page
// each supply their own Parts, and the tests and the tool that draws the
// guide's pictures share a fake (test/driver.h). The controls' states and
// what woke the meter, which cross that seam, are in lib/meter/controls.h.

// Which controls may wake the meter from this sleep. The settings button never
// does, so it is not here.
struct SleepOrder {
  bool readingButton, knobPush, knobA, knobB;
  uint32_t wakeAfterSeconds;  // wake then with nothing touched; 0: sleep until a control is used
  // The power switch always may, by being moved from where it is. True: the
  // meter is switched off, nothing above may wake it, and it wakes when it is
  // switched on. False: it is asleep, and wakes when it is switched off too,
  // to end up off (docs/adr/0006).
  bool switchedOff;
};

class Parts {
 public:
  virtual ControlStates controls() = 0;

  virtual bool hasSensor() = 0;
  // A reading may take seconds. It is ready when readingReady answers true and
  // gives the light on the sensor.
  virtual void beginReading() = 0;
  virtual bool readingReady(float& lux) = 0;

  virtual void show(const ScreenText& text) = 0;

  // The board's memory, which holds one block of bytes. load answers how many
  // bytes it had, which may be none.
  virtual size_t load(void* bytes, size_t length) = 0;
  virtual void store(const void* bytes, size_t length) = 0;

  // Nothing more is asked of the parts after this. Waking is a fresh start().
  virtual void sleep(const SleepOrder& order) = 0;

 protected:
  ~Parts() = default;
};

class Run {
 public:
  explicit Run(Parts& parts) : parts_(parts) {}

  // The meter has just woken, been switched on or been powered up. Switched on
  // or powered up, it shows the switch-on picture for its first second, or
  // until a control is used.
  void start(Woke woke, uint32_t nowMs);
  // One look at the controls. The board's loop does this many times a second.
  // While the diagnostics screen shows, the meter is told how the controls
  // are at each look and the light is read again and again for that screen.
  void step(uint32_t nowMs);

 private:
  void beginReading(uint32_t nowMs);
  void readForDiagnostics(uint32_t nowMs);
  void spendPresses(const ControlStates& now);
  void store();
  void sleep(const ControlStates& now);
  void switchOff();

  Parts& parts_;
  Meter meter_;
  Switch readingButton_, knobPush_, settingsButton_;
  bool settling_;  // just woken: nothing counts until every control is let go
  bool picture_;   // the switch-on picture is showing
  uint32_t wokeMs_;
  uint32_t lastTouchedMs_;
  bool unstored_;  // the meter has changed since it was last stored
  bool reading_;    // a reading is in progress
  bool hasSensor_;  // and there is a sensor taking it
  uint32_t readingBeganMs_;
  bool lightBegun_;   // a reading for the diagnostics screen is in progress
  uint32_t lightMs_;  // when the last of them came in, or found no sensor
};
