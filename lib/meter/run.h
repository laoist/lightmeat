#pragma once
#include <cstddef>
#include <cstdint>

#include "input.h"
#include "meter.h"
#include "screen.h"

// Runs the meter: the order of waking, taking a reading, storing and sleeping,
// and what each control does meanwhile. It is the one piece of lib/ that calls
// out: it drives the real parts itself, through Parts, so that the order is
// written once and tested (docs/adr/0004). The board, the simulator's page and
// the tests each supply their own Parts.

// The controls as they are at one moment.
struct ControlStates {
  bool readingButton;  // pressed
  bool knobPush;       // pressed
  bool knobA, knobB;   // the knob's turning contacts: closed while it is between clicks
  int knobClicks;      // whole clicks turned since the last look
  // Pressed. Last, apart from the four above: it is the one control that
  // cannot wake the meter.
  bool settingsButton;
};

// What woke the meter.
enum class Woke { PowerUp, ReadingButton, OtherControl, Timer };

// Which controls may wake the meter from this sleep. The settings button never
// does, so it is not here.
struct SleepOrder {
  bool readingButton, knobPush, knobA, knobB;
  uint32_t wakeAfterSeconds;  // wake then with nothing touched; 0: sleep until a control is used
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

  // The meter has just woken, or been switched on.
  void start(Woke woke, uint32_t nowMs);
  // One look at the controls. The board's loop does this many times a second.
  void step(uint32_t nowMs);

 private:
  void beginReading(uint32_t nowMs);
  void spendPresses(const ControlStates& now);
  void store();
  void sleep(const ControlStates& now);

  Parts& parts_;
  Meter meter_;
  Switch readingButton_, knobPush_, settingsButton_;
  bool settling_;  // just woken: nothing counts until every control is let go
  uint32_t wokeMs_;
  uint32_t lastTouchedMs_;
  bool unstored_;  // the meter has changed since it was last stored
  bool reading_;    // a reading is in progress
  bool hasSensor_;  // and there is a sensor taking it
  uint32_t readingBeganMs_;
};
