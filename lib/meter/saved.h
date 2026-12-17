// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>

#include "meter.h"

// What the meter keeps in the board's memory: two blocks of bytes, each under
// a name of its own and each with its own check, so that nothing done to one
// can reach the other (docs/adr/0009).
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

Saved saveMeter(const Meter& meter);

// Rebuilds the meter from a saved block. A block of the wrong length, from
// another layout, or damaged gives a new meter. A value that is off its scale
// is moved onto it, so nothing stored can put the meter in a state the knob
// could not reach. The meter it gives has no reading, which is not stored,
// and no calibration: that is in the other block.
Meter restoreMeter(const void* bytes, size_t length);

// The block for a calibration, which is a figure of its scale.
SavedCalibration saveCalibration(float stops);

// The calibration a block holds, or none: for a block of the wrong length, a
// damaged one, and one whose figure is not on the scale. A figure off the
// scale is not moved onto it, as a setting is: a calibration nobody set would
// be a wrong reading with nothing to say so. So nothing stored can make the
// calibration a figure the knob could not have set.
std::optional<float> restoreCalibration(const void* bytes, size_t length);
