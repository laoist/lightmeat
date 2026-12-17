// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <optional>

#include "camera.h"
#include "controls.h"
#include "diagnostics.h"
#include "exposure.h"
#include "films.h"
#include "settings.h"

// The meter's state, and how the reading button, the knob and the settings
// button change it. No screen and no pins in here: events in, state out.
// Where the meter is in its settings, and what its knob and the settings
// button do there, is in lib/meter/settings. What a camera is, and the rules
// it keeps whatever changes it, is in lib/meter/camera: the meter has four,
// and changes one only through its operations. What the diagnostics screen
// has been told of the parts is state too, and is all in
// lib/meter/diagnostics: the meter only has one, and asks the parts nothing.
// Vocabulary follows GLOSSARY.md; behaviour follows docs/spec-v1.md.

const int kCameraCount = 4;

// What the knob changes on the main screen, in click order.
enum class Field { SetValue, Compensation, Camera, RatedIso };
const int kFieldCount = 4;

const unsigned kSleepSeconds = 60;  // untouched this long, a meter that sleeps does
// Where it is being checked against something else it waits this long: with
// calibration open, where the reference has to be read as well, and on the
// diagnostics screen. Which places those are is secondsBeforeSleep's to say
// (lib/meter/settings).
const unsigned kCheckingSleepSeconds = 5 * 60;

struct Meter {
  CameraSlot cameras[kCameraCount];
  int selectedCamera;
  Film customFilms[kCustomFilmCount];
  // Its calibration, in stops. It has none until one is set, and says so
  // (docs/spec-v1.md, "Calibration").
  std::optional<float> calibrationStops;
  bool sleeps;  // false: it stays awake

  bool hasReading;
  float lux;  // the held reading, as the light on the sensor

  Field field;        // what the knob is on, on the main screen
  Settings settings;  // where the meter is in its settings: the main screen, until they are opened

  // What its diagnostics screen has been told of the parts, with what woke the
  // meter this time. It is not stored.
  Diagnostics diagnostics;
};

Meter newMeter();

// A turn and a click of the knob, wherever the meter is. The settings button
// is pressSettingsButton, in lib/meter/settings.
void turn(Meter& meter, int clicks);
void click(Meter& meter);
// Puts the knob where it rests on the main screen: on the set value, or on
// compensation when the selected camera is locked. A press of the reading
// button does this, so that "press, then turn" always changes the same thing,
// and so does waking. The settings stay as they are. The reading comes later,
// with takeReading, if the sensor gives one.
void restKnob(Meter& meter);
void takeReading(Meter& meter, float lux);

// Steps round a list that joins up at its ends: where `clicks` on from
// `position` comes to, in a list of `count`.
int around(int position, int clicks, int count);

// What the meter adds to every EV it works out: its calibration, or nothing
// while it has none. This is the one place that says so.
float calibrationInUse(const Meter& meter);

// All of these are for the selected camera and the held reading.
const Film& loadedFilm(const Meter& meter);
float readingEv(const Meter& meter);
bool readingTooDark(const Meter& meter);
// Whether the meter holds a reading it can give a result from: one has been
// taken, and it is not too dark. This is the one place that says so.
bool readingUsable(const Meter& meter);
// The result, and everything worked out with it. There is none without a
// usable reading, so nothing can show a result, or make one a camera's set
// value, that the meter has not got.
std::optional<Exposure> currentExposure(const Meter& meter);
