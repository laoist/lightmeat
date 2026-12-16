#pragma once
#include "exposure.h"
#include "films.h"
#include "settings.h"

// The meter's state, and how the reading button, the knob and the settings
// button change it. No screen and no pins in here: events in, state out.
// Where the meter is in its settings, and what its knob and the settings
// button do there, is in lib/meter/settings.
// Vocabulary follows GLOSSARY.md; behaviour follows docs/spec-v1.md.

const int kCameraCount = 4;

// What the knob changes on the main screen, in click order.
enum class Field { SetValue, Compensation, Camera, RatedIso };
const int kFieldCount = 4;

struct CameraSlot {
  Camera camera;    // its reciprocity is filled in from the film when a result is worked out
  LoadedFilm film;  // lib/films says which film that is
  bool locked;      // the knob never rests on its set value
};

const unsigned kSleepSeconds = 60;  // untouched this long, a meter that sleeps does
// With calibration open it waits this long: the reference has to be read as well.
const unsigned kCalibrationSleepSeconds = 5 * 60;

struct Meter {
  CameraSlot cameras[kCameraCount];
  int selectedCamera;
  Film customFilms[kCustomFilmCount];
  float calibrationStops;
  bool sleeps;  // false: it stays awake

  bool hasReading;
  float lux;  // the held reading, as the light on the sensor

  Field field;        // what the knob is on, on the main screen
  Settings settings;  // where the meter is in its settings: the main screen, until they are opened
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

// All of these are for the selected camera and the held reading.
const Film& loadedFilm(const Meter& meter);
float readingEv(const Meter& meter);
bool readingTooDark(const Meter& meter);
Exposure currentExposure(const Meter& meter);
