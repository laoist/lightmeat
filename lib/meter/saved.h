// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <cstddef>
#include <cstdint>

#include "meter.h"

// What the meter keeps while it sleeps, so it wakes with everything as it was
// but the knob, which is back where it rests and so has no place in here. The
// code that talks to the board's memory stores and loads this as one block of
// bytes.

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
  uint8_t selectedCamera, sleeps, hasReading;
  SavedCamera cameras[kCameraCount];
  SavedFilm customFilms[kCustomFilmCount];
  float calibrationStops, lux;
  uint16_t check;  // over every byte before it
};

Saved saveMeter(const Meter& meter);

// Rebuilds the meter from a saved block. A block of the wrong length, from
// another layout, or damaged gives a new meter. A value that is off its scale
// is moved onto it, so nothing stored can put the meter in a state the knob
// could not reach.
Meter restoreMeter(const void* bytes, size_t length);
