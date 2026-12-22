// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <cstdint>

// Turns what the pins say, moment by moment, into what the user did. No pins
// in here: the firmware reads them and passes their states in, with the time
// in milliseconds.

// One push switch: the reading button, the settings button, or the push of the
// knob.
class Switch {
 public:
  // A switch that is pressed already starts out spent: that press answers
  // nothing.
  explicit Switch(bool pressed = false) : raw_(pressed), down_(pressed) {}

  // Give it the switch's state now. It answers true once, as a press begins,
  // and nothing while the press lasts or when it ends: nothing depends on how
  // long a switch is kept pressed. Contact bounce is ignored.
  bool update(bool pressed, uint32_t nowMs);

  // The press it is in, or may be in, answers nothing, however its contact
  // bounces: only one that begins once it has been let go does.
  void spend() {
    if (raw_ || !settled_) down_ = true;
  }

  // It has closed, and is not yet known to be a press: it may be bounce.
  bool mayBePress() const { return !down_ && !settled_; }

 private:
  bool raw_;   // as last read
  bool down_;  // once it has stayed that way
  bool settled_ = true;  // it has stayed as last read for long enough to count
  uint32_t changedMs_ = 0;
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
