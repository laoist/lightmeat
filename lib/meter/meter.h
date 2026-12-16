#pragma once
#include "exposure.h"
#include "films.h"

// The meter's state, and how the reading button and the knob change it. No
// screen and no pins in here: events in, state out. Vocabulary follows
// GLOSSARY.md; behaviour follows docs/spec-v1.md.

const int kCameraCount = 4;

// What the knob changes on the main screen, in click order.
enum class Field { SetValue, Compensation, Camera, RatedIso };
const int kFieldCount = 4;

// What the knob changes in the settings, in click order. The three custom film
// items are there only while the selected camera has a custom film loaded.
enum class Setting { Set, Film, BoxSpeed, Threshold, Exponent, Sleep, Calibration };
const int kSettingCount = 7;

struct CameraSlot {
  Camera camera;    // its reciprocity is filled in from the film when a result is worked out
  LoadedFilm film;  // lib/films says which film that is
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

  bool inSettings;
  Field field;
  Setting setting;
};

Meter newMeter();

void turn(Meter& meter, int clicks);
void click(Meter& meter);
void hold(Meter& meter);
// The reading button is pressed: the knob goes back to the set value, so that
// "press, then turn" always changes that. The settings stay as they are. The
// reading comes later, with takeReading, if the sensor gives one.
void pressReadingButton(Meter& meter);
void takeReading(Meter& meter, float lux);

// All of these are for the selected camera and the held reading.
const Film& loadedFilm(const Meter& meter);
float readingEv(const Meter& meter);
bool readingTooDark(const Meter& meter);
Exposure currentExposure(const Meter& meter);
