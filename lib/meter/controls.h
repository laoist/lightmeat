#pragma once
#include <cstdint>

#include "input.h"
#include "meter.h"

// What happens when the controls are used: the one piece of logic that the
// firmware's loop and the simulator both run. The caller says what the controls
// are doing now, and does what is asked for in return (take a reading, redraw,
// store, sleep), since those need the real parts.

// The controls as they are at one moment.
struct ControlStates {
  bool readingButton;  // pressed
  bool knobPush;       // pressed
  bool knobMoving;     // the knob is between clicks
  int knobClicks;      // whole clicks turned since the last look
};

struct Controls {
  Switch readingButton;
  Switch knobPush;
  bool settling;  // just woken: nothing counts until every control is let go
  uint32_t wokeMs;
  uint32_t lastTouchedMs;
  bool unstored;  // the meter has changed since it was last stored
};

struct Todo {
  bool takeReading;
  bool redraw;
  bool store;
  bool sleep;
};

// The controls of a meter that has just woken, or been switched on. Whatever
// press or turn woke it must do nothing more, so they start out settling.
Controls wakeControls(uint32_t nowMs);

Todo useControls(Meter& meter, Controls& controls, const ControlStates& now, uint32_t nowMs);

// Taking a reading can take seconds; tell the controls when it is done, so the
// time it took does not count towards sleeping.
void readingTaken(Controls& controls, uint32_t nowMs);
