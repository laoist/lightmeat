// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <cstdint>

#include "meter.h"
#include "screen.h"

class Parts;  // run.h

// What is on the screen now, and when it is shown again. It shows the screen
// itself, through Parts, and nothing else does. It keeps the screen it last
// showed, so whatever changes the meter only changes it, and the run says at
// that look that something may have: the change is found here and shown. What
// the screen then says is lib/meter/screen's.
//
// Three things about the screen go by the clock, and are kept here:
//
//   - The switch-on picture has its second, and nothing found out meanwhile
//     takes its place. The main screen then does.
//   - While the battery is low the battery mark takes turns with the rated
//     ISO, and while the last store failed "Store failed" does with the camera
//     and film. A round starts whenever a screen is shown, with no warning.
//     A meter in use shows one screen after another, and each starts the round
//     again, so a warning that has not had its second for 8 seconds is given
//     it with the next screen, and keeps it through those that follow.
//   - A turn that would change nothing shows nothing, as with the knob on what
//     the warning would stand in for.
//
// Showing a screen is no touch. When the meter was last touched, and so when
// it is stored and when it sleeps, is the run's (lib/meter/run).
class Showing {
 public:
  explicit Showing(Parts& parts) : parts_(parts) {}

  // Shows the switch-on picture.
  void switchOnPicture(uint32_t nowMs);
  // Whether that is what shows. It is until its second is up and the meter is
  // looked at, or anything below shows a screen.
  bool pictureShows() const { return shown_.mark; }

  // Shows the meter as it is, drawing it only if that is not what the screen
  // has: for a control that was used, a
  // reading that is over and a meter that has woken. A warning's round
  // starts again, though a turn at the end of a scale changed nothing.
  void show(const Meter& meter, uint32_t nowMs);
  // Shows that a reading is being taken, or that there is no sensor to take
  // it. That stays until show: the meter is not looked at meanwhile.
  void showWaiting(const Meter& meter, bool sensorFound, uint32_t nowMs);
  // The meter as it is at this look: shown if it is not what the screen has,
  // or if a turn on the top line has passed on. Working out the screen to
  // compare it takes the exposure sums, and there are many looks a second, so
  // it is done only where the meter may have changed since the last look. A
  // change that is not said to be possible waits for the next look that says
  // so. The picture's second and the turns go by the clock, and need no word.
  void look(const Meter& meter, bool mayHaveChanged, uint32_t nowMs);

  // Shows the dark screen, before a sleep, or before one that only the power
  // switch ends.
  void goDark(bool switchedOff);

 private:
  void put(const ScreenText& screen, uint32_t nowMs);

  Parts& parts_;
  ScreenText shown_{};
  uint32_t shownMs_ = 0;    // when it was shown
  uint32_t warnedMs_ = 0;   // when the warnings last ended a turn, or there was first one to give
  bool overdue_ = false;    // they have a turn that no change of the screen cuts short
  uint32_t overdueMs_ = 0;  // since then
};
