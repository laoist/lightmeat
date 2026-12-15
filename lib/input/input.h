#pragma once
#include <cstdint>

// Turns what the pins say, moment by moment, into what the user did. No pins
// in here: the firmware reads them and passes their states in, with the time
// in milliseconds.

enum class Press { None, Down, Click, Hold };

// One push switch: the reading button, or the push of the knob.
class Switch {
 public:
  // Give it the switch's state now. It answers Down when a press starts, Click
  // when a short press ends, and Hold once a press has lasted long enough, in
  // which case no Click follows. Contact bounce is ignored.
  Press update(bool pressed, uint32_t nowMs);

 private:
  bool raw_ = false;   // as last read
  bool down_ = false;  // once it has stayed that way
  bool held_ = false;
  uint32_t changedMs_ = 0;
  uint32_t downMs_ = 0;
};

// The knob's two turning contacts. Each click of the knob takes them through
// four states and back to rest, with both contacts open.
class Knob {
 public:
  // Give it the two contacts' states now (true is closed). It answers +1 or -1
  // as a click completes, and 0 otherwise.
  int update(bool a, bool b);

 private:
  int last_ = 0;      // both open: at rest
  int quarters_ = 0;  // quarter-clicks turned since rest
};

const uint32_t kSleepSeconds = 30;

// Whether the meter has been left alone long enough to sleep.
bool dueToSleep(uint32_t nowMs, uint32_t lastTouchedMs, bool sleeps);
