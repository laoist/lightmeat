// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>

#include "meter.h"

class Parts;  // run.h

// The form of what is stored, which only SavedMeter and its tests use: two
// blocks of bytes, each under a name of its own and each with its own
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
  //
  // Settings that the memory could not read are not the same as none: they may
  // be there. The meter is then a new one, and no settings are stored until it
  // has woken again and read them, so that a new meter's are not written over
  // a photographer's. Each store meanwhile is one that failed.
  Meter wake();

  // The meter has been touched, so it may not be as the memory holds it.
  void touched() { settingsTries_.unstored = calibrationTries_.unstored = true; }

  // Whether to store it now: it may not be as the memory holds it, it has been
  // left alone for long enough, and a store that failed has had its wait. That
  // is so of either block: one that fails holds up only its own tries. The
  // run says when the settings were last left alone.
  bool due(uint32_t leftAloneSinceMs, uint32_t nowMs) const;

  // Stores each block that is due. Answers as store does.
  bool storeDue(const Meter& meter, uint32_t nowMs);
  // Stores the meter now, due or not, writing only what has changed since it
  // was read or stored: the memory is read at waking and not again. Answers
  // whether the memory now holds the meter.
  bool store(const Meter& meter, uint32_t nowMs);

 private:
  Parts& parts_;
  // Each block as the memory is known to hold it, if it is known.
  std::optional<Saved> settings_;
  std::optional<SavedCalibration> calibration_;
  bool settingsUnread_ = false;  // the memory could not read them as the meter woke
  // The tries to store a block.
  struct Tries {
    // The block is not known to be as the meter is: that has been touched since
    // it was stored, or a store of it failed.
    bool unstored = false;
    int failed = 0;         // how many have failed, one after another
    uint32_t lastMs = 0;    // when the last was made

    bool due(uint32_t nowMs) const;
    void made(bool stored, uint32_t nowMs);
  };
  Tries settingsTries_, calibrationTries_;
};
