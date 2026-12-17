// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

// What the parts say of the controls, and of what woke the meter. The run is
// given both across its seam (lib/meter/run.h). They are here, apart from it,
// so that the diagnostics screen (lib/meter/diagnostics) can be told of them
// without knowing of the parts.

// The controls as they are at one moment.
struct ControlStates {
  bool readingButton;  // pressed
  bool knobPush;       // pressed
  bool knobA, knobB;   // the knob's turning contacts: closed while it is between clicks
  int knobClicks;      // whole clicks turned since the last look
  // Pressed. Kept apart from the four above: it is the one button that cannot
  // wake the meter.
  bool settingsButton;
  // The power switch is at off. It is not a press: it stays where it is put.
  bool switchedOff;
};

// What woke the meter. PowerUp is the battery being joined, or the board
// reset. PowerSwitch is the power switch being moved: to on, which starts a
// meter that was switched off, or to off as the meter slept.
enum class Woke { PowerUp, ReadingButton, OtherControl, Timer, PowerSwitch };
