// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <cstddef>
#include <cstdint>

#include "meter.h"

class Parts;  // run.h

// The meter as the board's memory holds it, and everything about storing it:
// what is stored, in what form, what is written and how soon. It calls the
// memory itself, through Parts. When the meter wakes, when it was last left
// alone and when it sleeps are the run's to say (lib/meter/run).
class SavedMeter {
 public:
  explicit SavedMeter(Parts& parts) : parts_(parts) {}

  // The meter that wakes from what the memory holds, with no reading, which is
  // not stored. Nothing in the memory is trusted. A settings block that cannot
  // be used gives a new meter's settings, and a value in it that is off its
  // scale is moved onto it, so nothing stored can put the meter in a state the
  // knob could not reach. A calibration that cannot be used is none.
  Meter wake();

  // The meter has been touched, so it may not be as the memory holds it.
  void touched() { unstored_ = true; }

  // Whether to store it now: it may not be as the memory holds it, it has been
  // left alone for long enough, and a store that failed has had its wait. The
  // run says when the meter was last left alone, since it sleeps by that too.
  bool due(uint32_t leftAloneSinceMs, uint32_t nowMs) const;

  // Stores the meter now, due or not, writing only what has changed. Answers
  // whether the memory now holds the meter.
  bool store(const Meter& meter, uint32_t nowMs);

 private:
  Parts& parts_;
  // The meter is not known to be as stored: it has been touched since it was,
  // or a store of it failed.
  bool unstored_ = false;
  int storesFailed_ = 0;       // how many tries to store it have failed, one after another
  uint32_t storeTriedMs_ = 0;  // when the last try was made
};

// The rest is the form of what is stored, which only saved.cpp and its tests
// use: two blocks of bytes, each under a name of its own and each with its own
// check, so that nothing done to one can reach the other (docs/adr/0009).
//
// The first is what the meter keeps while it sleeps, so it wakes with every
// setting as it was. Two things have no place in here: the knob, which is
// back where it rests, and the reading, since the screen shows a result only
// from a reading taken in this waking (docs/spec-v1.md, "Reading"). The
// second is the meter's calibration, which is no setting: it is what that one
// meter was found to need against a reference, and is written only when it is
// set. A name is as long as the board's memory takes, or shorter (run.h).
constexpr const char* kSettingsName = "meter";
constexpr const char* kCalibrationName = "calibration";

struct SavedCamera {
  uint8_t setsTime, locked;
  char film[kFilmNameSize];  // its name: see lib/films
  float fNumber, seconds, fastestSeconds, ratedIso, compensationStops;
};

struct SavedFilm {
  float boxSpeed, thresholdSeconds, exponent;
};

struct Saved {
  uint8_t layout;  // changes whenever this struct does, so an old block is not misread
  uint8_t selectedCamera, sleeps;
  SavedCamera cameras[kCameraCount];
  SavedFilm customFilms[kCustomFilmCount];
  uint16_t check;  // over every byte before it
};

struct SavedCalibration {
  int16_t tenths;  // of a stop
  uint16_t check;  // over the bytes before it
};
