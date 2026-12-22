// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <optional>

// A meter's calibration, in stops, and the calibration lock. Vocabulary
// follows GLOSSARY.md; behaviour follows docs/spec-v1.md, "Calibration" and
// "Screen and controls".
//
// The rules of the two are written here and nowhere else:
//
//   1. A meter has no calibration until one is set, which is not the same as
//      one of +0.0. A first turn is counted from nothing added, and a turn of
//      no clicks sets nothing.
//   2. A calibration is always a figure the knob could have set. A stored
//      figure that is not on the scale is no calibration.
//   3. While the lock is on, the knob does not turn the calibration.
//   4. With no calibration there is nothing to lock, and a first figure leaves
//      the lock off.
//   5. The lock is not stored: a restored calibration starts with it on.
//
// Neither can be written from outside: what changes them is an operation
// below. When the lock goes back on by itself, which is when the settings are
// left, is lib/meter/settings' to say, and what is added to an EV is
// calibrationInUse's (lib/meter/meter).
class Calibration {
 public:
  // The calibration a stored figure is, or none if the scale has not got it.
  // It is not moved onto the scale, as a setting is: a calibration nobody set
  // would be a wrong reading with nothing to say so (docs/adr/0009).
  static Calibration restored(float stops);

  // One that was stored and could not be got back, because the memory could not
  // be read or what it held is damaged. It has no figure, and nothing is added
  // to an EV, but the meter was calibrated, so it is not the same as none:
  // the screen warns of it. A turn sets another in its place.
  static Calibration lost();
  bool isLost() const { return lost_ && !stops_; }

  std::optional<float> stops() const { return stops_; }
  bool locked() const { return stops_ && !unlocked_; }

  void turn(int clicks);  // a click is a tenth of a stop
  void flipLock() { unlocked_ = !unlocked_; }
  void lock() { unlocked_ = false; }

 private:
  std::optional<float> stops_;
  bool unlocked_ = false;
  bool lost_ = false;
};
